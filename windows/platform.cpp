// The Windows side of GRIDLOCK '02: window and input (Win32), OpenGL 4.1 (WGL), sound (WASAPI), and a small painter that
// stands in for Core Graphics and Core Text. Glyph outlines come from the fonts installed on this PC, through GDI.
#define _WIN32_WINNT 0x0A00
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define UNICODE
#define _UNICODE
#include <initguid.h>
#include <windows.h>
#include <windowsx.h>
#include <audioclient.h>
#include <avrt.h>
#include <dwmapi.h>
#include <mmdeviceapi.h>
#include <mmsystem.h>
#include <shellapi.h>

#include "platform.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

// Laptops with two graphics chips: ask for the fast one.
extern "C" {
__declspec(dllexport) DWORD NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}

#define X(n, T) T gw_##n = nullptr;
#include "gl_functions.inc"
#undef X

// ============================================================================
//  Files, memory, time
// ============================================================================
void *mmap(void *, size_t bytes, int, int, int, int) {
  void *p = VirtualAlloc(nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
  if (!p) gwFail("Not enough memory.");
  return p;
}
int munmap(void *p, size_t) { return VirtualFree(p, 0, MEM_RELEASE) ? 0 : -1; }
int gwReplaceFile(const char *from, const char *to) {
  return MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) ? 0 : -1;
}
double gwNow() {
  static const double k = [] {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    return 1.0 / (double)f.QuadPart;
  }();
  LARGE_INTEGER t;
  QueryPerformanceCounter(&t);
  return (double)t.QuadPart * k;
}
void gwSleep(double s) {
  if (s <= 0) return;
#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 2
#endif
  static thread_local HANDLE t = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
  LARGE_INTEGER d;
  d.QuadPart = -(LONGLONG)(s * 1e7);
  if (t && SetWaitableTimer(t, &d, 0, nullptr, nullptr, FALSE))
    WaitForSingleObject(t, INFINITE);
  else
    Sleep((DWORD)(s * 1000));
}
static HWND wnd;
void gwFail(const char *text) {
  fprintf(stderr, "%s\n", text);
  fflush(stderr);
  if (!GetEnvironmentVariableA("GRIDLOCK_QUIET", nullptr, 0)) MessageBoxA(wnd, text, "Gridlock '02", MB_OK | MB_ICONERROR);
  ExitProcess(1);
}

#include "../shared/painter.inc"

// ============================================================================
//  Lettering
// ============================================================================
struct Face {
  static constexpr int EM = 1024;
  HDC dc = nullptr;
  HFONT font = nullptr;
  bool rounded = false;
  double sx = 1, sy = 1, cap = .7;  // how this PC's font is stretched to take the room of the Mac one
  std::map<int, Outline> glyph;
  std::map<int, double> kern;
  Face *other = nullptr;  // for letters this one lacks
  std::mutex lock;

