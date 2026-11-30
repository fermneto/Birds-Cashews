#include "gfx/GL.h"

#ifdef _WIN32
#include <SDL.h>

#define BIRDS_GL_DEFINE(type, name) type birds_##name = nullptr;
BIRDS_GL_FUNCTIONS(BIRDS_GL_DEFINE)
#undef BIRDS_GL_DEFINE

bool loadGlFunctions() {
    bool complete = true;
#define BIRDS_GL_LOAD(type, name)                                                  \
    birds_##name = reinterpret_cast<type>(SDL_GL_GetProcAddress(#name));           \
    complete = complete && birds_##name != nullptr;
    BIRDS_GL_FUNCTIONS(BIRDS_GL_LOAD)
#undef BIRDS_GL_LOAD
    return complete;
}
#else
bool loadGlFunctions() { return true; }
#endif
