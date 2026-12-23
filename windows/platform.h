// Windows stand-in for the macOS headers gridlock.cpp uses. windows.h stays out of here on purpose: its macros and names
// clash with the game's. Everything is implemented in platform.cpp.
#pragma once
#include <direct.h>
#include <fcntl.h>
#include <io.h>
#include <process.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdio>

// ---- OpenGL -----------------------------------------------------------------
#ifndef APIENTRY
#define APIENTRY __stdcall
#endif
#include "glcorearb.h"
#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#endif
#include "gl_names.h"

// ---- the few POSIX calls Windows spells differently --------------------------
#define PROT_READ 1
#define PROT_WRITE 2
#define MAP_ANON 1
#define MAP_PRIVATE 2
void *mmap(void *, size_t bytes, int, int, int, int);
int munmap(void *p, size_t bytes);
static inline int mkdir(const char *p, int) { return _mkdir(p); }
static inline int fsync(int f) { return _commit(f); }
int gwReplaceFile(const char *from, const char *to);  // rename() that may overwrite, as on macOS

// ---- Core Graphics and Core Text, as much as the game paints with ------------
struct CGPoint { double x, y; };
struct CGSize { double width, height; };
struct CGRect { CGPoint origin; CGSize size; };
static inline CGRect CGRectMake(double x, double y, double w, double h) { return {{x, y}, {w, h}}; }

struct GwObject { virtual ~GwObject() {} };
struct GwContext;
struct GwFont;
struct GwLine;
typedef GwContext *CGContextRef;
typedef const GwFont *CTFontRef;
typedef const GwLine *CTLineRef;
typedef const struct GwString *CFStringRef;
typedef const struct GwDict *CFDictionaryRef;
typedef const struct GwAttr *CFAttributedStringRef;
typedef int CGColorSpaceRef;  // components a pixel has
typedef uint16_t UniChar, CGGlyph;
enum { kCFStringEncodingUTF8, kCTFontOrientationHorizontal = 0 };
enum { kCGImageAlphaNone, kCGImageAlphaPremultipliedLast };
enum { kCGLineCapButt, kCGLineCapRound };
enum { kCGLineJoinRound };
enum { kCGTextFill, kCGTextFillStroke };
enum { kCGBlendModeClear };
static const int CGAffineTransformIdentity = 0, kCFTypeDictionaryKeyCallBacks = 0, kCFTypeDictionaryValueCallBacks = 0;
static const void *const kCTFontAttributeName = nullptr, *const kCTForegroundColorFromContextAttributeName = nullptr, *const kCFBooleanTrue = nullptr;

static inline CGColorSpaceRef CGColorSpaceCreateDeviceRGB() { return 4; }
static inline CGColorSpaceRef CGColorSpaceCreateDeviceGray() { return 1; }
static inline void CGColorSpaceRelease(CGColorSpaceRef) {}
CGContextRef CGBitmapContextCreate(void *px, size_t w, size_t h, size_t bits, size_t stride, CGColorSpaceRef cs, int alpha);
void CGContextRelease(CGContextRef);
void CGContextSaveGState(CGContextRef);
void CGContextRestoreGState(CGContextRef);
void CGContextTranslateCTM(CGContextRef, double x, double y);
void CGContextScaleCTM(CGContextRef, double x, double y);
void CGContextRotateCTM(CGContextRef, double a);
void CGContextClipToRect(CGContextRef, CGRect);
void CGContextSetRGBFillColor(CGContextRef, double r, double g, double b, double a);
void CGContextSetRGBStrokeColor(CGContextRef, double r, double g, double b, double a);
void CGContextSetGrayFillColor(CGContextRef, double g, double a);
void CGContextSetLineWidth(CGContextRef, double w);
void CGContextSetLineCap(CGContextRef, int);
static inline void CGContextSetLineJoin(CGContextRef, int) {}  // always round, all the game asks for
void CGContextSetBlendMode(CGContextRef, int);
void CGContextSetTextDrawingMode(CGContextRef, int);
void CGContextSetTextPosition(CGContextRef, double x, double y);
static inline void CGContextSetTextMatrix(CGContextRef, int) {}
void CGContextFillRect(CGContextRef, CGRect);
void CGContextClearRect(CGContextRef, CGRect);
void CGContextStrokeRect(CGContextRef, CGRect);
void CGContextFillEllipseInRect(CGContextRef, CGRect);
void CGContextStrokeEllipseInRect(CGContextRef, CGRect);
void CGContextMoveToPoint(CGContextRef, double x, double y);
void CGContextAddLineToPoint(CGContextRef, double x, double y);
void CGContextAddQuadCurveToPoint(CGContextRef, double cx, double cy, double x, double y);
void CGContextClosePath(CGContextRef);
void CGContextFillPath(CGContextRef);
void CGContextStrokePath(CGContextRef);

