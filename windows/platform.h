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

#include "../shared/platform_api.h"
