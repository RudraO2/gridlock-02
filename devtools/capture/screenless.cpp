// The Windows side of the capture tool: a graphics context behind a window that is never shown, pictures to disk, and the rules for running beside a game.
// Takes the whole platform layer of the game as it is and opens nothing of it.
#define _WIN32_WINNT 0x0A00
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define UNICODE
#define _UNICODE
#include CAPTURE_PLATFORM

#include <psapi.h>
#include <tlhelp32.h>

PFNGLQUERYCOUNTERPROC xQueryCounter;
PFNGLREADPIXELSPROC xReadPixels;
PFNGLGETERRORPROC xGetError;

// ---- rules ------------------------------------------------------------------
// The name of a game that is running, or null. The player's game always comes first.
const char *capBlocked() {
  static char name[64];
  const HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (s == INVALID_HANDLE_VALUE) return nullptr;
  PROCESSENTRY32W e = {sizeof e};
  bool found = false;
  for (BOOL ok = Process32FirstW(s, &e); ok && !found; ok = Process32NextW(s, &e))
    if (e.th32ProcessID != GetCurrentProcessId() && (!_wcsicmp(e.szExeFile, L"gridlock.exe") || !_wcsicmp(e.szExeFile, L"test.exe"))) {
      WideCharToMultiByte(CP_UTF8, 0, e.szExeFile, -1, name, sizeof name, nullptr, nullptr);
      found = true;
    }
  CloseHandle(s);
  return found ? name : nullptr;
}
double capMemory() {
  PROCESS_MEMORY_COUNTERS_EX c = {};
  c.cb = sizeof c;
  GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS *)&c, sizeof c);
  return c.WorkingSetSize / 1048576.0;  // what it keeps in the machine's memory; the driver reserves far more than that
}
// The speed the graphics card runs at just now in MHz, 0 when it cannot be asked: a laptop changes it with the heat, and times with it.
int capClock() {
  static int(__stdcall * ask)(void *, int, unsigned *) = nullptr;
  static void *card = nullptr;
  static bool tried = false;
  if (!tried) {
    tried = true;
    if (const HMODULE m = LoadLibraryW(L"nvml.dll")) {
      const auto init = (int(__stdcall *)())(void *)GetProcAddress(m, "nvmlInit_v2");
      const auto get = (int(__stdcall *)(unsigned, void **))(void *)GetProcAddress(m, "nvmlDeviceGetHandleByIndex_v2");
      if (init && get && !init() && !get(0, &card)) ask = (decltype(ask))(void *)GetProcAddress(m, "nvmlDeviceGetClockInfo");
    }
  }
  unsigned mhz = 0;
  return ask && !ask(card, 0, &mhz) ? (int)mhz : 0;
}
// Below-normal priority, no dialogs, and an end that comes whatever happens: too long, too much memory, or a game starting.
void capLimits(double seconds, double megabytes) {
  SetEnvironmentVariableA("GRIDLOCK_QUIET", "1");
  SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
  SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS);
  _set_fmode(_O_BINARY);
  timeBeginPeriod(1);
  std::thread([=] {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
    for (const double t0 = gwNow();; Sleep(250)) {
      const char *why = gwNow() - t0 > seconds ? "time limit reached" : capMemory() > megabytes ? "memory limit reached" : capBlocked() ? "a game has been started" : nullptr;
      if (!why) continue;
      fprintf(stderr, "capture: %s, stopping\n", why);
      fflush(stderr);
      fflush(stdout);
      TerminateProcess(GetCurrentProcess(), 4);
    }
  }).detach();
}