CFStringRef CFStringCreateWithCString(const void *, const char *utf8, int);
CFDictionaryRef CFDictionaryCreate(const void *, const void **k, const void **v, int n, const int *, const int *);
CFAttributedStringRef CFAttributedStringCreate(const void *, CFStringRef, CFDictionaryRef);
CTFontRef CTFontCreateWithName(CFStringRef, double size, const void *);
CTLineRef CTLineCreateWithAttributedString(CFAttributedStringRef);
double CTLineGetTypographicBounds(CTLineRef, void *, void *, void *);
void CTLineDraw(CTLineRef, CGContextRef);
double CTFontGetCapHeight(CTFontRef);
bool CTFontGetGlyphsForCharacters(CTFontRef, const UniChar *, CGGlyph *, long n);
void CTFontGetBoundingRectsForGlyphs(CTFontRef, int, const CGGlyph *, CGRect *, long n);
void CTFontGetAdvancesForGlyphs(CTFontRef, int, const CGGlyph *, CGSize *, long n);
void CTFontDrawGlyphs(CTFontRef, const CGGlyph *, const CGPoint *, size_t n, CGContextRef);
void CFRelease(CFStringRef);
void CFRelease(CFDictionaryRef);
void CFRelease(CFAttributedStringRef);
void CFRelease(CTFontRef);
void CFRelease(CTLineRef);

// ---- sound: calls back for n stereo samples, separate channels ---------------
struct GwAudio;
GwAudio *gwAudioStart(void (*fill)(void *self, float *l, float *r, int n), void *self, int rate);
void gwAudioStop(GwAudio *);
float gwAudioPeak();  // the loudest sample handed to the device since the last call

// ---- window -------------------------------------------------------------------
struct GwEvent {
  enum Type { KEY, LEFT, RIGHT, LOOK, POINT, WHEEL, AWAY, PLACE, CLOSE, TICK, METER } type;
  int code;     // KEY: macOS key code, 128 shift, 129 control. CLOSE: 1 when it came from the keyboard
  bool down;    // KEY, LEFT, RIGHT
  float x, y;   // LOOK: movement. POINT and buttons: place in the picture, 0..1 from the top left. WHEEL: notches in y
};
bool gwOpen(int w, int h, const char *title, void (*on)(const GwEvent &));
void gwClose();
void gwPump();
void gwSize(int &w, int &h);
bool gwActive();
bool gwSeen();
bool gwPointerInside();
void gwGrab(bool on);
void gwToggleFull();
bool gwFull();
double gwHz();
void gwSwap();
void gwIcon(const uint8_t *rgba, int n);  // premultiplied, n x n
char gwKeyLabel(char letter);             // what is printed on the key that is `letter` on a US keyboard
const uint8_t *gwPack(const char *name, size_t &n);  // recordings packed into the program (VOICES, SOUNDS), or null
void gwFail(const char *text);
double gwNow();
void gwSleep(double seconds);
bool gwWaits();  // the driver says it holds pictures back for the screen
void gwSetup();  // before anything else

