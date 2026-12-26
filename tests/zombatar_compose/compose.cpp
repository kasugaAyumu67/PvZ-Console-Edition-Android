// Composes a Zombatar avatar the way ZombatarWidget::DrawPartImage does: parts in layer order, offsets from the layout,
// and the colour only on the part's mask (SetColorizeImages). Host test, uses the framework's Graphics.
#include "graphics/Graphics.h"
#include "graphics/MemoryImage.h"
#include "imagelib/ImageLib.h"
#include "Zombatar.h"
#include "zombatar_compose.h"
#include <cstdio>
#include <vector>

namespace Sexy { SexyAppBase* gSexyAppBase = nullptr; }

using Sexy::Image;

static Image* LoadPng(const char* path)
{
    ImageLib::Image* li = ImageLib::GetImage(path, false);
    if (!li) return nullptr;
    auto* m = new Sexy::MemoryImage();
    m->SetBits(li->mBits.get(), li->mWidth, li->mHeight, true);
    return m;
}

int main(int argc, char** argv)
{
    if (argc < 3) { std::fprintf(stderr, "usage: compose <out.ppm> <dir>\n"); return 2; }
    const std::string dir = argv[2];
    Image* bg = LoadPng((dir + "/bg.jpg").c_str());
    Image* clothes = LoadPng((dir + "/clothes1.png").c_str());
    Image* hair = LoadPng((dir + "/hair1.png").c_str());
    Image* hairMask = LoadPng((dir + "/hair1_mask.png").c_str());
    Image* eyewear = LoadPng((dir + "/eyewear1.png").c_str());
    Image* eyewearMask = LoadPng((dir + "/eyewear1_mask.png").c_str());
    if (!bg || !clothes || !hair || !eyewear) { std::fprintf(stderr, "missing image\n"); return 1; }

    Sexy::MemoryImage canvas;
    canvas.Create(bg->GetWidth(), bg->GetHeight());
    Sexy::Graphics g(&canvas);
    g.DrawImage(bg, 0, 0);

    const int cx = canvas.GetWidth() / 2 - 40, cy = canvas.GetHeight() / 2 - 80;
    // Layer order from the layout: lower draw order first, as the widget does.
    zombatar::DrawPart(&g, clothes, nullptr, GetPartLayout(ZOMBATAR_PAGE_CLOTHES, 0), cx, cy, 0, false);
    zombatar::DrawPart(&g, hair, hairMask, GetPartLayout(ZOMBATAR_PAGE_HAIR, 0), cx, cy, 14, true);
    zombatar::DrawPart(&g, eyewear, eyewearMask, GetPartLayout(ZOMBATAR_PAGE_EYEWEAR, 0), cx, cy, 27, true);

    std::FILE* f = std::fopen(argv[1], "wb");
    if (!f) return 1;
    std::fprintf(f, "P6\n%d %d\n255\n", canvas.GetWidth(), canvas.GetHeight());
    const uint32_t* bits = canvas.GetBits();
    for (int i = 0; i < canvas.GetWidth() * canvas.GetHeight(); ++i) {
        const uint32_t p = bits[i];
        const unsigned char rgb[3] = {uint8_t(p >> 16), uint8_t(p >> 8), uint8_t(p)};
        std::fwrite(rgb, 1, 3, f);
    }
    std::fclose(f);
    std::printf("composed %dx%d\n", canvas.GetWidth(), canvas.GetHeight());
    return 0;
}