// ---- the context --------------------------------------------------------------
bool capOpen(std::string &chip) {
  const HINSTANCE in = GetModuleHandleW(nullptr);
  WNDCLASSEXW c = {sizeof c};
  c.style = CS_OWNDC;
  c.lpfnWndProc = DefWindowProcW;
  c.hInstance = in;
  c.lpszClassName = L"GridlockCapture";
  RegisterClassExW(&c);
  auto hidden = [&] { return CreateWindowExW(WS_EX_NOACTIVATE, c.lpszClassName, L"", WS_POPUP, 0, 0, 16, 16, nullptr, nullptr, in, nullptr); };
  const HWND probe = hidden();
  const HDC pdc = GetDC(probe);
  PIXELFORMATDESCRIPTOR pf = {sizeof pf, 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 32};
  SetPixelFormat(pdc, ChoosePixelFormat(pdc, &pf), &pf);
  const HGLRC old = wglCreateContext(pdc);
  wglMakeCurrent(pdc, old);
  const auto choose = (BOOL(WINAPI *)(HDC, const int *, const FLOAT *, UINT, int *, UINT *))wglGetProcAddress("wglChoosePixelFormatARB");
  const auto create = (HGLRC(WINAPI *)(HDC, HGLRC, const int *))wglGetProcAddress("wglCreateContextAttribsARB");
  wnd = hidden();
  dc = GetDC(wnd);
  int fmt = 0;
  UINT n = 0;
  const int want[] = {0x2001, 1, 0x2010, 1, 0x2011, 1, 0x2003, 0x2027, 0x2013, 0x202B, 0x2014, 24, 0};  // as the game asks for it
  if (choose && create && choose(dc, want, nullptr, 1, &fmt, &n) && n) {
    DescribePixelFormat(dc, fmt, sizeof pf, &pf);
    SetPixelFormat(dc, fmt, &pf);
    const int at[] = {0x2091, 4, 0x2092, 1, 0x9126, 1, 0};
    rc = create(dc, nullptr, at);
  }
  wglMakeCurrent(nullptr, nullptr);
  wglDeleteContext(old);
  ReleaseDC(probe, pdc);
  DestroyWindow(probe);
  if (!rc || !wglMakeCurrent(dc, rc)) return false;
#define X(n, T) \
  if (!(gw_##n = (T)glFind(#n))) return false;
#include CAPTURE_GL_LIST
#undef X
  xQueryCounter = (PFNGLQUERYCOUNTERPROC)glFind("glQueryCounter");
  xReadPixels = (PFNGLREADPIXELSPROC)glFind("glReadPixels");
  xGetError = (PFNGLGETERRORPROC)glFind("glGetError");
  if (const auto str = (const char *(WINAPI *)(unsigned))glFind("glGetString")) chip = std::string(str(0x1F01)) + ", " + str(0x1F02);
  return xQueryCounter && xReadPixels && xGetError;
}

// ---- pictures --------------------------------------------------------------------
extern "C" {
struct GpInput {
  UINT32 version;
  void *debug;
  BOOL noThread, noCodecs;
};
int WINAPI GdiplusStartup(ULONG_PTR *, const GpInput *, void *);
int WINAPI GdipCreateBitmapFromScan0(int w, int h, int stride, int format, BYTE *px, void **out);
int WINAPI GdipSaveImageToFile(void *image, const WCHAR *path, const CLSID *encoder, const void *);
int WINAPI GdipDisposeImage(void *);
}
// rgb: w x h pixels of three bytes, the lowest row first as OpenGL hands them over.
bool capSave(const char *path, const uint8_t *rgb, int w, int h) {
  static ULONG_PTR token = 0;
  const GpInput in = {1, nullptr, FALSE, FALSE};
  if (!token && GdiplusStartup(&token, &in, nullptr)) return false;
  const int stride = (w * 3 + 3) & ~3;
  std::vector<uint8_t> px((size_t)stride * h);
  for (int y = 0; y < h; y++) {
    const uint8_t *a = rgb + (size_t)(h - 1 - y) * w * 3;
    uint8_t *b = &px[(size_t)y * stride];
    for (int x = 0; x < w; x++) b[x * 3] = a[x * 3 + 2], b[x * 3 + 1] = a[x * 3 + 1], b[x * 3 + 2] = a[x * 3];
  }
  static const CLSID png = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e}};
  void *image = nullptr;
  wchar_t wide[1024];
  MultiByteToWideChar(CP_UTF8, 0, path, -1, wide, 1024);
  if (GdipCreateBitmapFromScan0(w, h, stride, 0x21808, px.data(), &image)) return false;
  const bool ok = !GdipSaveImageToFile(image, wide, &png, nullptr);
  GdipDisposeImage(image);
  return ok;
}