  bool open(const wchar_t *name, int weight) {
    LOGFONTW f = {};
    f.lfHeight = -EM;
    f.lfWeight = weight;
    f.lfCharSet = DEFAULT_CHARSET;
    f.lfOutPrecision = OUT_TT_ONLY_PRECIS;
    wcsncpy(f.lfFaceName, name, LF_FACESIZE - 1);
    font = CreateFontIndirectW(&f);
    dc = CreateCompatibleDC(nullptr);
    SelectObject(dc, font);
    wchar_t got[LF_FACESIZE] = {};
    GetTextFaceW(dc, LF_FACESIZE, got);
    if (!_wcsicmp(got, name)) return true;
    DeleteDC(dc);
    DeleteObject(font);
    return false;
  }
  void kerning() {
    const DWORD n = GetKerningPairsW(dc, 0, nullptr);
    std::vector<KERNINGPAIR> k(n);
    if (n) GetKerningPairsW(dc, n, k.data());
    for (auto &q : k) kern[q.wFirst << 16 | q.wSecond] = (double)q.iKernAmount / EM * sx;
  }
  static double fx(FIXED f) { return f.value + f.fract / 65536.; }
  const Outline &get(int c) {
    std::lock_guard<std::mutex> l(lock);
    auto it = glyph.find(c);
    if (it != glyph.end()) return it->second;
    Outline o;
    WORD ix = 0xffff;
    const wchar_t ch = (wchar_t)c;
    GetGlyphIndicesW(dc, &ch, 1, &ix, GGI_MARK_NONEXISTING_GLYPHS);
    if (ix == 0xffff && other) return glyph[c] = other->get(c);
    GLYPHMETRICS gm = {};
    const MAT2 id = {{0, 1}, {0, 0}, {0, 0}, {0, 1}};
    const UINT how = GGO_NATIVE | GGO_UNHINTED;
    const DWORD n = GetGlyphOutlineW(dc, c, how, &gm, 0, nullptr, &id);
    if (n != GDI_ERROR) {
      std::vector<uint8_t> b(n);
      if (n) GetGlyphOutlineW(dc, c, how, &gm, n, b.data(), &id);
      o.adv = (double)gm.gmCellIncX / EM * sx;
      for (DWORD i = 0; i + sizeof(TTPOLYGONHEADER) <= n;) {
        const auto *h = (const TTPOLYGONHEADER *)&b[i];
        Poly p = {{fx(h->pfxStart.x), fx(h->pfxStart.y)}};
        for (DWORD j = i + sizeof *h; j < i + h->cb;) {
          const auto *c = (const TTPOLYCURVE *)&b[j];
          if (c->wType == TT_PRIM_LINE)
            for (int k = 0; k < c->cpfx; k++) p.push_back({fx(c->apfx[k].x), fx(c->apfx[k].y)});
          else if (c->wType == TT_PRIM_QSPLINE)
            for (int k = 0; k + 1 < c->cpfx; k++) {
              const P2 a = p.back(), m = {fx(c->apfx[k].x), fx(c->apfx[k].y)};
              P2 e = {fx(c->apfx[k + 1].x), fx(c->apfx[k + 1].y)};
              if (k + 2 < c->cpfx) e = {(m.x + e.x) * .5, (m.y + e.y) * .5};
              for (int t = 1; t <= 8; t++) {
                const double v = t / 8., u = 1 - v;
                p.push_back({u * u * a.x + 2 * u * v * m.x + v * v * e.x, u * u * a.y + 2 * u * v * m.y + v * v * e.y});
              }
            }
          j += offsetof(TTPOLYCURVE, apfx) + c->cpfx * sizeof(POINTFX);
        }
        o.p.push_back(std::move(p));
        i += h->cb;
      }
      double lx = 1e9, ly = 1e9, hx = -1e9, hy = -1e9;
      for (auto &p : o.p)
        for (auto &q : p) {
          q = {q.x / EM * sx, q.y / EM * sy};
          lx = std::min(lx, q.x), hx = std::max(hx, q.x);
          ly = std::min(ly, q.y), hy = std::max(hy, q.y);
        }
      if (hx >= lx) o.box = CGRectMake(lx, ly, hx - lx, hy - ly);
    }
    return glyph[c] = std::move(o);
  }
};

// Mac typefaces and what comes closest here. The first one installed is taken; those without Office have the later ones.
static Face *faceFor(const std::string &mac) {
  struct Pick {
    const char *mac;
    const wchar_t *name;
    int weight;
    double sx, sy;
  };
  static const Pick PICK[] = {
      {"HelveticaNeue-CondensedBlack", L"Arial Black", 900, .72, 1},
      {"HelveticaNeue-CondensedBold", L"Arial Narrow", 700, 1, 1},
      {"HelveticaNeue-CondensedBold", L"Arial", 700, .82, 1},
      {"Helvetica-Bold", L"Arial", 700, 1, 1},
      {"MarkerFelt-Wide", L"Comic Sans MS", 700, .84, 1},
      {"Impact", L"Impact", 400, 1, 1},
      {"Futura-CondensedExtraBold", L"Tw Cen MT Condensed Extra Bold", 400, 1.08, 1.08},
      {"Futura-CondensedExtraBold", L"Impact", 400, .95, .95},
      {"Copperplate-Bold", L"Copperplate Gothic Bold", 400, 1, 1},
      {"Copperplate-Bold", L"Georgia", 700, .95, .95},
      {"BrushScriptMT", L"Brush Script MT", 400, 1, 1},
      {"BrushScriptMT", L"Segoe Script", 700, .75, .9},
      {"Rockwell-Bold", L"Rockwell", 700, 1, 1},
      {"Rockwell-Bold", L"Georgia", 700, 1, 1},
      {"Chalkduster", L"Segoe Print", 700, 1, 1},
      {"Menlo-Bold", L"Consolas", 700, 1.09, 1.09},
      {"DINCondensed-Bold", L"Bahnschrift SemiBold Condensed", 700, 1, 1},
      {"DINCondensed-Bold", L"Bahnschrift", 700, .72, 1},
      {"", L"Segoe UI Symbol", 400, 1, 1},
      {nullptr, L"Arial", 700, 1, 1}};
  static std::mutex m;
  static std::map<std::string, Face *> all;
  Face *spare = nullptr;
  if (!mac.empty()) spare = faceFor("");
  std::lock_guard<std::mutex> l(m);
  Face *&f = all[mac];
  if (f) return f;
  f = new Face;
  for (auto &p : PICK)
    if ((!p.mac || mac == p.mac) && f->open(p.name, p.weight)) {
      f->sx = p.sx;
      f->sy = p.sy;
      break;
    }
  f->other = spare;
  f->kerning();
  if (const Outline &h = f->get('H'); h.box.size.height > 0) f->cap = h.box.size.height;
  return f;
}

