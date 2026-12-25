// Host-test stubs only: the SDL and app pieces that the graphics core calls but that this test does not run.
#include <SDL3/SDL.h>
#include "SexyAppBase.h"
#include "graphics/GLInterface.h"
#include "graphics/MemoryImage.h"
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <cstdlib>

extern "C" {
Uint64 SDL_GetPerformanceCounter(void) { return 0; }
Uint64 SDL_GetPerformanceFrequency(void) { return 1; }
void SDL_LogMessage(int, SDL_LogPriority, const char* fmt, ...) { (void)fmt; }
void SDL_free(void* p) { std::free(p); }
char* SDL_iconv_string(const char*, const char*, const char*, size_t) { return nullptr; }
size_t SDL_strlcpy(char* d, const char* s, size_t n) { size_t l = std::strlen(s); if (n) { size_t c = l < n - 1 ? l : n - 1; std::memcpy(d, s, c); d[c] = 0; } return l; }
}

namespace Sexy {
bool GLInterface::RecoverBits(MemoryImage*) { return false; }
void SexyAppBase::AddMemoryImage(MemoryImage*) {}
void SexyAppBase::RemoveMemoryImage(MemoryImage*) {}
void SexyAppBase::Remove3DData(MemoryImage*) {}
MemoryImage* SexyAppBase::CopyImage(Image*) { return nullptr; }
}
