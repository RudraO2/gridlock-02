// The few calls of Android's native_window.h the game uses, for tools/phone (Ubuntu has the other headers in packages, not this one).
#pragma once
#include <stdint.h>
struct ANativeWindow;
typedef struct ANativeWindow ANativeWindow;
typedef struct ARect { int32_t left, top, right, bottom; } ARect;
extern "C" {
int32_t ANativeWindow_getWidth(ANativeWindow *);
int32_t ANativeWindow_getHeight(ANativeWindow *);
int32_t ANativeWindow_setBuffersGeometry(ANativeWindow *, int32_t w, int32_t h, int32_t format);
}