#include "../shared/lettering.inc"

// ============================================================================
//  Sound: shared-mode WASAPI. Windows converts to whatever the device runs at.
// ============================================================================
static std::atomic<float> peak{0};
float gwAudioPeak() { return peak.exchange(0); }
struct GwAudio {
  void (*fill)(void *, float *, float *, int);
  void *self;
  int rate;
  std::atomic<bool> quit{false};
  std::thread th;

  static std::wstring idOf(IMMDevice *d) {
    LPWSTR s = nullptr;
    std::wstring r;
    if (d && SUCCEEDED(d->GetId(&s))) {
      r = s;
      CoTaskMemFree(s);
    }
    return r;
  }
  // Plays on the default device until that changes or goes away.
  void play(IMMDeviceEnumerator *en, HANDLE ready) {
    IMMDevice *dev = nullptr;
    IAudioClient *cl = nullptr;
    IAudioRenderClient *out = nullptr;
    WAVEFORMATEX f = {WAVE_FORMAT_IEEE_FLOAT, 2, (DWORD)rate, (DWORD)rate * 8, 8, 32, 0};
    UINT32 size = 0;
    if (SUCCEEDED(en->GetDefaultAudioEndpoint(eRender, eConsole, &dev)) &&
        SUCCEEDED(dev->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void **)&cl)) &&
        SUCCEEDED(cl->Initialize(AUDCLNT_SHAREMODE_SHARED,
                                 AUDCLNT_STREAMFLAGS_EVENTCALLBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY, 400000, 0,
                                 &f, nullptr)) &&
        SUCCEEDED(cl->SetEventHandle(ready)) && SUCCEEDED(cl->GetBufferSize(&size)) &&
        SUCCEEDED(cl->GetService(__uuidof(IAudioRenderClient), (void **)&out)) && SUCCEEDED(cl->Start())) {
      const std::wstring id = idOf(dev);
      double look = gwNow();
      float l[512], r[512];
      while (!quit) {
        WaitForSingleObject(ready, 200);
        UINT32 pad = 0;
        if (FAILED(cl->GetCurrentPadding(&pad))) break;
        UINT32 n = size - pad;
        BYTE *b = nullptr;
        if (n) {
          if (FAILED(out->GetBuffer(n, &b))) break;
          float *o = (float *)b;
          for (UINT32 i = 0; i < n;) {
            const int k = (int)std::min<UINT32>(512, n - i);
            fill(self, l, r, k);
            float top = 0;
            for (int j = 0; j < k; j++) {
              *o++ = l[j], *o++ = r[j];
              top = std::max(top, std::max(std::fabs(l[j]), std::fabs(r[j])));
            }
            if (top > peak) peak = top;
            i += k;
          }
          out->ReleaseBuffer(n, 0);
        }
        if (gwNow() - look > 1) {
          look = gwNow();
          IMMDevice *now = nullptr;
          const bool same = SUCCEEDED(en->GetDefaultAudioEndpoint(eRender, eConsole, &now)) && idOf(now) == id;
          if (now) now->Release();
          if (!same) break;
        }
      }
      cl->Stop();
    }
    if (out) out->Release();
    if (cl) cl->Release();
    if (dev) dev->Release();
  }
  void run() {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    DWORD task = 0;
    HANDLE mm = AvSetMmThreadCharacteristicsW(L"Games", &task), ready = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    IMMDeviceEnumerator *en = nullptr;
    if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void **)&en))) {
      while (!quit) {
        play(en, ready);
        for (int i = 0; i < 10 && !quit; i++) Sleep(50);
      }
      en->Release();
    }
    CloseHandle(ready);
    if (mm) AvRevertMmThreadCharacteristics(mm);
    CoUninitialize();
  }
};
GwAudio *gwAudioStart(void (*fill)(void *, float *, float *, int), void *self, int rate) {
  GwAudio *a = new GwAudio;
  a->fill = fill;
  a->self = self;
  a->rate = rate;
  a->th = std::thread([a] { a->run(); });
  return a;
}
void gwAudioStop(GwAudio *a) {
  a->quit = true;
  a->th.join();
  delete a;
}

