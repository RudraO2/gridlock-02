// OpenGL ES behind the desktop OpenGL the game speaks. To be filled in with the port; the test rig only needs it to link.
#include "platform.h"
void *esFind(const char *name, void *(*get)(const char *)) { return get(name); }
