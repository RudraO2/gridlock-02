// Android, and the test rig of tools/lab on Linux, in place of the macOS headers gridlock.cpp uses. The game keeps speaking desktop OpenGL 4.1: every call goes
// through a pointer, and es.cpp puts OpenGL ES behind it where that is all there is. Implemented in platform.cpp, es.cpp and, on the phone, app.cpp.
#pragma once
#include <fcntl.h>
#include <pwd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#ifndef APIENTRY
#define APIENTRY
#endif
#include "../windows/glcorearb.h"
#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#endif
#include "../windows/gl_names.h"
#include "../shared/platform_api.h"

// Fills in the pointers. get finds a function of the driver by its name; es: the driver speaks OpenGL ES 3.1 or later. Without get nothing is ever drawn and
// every call returns at once, which is enough to play the game by script.
void gwLoadGL(void *(*get)(const char *), bool es);