// ============================================================================
//  Window
// ============================================================================
static HDC dc;
static HGLRC rc;
static void (*onEvent)(const GwEvent &);
static bool grabbed, altF4;
static POINT before;  // where the pointer was when it was taken
static STICKYKEYS sticky = {sizeof(STICKYKEYS), 0};
typedef BOOL(WINAPI *SwapInterval)(int);

static void send(GwEvent::Type t, int code = 0, bool down = false, float x = 0, float y = 0) {
  if (onEvent) onEvent({t, code, down, x, y});
}
// SHIFT is sprint: tapping it five times must not bring up the Sticky Keys question. Only while the game is in front.
static void quietShift(bool on) {
  static bool now = false;
  if (on == now || !sticky.dwFlags || (sticky.dwFlags & SKF_STICKYKEYSON)) return;
  now = on;
  STICKYKEYS s = sticky;
  if (on) s.dwFlags &= ~(SKF_HOTKEYACTIVE | SKF_CONFIRMHOTKEY);
  SystemParametersInfoW(SPI_SETSTICKYKEYS, sizeof s, &s, 0);
}
static void fence() {
  if (!grabbed) return;
  RECT r;
  GetClientRect(wnd, &r);
  MapWindowPoints(wnd, nullptr, (POINT *)&r, 2);
  const int x = (r.left + r.right) / 2, y = (r.top + r.bottom) / 2;
  const RECT c = {x, y, x + 1, y + 1};
  ClipCursor(&c);
}
void gwGrab(bool on) {
  if (on == grabbed) return;
  grabbed = on;
  if (on) {
    GetCursorPos(&before);
    fence();
    SetCursor(nullptr);
  } else {
    ClipCursor(nullptr);
    SetCursorPos(before.x, before.y);
    SetCursor(LoadCursorW(nullptr, IDC_ARROW));
  }
}
// Scan codes stand for places on the keyboard, as the game's own (macOS) key codes do.
static int macKey(int scan, bool ext) {
  if (ext) switch (scan) {
      case 0x48: return 126;
      case 0x50: return 125;
      case 0x4b: return 123;
      case 0x4d: return 124;
      case 0x1c: return 76;
      case 0x1d: return 129;
      default: return -1;
    }
  static const short K[] = {-1, 53, 18, 19, 20, 21, 23, -1, -1, -1, -1, -1, -1, -1, -1, 48,        // 00
                            12, 13, 14, 15, 17, 16, 32, 34, 31, 35, -1, -1, 36, 129, 0, 1,         // 10
                            2,  3,  5,  4,  38, 40, 37, -1, -1, -1, 128, -1, 6, 7, 8, 9,           // 20
                            11, 45, 46, -1, -1, -1, 128, -1, -1, 49};                              // 30
  return scan < (int)(sizeof K / sizeof *K) ? K[scan] : -1;
}
static void at(LPARAM l, float &x, float &y) {
  RECT r;
  GetClientRect(wnd, &r);
  x = (float)GET_X_LPARAM(l) / std::max(1L, (long)r.right);
  y = (float)GET_Y_LPARAM(l) / std::max(1L, (long)r.bottom);
}
static bool padLook = true;  // a device has come or gone: see pollPad
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  float x, y;
  switch (m) {
    case WM_KEYDOWN:
    case WM_KEYUP:
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP: {
      const bool down = m == WM_KEYDOWN || m == WM_SYSKEYDOWN, again = down && (l & 1 << 30);
      if (down && !again && (w == VK_F11 || (w == VK_RETURN && m == WM_SYSKEYDOWN))) {
        gwToggleFull();
        return 0;
      }
      if (down && !again && w == VK_F3) {
        send(GwEvent::METER);
        return 0;
      }
      if (down && w == VK_F4 && m == WM_SYSKEYDOWN) {
        altF4 = true;
        PostMessageW(h, WM_CLOSE, 0, 0);
        return 0;
      }
      const int k = macKey(l >> 16 & 0xff, l & 1 << 24);
      if (k >= 0 && !again && !(down && m == WM_SYSKEYDOWN && k != 128 && k != 129)) send(GwEvent::KEY, k, down);
      return 0;
    }
    case WM_CHAR:
    case WM_SYSCHAR:
      return 0;
    case WM_SYSCOMMAND:
      if ((w & 0xfff0) == SC_KEYMENU) return 0;
      if (((w & 0xfff0) == SC_SCREENSAVE || (w & 0xfff0) == SC_MONITORPOWER) && gwActive()) return 0;
      break;
    case WM_MOUSEACTIVATE:
      if (LOWORD(l) == HTCLIENT && GetForegroundWindow() != h) return MA_ACTIVATEANDEAT;  // that click only brings the window back
      break;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP: {
      const bool down = m == WM_LBUTTONDOWN || m == WM_RBUTTONDOWN;
      if (down)
        SetCapture(h);
      else if (!(w & (MK_LBUTTON | MK_RBUTTON)))
        ReleaseCapture();
      at(l, x, y);
      send(m == WM_LBUTTONDOWN || m == WM_LBUTTONUP ? GwEvent::LEFT : GwEvent::RIGHT, 0, down, x, y);
      return 0;
    }
    case WM_MOUSEMOVE:
      if (!grabbed) {
        at(l, x, y);
        send(GwEvent::POINT, 0, false, x, y);
      }
      return 0;
    case WM_MOUSEWHEEL:
      send(GwEvent::WHEEL, 0, false, 0, (float)GET_WHEEL_DELTA_WPARAM(w) / WHEEL_DELTA);
      return 0;
    case WM_INPUT: {
      RAWINPUT r;
      UINT n = sizeof r;
      if (grabbed && GetRawInputData((HRAWINPUT)l, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE) {
        const RAWMOUSE &q = r.data.mouse;
        const float k = 96.f / GetDpiForWindow(h);
        if (q.usFlags & MOUSE_MOVE_ABSOLUTE) {  // remote desktops and tablets tell places, not steps
          static LONG px = -1, py = -1;
          if (px >= 0)
            send(GwEvent::LOOK, 0, false, (q.lLastX - px) * k * GetSystemMetrics(SM_CXSCREEN) / 65535.f, (q.lLastY - py) * k * GetSystemMetrics(SM_CYSCREEN) / 65535.f);
          px = q.lLastX;
          py = q.lLastY;
        } else if (q.lLastX || q.lLastY)
          send(GwEvent::LOOK, 0, false, q.lLastX * k, q.lLastY * k);
      }
      break;
    }
    case WM_SETCURSOR:
      if (LOWORD(l) == HTCLIENT) {
        SetCursor(grabbed ? nullptr : LoadCursorW(nullptr, IDC_ARROW));
        return TRUE;
      }
      break;
    case WM_SETFOCUS:
      quietShift(true);
      return 0;
    case WM_KILLFOCUS:
      quietShift(false);
      send(GwEvent::AWAY);
      return 0;
    case WM_SIZE:
    case WM_MOVE:
    case WM_DISPLAYCHANGE:
      fence();
      send(GwEvent::PLACE);
      return 0;
    case WM_DPICHANGED: {
      const RECT *r = (const RECT *)l;
      if (!gwFull()) SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
      return 0;
    }
    case WM_GETMINMAXINFO:
      ((MINMAXINFO *)l)->ptMinTrackSize = {656, 399};
      return 0;
    case WM_ENTERSIZEMOVE:  // Windows keeps the loop to itself until the mouse lets go
    case WM_ENTERMENULOOP:
      SetTimer(h, 1, 16, nullptr);
      return 0;
    case WM_EXITSIZEMOVE:
    case WM_EXITMENULOOP:
      KillTimer(h, 1);
      return 0;
    case WM_TIMER:
      send(GwEvent::TICK);
      return 0;
    case WM_DEVICECHANGE:
      padLook = true;
      break;
    case WM_ERASEBKGND:
      return 1;
    case WM_PAINT:
      ValidateRect(h, nullptr);
      return 0;
    case WM_CLOSE:
      send(GwEvent::CLOSE, altF4);
      altF4 = false;
      return 0;
    case WM_ENDSESSION:
      if (w) send(GwEvent::CLOSE, 2);
      return 0;
  }
  return DefWindowProcW(h, m, w, l);
}

