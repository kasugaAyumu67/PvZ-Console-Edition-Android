#include "graphics/MemoryImage.h"
#include "graphics/Graphics.h"
#include "imagelib/ImageLib.h"
#include <cstdio>
namespace Sexy { SexyAppBase* gSexyAppBase = nullptr; }  // the test has no app object
// The framework only reads PNG; the test writes PPM and the host converts it to PNG to look at it.
int main(int argc, char** argv) {
    if (argc < 3) { std::fprintf(stderr, "usage: test <input.png> <out.ppm>\n"); return 2; }
    ImageLib::Image* li = ImageLib::GetImage(argv[1], false);
    if (!li) { std::fprintf(stderr, "load failed\n"); return 1; }
    Sexy::MemoryImage src;
    src.SetBits(li->mBits.get(), li->mWidth, li->mHeight, true);
    Sexy::MemoryImage dst;
    dst.Create(320, 240);
    Sexy::Graphics g(&dst);
    g.SetColor(Sexy::Color(40, 80, 40));
    g.FillRect(0, 0, 320, 240);
    g.DrawImage(&src, 20, 20);
    std::printf("src %dx%d -> dst %dx%d\n", src.GetWidth(), src.GetHeight(), dst.GetWidth(), dst.GetHeight());
    FILE* f = std::fopen(argv[2], "wb");
    if (!f) return 1;
    std::fprintf(f, "P6\n%d %d\n255\n", dst.GetWidth(), dst.GetHeight());
    const uint32_t* bits = dst.GetBits();
    for (int i = 0; i < dst.GetWidth() * dst.GetHeight(); ++i) {
        const uint32_t p = bits[i];
        const unsigned char rgb[3] = {static_cast<unsigned char>(p >> 16), static_cast<unsigned char>(p >> 8), static_cast<unsigned char>(p)};
        std::fwrite(rgb, 1, 3, f);
    }
    std::fclose(f);
    return 0;
}