static void *glFind(const char *n) {
  void *p = (void *)wglGetProcAddress(n);
  if ((intptr_t)p <= 3 && (intptr_t)p >= -1) p = (void *)GetProcAddress(GetModuleHandleW(L"opengl32.dll"), n);
  return p;
}
bool gwOpen(int w, int h, const char *title, void (*on)(const GwEvent &)) {
  const HINSTANCE in = GetModuleHandleW(nullptr);
  WNDCLASSEXW c = {sizeof c};
  c.style = CS_OWNDC;
  c.lpfnWndProc = DefWindowProcW;
  c.hInstance = in;
  c.lpszClassName = L"GridlockProbe";
  RegisterClassExW(&c);
  c.lpfnWndProc = proc;
  c.lpszClassName = L"Gridlock02";
  c.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
  RegisterClassExW(&c);

  // The functions that make a modern context can only be asked for once an old one exists.
  const HWND probe = CreateWindowW(L"GridlockProbe", L"", WS_OVERLAPPED, 0, 0, 16, 16, nullptr, nullptr, in, nullptr);
  const HDC pdc = GetDC(probe);
  PIXELFORMATDESCRIPTOR pf = {sizeof pf, 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 32};
  SetPixelFormat(pdc, ChoosePixelFormat(pdc, &pf), &pf);
  const HGLRC old = wglCreateContext(pdc);
  wglMakeCurrent(pdc, old);
  const auto choose = (BOOL(WINAPI *)(HDC, const int *, const FLOAT *, UINT, int *, UINT *))wglGetProcAddress("wglChoosePixelFormatARB");
  const auto create = (HGLRC(WINAPI *)(HDC, HGLRC, const int *))wglGetProcAddress("wglCreateContextAttribsARB");

  RECT work;
  SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
  const int WW = work.right - work.left, WH = work.bottom - work.top;
  if (!w || !h) {
    h = std::min(WH * 88 / 100, WW * 92 / 100 * 9 / 16);
    w = h * 16 / 9;
  }
  RECT r = {0, 0, w, h};
  AdjustWindowRectExForDpi(&r, WS_OVERLAPPEDWINDOW, FALSE, 0, GetDpiForSystem());
  const int fw = r.right - r.left, fh = r.bottom - r.top;
  std::wstring name(strlen(title) + 1, 0);
  MultiByteToWideChar(CP_UTF8, 0, title, -1, &name[0], (int)name.size());
  wnd = CreateWindowW(L"Gridlock02", name.c_str(), WS_OVERLAPPEDWINDOW, work.left + (WW - fw) / 2, work.top + std::max(0, (WH - fh) / 2), fw, fh, nullptr,
                      nullptr, in, nullptr);
  dc = GetDC(wnd);
  int fmt = 0;
  UINT n = 0;
  const int want[] = {0x2001, 1, 0x2010, 1, 0x2011, 1, 0x2003, 0x2027, 0x2013, 0x202B, 0x2014, 24, 0};  // window, GL, double buffer, accelerated, RGBA, colour bits
  if (choose && create && choose(dc, want, nullptr, 1, &fmt, &n) && n) {
    DescribePixelFormat(dc, fmt, sizeof pf, &pf);
    SetPixelFormat(dc, fmt, &pf);
    const int at[] = {0x2091, 4, 0x2092, 1, 0x9126, 1, 0};  // 4.1 core
    rc = create(dc, nullptr, at);
  }
  wglMakeCurrent(nullptr, nullptr);
  wglDeleteContext(old);
  ReleaseDC(probe, pdc);
  DestroyWindow(probe);
  if (!rc || !wglMakeCurrent(dc, rc)) return false;
#define X(n, T) \
  if (!(gw_##n = (T)glFind(#n))) gwFail("The graphics driver lacks " #n ". Please update it.");
#include "gl_functions.inc"
#undef X
  const auto str = (const char *(WINAPI *)(unsigned))glFind("glGetString");
  if (str) fprintf(stderr, "OpenGL %s on %s\n", str(0x1F02), str(0x1F01)), fflush(stderr);
  if (const auto si = (SwapInterval)wglGetProcAddress("wglSwapIntervalEXT")) si(1);

  const RAWINPUTDEVICE rid = {1, 2, 0, wnd};
  RegisterRawInputDevices(&rid, 1, sizeof rid);
  SystemParametersInfoW(SPI_GETSTICKYKEYS, sizeof sticky, &sticky, 0);
  onEvent = on;
  ShowWindow(wnd, SW_SHOWNORMAL);
  SetForegroundWindow(wnd);
  return true;
}
void gwClose() {
  gwGrab(false);
  quietShift(false);
  onEvent = nullptr;
  ShowWindow(wnd, SW_HIDE);
}
// ---- gamepad ----
// XInput, found by name so that the game also starts where it is missing. Asking an empty slot takes Windows some milliseconds, so slots are only looked through
// when a device has come or gone.
GwPad gwPad;
struct PadState {
  DWORD n;
  WORD b;
  BYTE lt, rt;
  SHORT lx, ly, rx, ry;
};
static DWORD(WINAPI *padGet)(DWORD, PadState *) = nullptr;
static DWORD(WINAPI *padSet)(DWORD, WORD *) = nullptr;
static int padAt = -1;
static void pollPad() {
  static bool first = true;
  if (first) {
    first = false;
    for (const wchar_t *d : {L"xinput1_4.dll", L"xinput9_1_0.dll", L"xinput1_3.dll"})
      if (HMODULE m = LoadLibraryW(d)) {
        padGet = (decltype(padGet))(void *)GetProcAddress(m, "XInputGetState");
        padSet = (decltype(padSet))(void *)GetProcAddress(m, "XInputSetState");
        break;
      }
  }
  PadState s = {};
  if (padLook && padGet && padAt < 0)
    for (int i = 0; i < 4 && padAt < 0; i++)
      if (!padGet((DWORD)i, &s)) padAt = i;
  padLook = false;
  if (padAt < 0) return;
  if (padGet((DWORD)padAt, &s)) {
    padAt = -1;
    gwPad = GwPad();
    return;
  }
  auto stick = [](SHORT x, SHORT y, float dead, float &ox, float &oy) {
    const float a = x / 32767.f, b = y / 32767.f, l = sqrtf(a * a + b * b), k = l < dead ? 0 : std::min(1.f, (l - dead) / (.98f - dead)) / l;
    ox = a * k, oy = b * k;
  };
  stick(s.lx, s.ly, .20f, gwPad.lx, gwPad.ly);
  stick(s.rx, s.ry, .18f, gwPad.rx, gwPad.ry);
  gwPad.ry = -gwPad.ry;
  gwPad.lt = std::max(0.f, (s.lt - 20) / 235.f), gwPad.rt = std::max(0.f, (s.rt - 20) / 235.f);
  static const WORD bit[] = {0x1000, 0x2000, 0x4000, 0x8000, 0x100, 0x200, 0x40, 0x80, 0x10, 0x20, 1, 2, 4, 8};
  unsigned b = 0;
  for (int i = 0; i < 14; i++) b |= s.b & bit[i] ? 1u << i : 0;
  gwPad.hits |= b & ~gwPad.buttons;
  gwPad.buttons = b;
  gwPad.on = true;
}
void gwRumble(float heavy, float light) {
  static WORD was[2] = {};
  if (!padSet || padAt < 0) return;
  WORD v[2] = {(WORD)(std::min(1.f, std::max(0.f, heavy)) * 65535), (WORD)(std::min(1.f, std::max(0.f, light)) * 65535)};
  if (abs(v[0] - was[0]) < 1500 && abs(v[1] - was[1]) < 1500 && (v[0] || !was[0]) && (v[1] || !was[1])) return;
  was[0] = v[0], was[1] = v[1];
  padSet((DWORD)padAt, v);
}
void gwPump() {
  MSG m;
  while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
    TranslateMessage(&m);
    DispatchMessageW(&m);
  }
  pollPad();
}
void gwSize(int &w, int &h) {
  RECT r;
  GetClientRect(wnd, &r);
  if (r.right > 0 && r.bottom > 0) w = r.right, h = r.bottom;
}
bool gwActive() { return GetForegroundWindow() == wnd; }
bool gwSeen() { return IsWindowVisible(wnd) && !IsIconic(wnd); }
bool gwPointerInside() {
  POINT p;
  RECT r;
  GetCursorPos(&p);
  ScreenToClient(wnd, &p);
  GetClientRect(wnd, &r);
  return PtInRect(&r, p);
}
static WINDOWPLACEMENT was = {sizeof was};
bool gwFull() { return !(GetWindowLongW(wnd, GWL_STYLE) & WS_CAPTION); }
void gwToggleFull() {
  const LONG s = GetWindowLongW(wnd, GWL_STYLE);
  if (!gwFull()) {
    MONITORINFO m = {sizeof m};
    GetWindowPlacement(wnd, &was);
    GetMonitorInfoW(MonitorFromWindow(wnd, MONITOR_DEFAULTTONEAREST), &m);
    SetWindowLongW(wnd, GWL_STYLE, s & ~WS_OVERLAPPEDWINDOW);
    // One line taller than the screen: a window that fits it exactly is taken off the desktop by the driver, and the beat with it.
    SetWindowPos(wnd, HWND_TOP, m.rcMonitor.left, m.rcMonitor.top, m.rcMonitor.right - m.rcMonitor.left, m.rcMonitor.bottom - m.rcMonitor.top + 1,
                 SWP_FRAMECHANGED | SWP_NOOWNERZORDER);
  } else {
    SetWindowLongW(wnd, GWL_STYLE, s | WS_OVERLAPPEDWINDOW);
    SetWindowPlacement(wnd, &was);
    SetWindowPos(wnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED | SWP_NOOWNERZORDER);
  }
}
double gwHz() {
  MONITORINFOEXW m = {};
  m.cbSize = sizeof m;
  DEVMODEW d = {};
  d.dmSize = sizeof d;
  GetMonitorInfoW(MonitorFromWindow(wnd, MONITOR_DEFAULTTONEAREST), &m);
  return EnumDisplaySettingsW(m.szDevice, ENUM_CURRENT_SETTINGS, &d) ? d.dmDisplayFrequency : 60;
}
bool gwWaits() {
  static const auto get = (int(WINAPI *)())wglGetProcAddress("wglGetSwapIntervalEXT");
  return get && get() == 1;
}
// The control panel of the graphics driver can switch waiting for the screen off for every program, and then it does not say so when asked for it, only when
// asked about it. The desktop's own beat takes its place: without one pictures tear, and a moving car drags a double edge behind it.
void gwSwap() { static const bool waits = gwWaits();
  SwapBuffers(dc);
  if (!waits && gwSeen()) DwmFlush();
}
void gwIcon(const uint8_t *px, int n) {
  BITMAPV5HEADER b = {};
  b.bV5Size = sizeof b;
  b.bV5Width = n;
  b.bV5Height = -n;
  b.bV5Planes = 1;
  b.bV5BitCount = 32;
  b.bV5Compression = BI_BITFIELDS;
  b.bV5RedMask = 0xff0000;
  b.bV5GreenMask = 0xff00;
  b.bV5BlueMask = 0xff;
  b.bV5AlphaMask = 0xff000000;
  void *q = nullptr;
  const HDC s = GetDC(nullptr);
  const HBITMAP colour = CreateDIBSection(s, (BITMAPINFO *)&b, DIB_RGB_COLORS, &q, nullptr, 0), mask = CreateBitmap(n, n, 1, 1, nullptr);
  ReleaseDC(nullptr, s);
  if (!q) return;
  for (int i = 0; i < n * n; i++) {
    const uint8_t *p = px + i * 4;
    const int a = p[3], k = a ? a : 1;
    ((uint32_t *)q)[i] = (uint32_t)a << 24 | std::min(255, p[0] * 255 / k) << 16 | std::min(255, p[1] * 255 / k) << 8 | std::min(255, p[2] * 255 / k);
  }
  ICONINFO i = {TRUE, 0, 0, mask, colour};
  const HICON ic = CreateIconIndirect(&i);
  SendMessageW(wnd, WM_SETICON, ICON_BIG, (LPARAM)ic);
  SendMessageW(wnd, WM_SETICON, ICON_SMALL, (LPARAM)ic);
  DeleteObject(colour);
  DeleteObject(mask);
}
char gwKeyLabel(char letter) {
  static const uint8_t SCAN[] = {30, 48, 46, 32, 18, 33, 34, 35, 23, 36, 37, 38, 50, 49, 24, 25, 16, 19, 31, 20, 22, 47, 17, 45, 21, 44};
  const UINT vk = MapVirtualKeyW(SCAN[letter - 'A'], MAPVK_VSC_TO_VK), c = vk ? MapVirtualKeyW(vk, MAPVK_VK_TO_CHAR) & 0x7fffffff : 0;
  return c > 32 && c < 127 ? (char)toupper((int)c) : letter;
}
void gwSetup() {
  _set_fmode(_O_BINARY);
  timeBeginPeriod(1);
  // Laptops: no efficiency cores and no slowed-down clocks or timers for this program, plugged in or not.
  PROCESS_POWER_THROTTLING_STATE p = {PROCESS_POWER_THROTTLING_CURRENT_VERSION, PROCESS_POWER_THROTTLING_EXECUTION_SPEED, 0};
  SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &p, sizeof p);
  SetPriorityClass(GetCurrentProcess(), ABOVE_NORMAL_PRIORITY_CLASS);
}

const uint8_t *gwPack(const char *name, size_t &n) {
  n = 0;
  HRSRC h = FindResourceA(nullptr, name, (LPCSTR)RT_RCDATA);
  HGLOBAL g = h ? LoadResource(nullptr, h) : nullptr;
  if (!g) return nullptr;
  n = SizeofResource(nullptr, h);
  return (const uint8_t *)LockResource(g);
}
