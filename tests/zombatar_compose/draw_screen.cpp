// Draws the Zombatar creation screen with the images of GOTY: background, tabs, the grid of one page, the colour
// swatches and a preview of the avatar. Geometry comes from zombatar_layout, state from zombatar_draft, and the
// avatar from zombatar::DrawPart. Host test; output is a PPM.
#include "graphics/Graphics.h"
#include "graphics/MemoryImage.h"
#include "imagelib/ImageLib.h"
#include "Zombatar.h"
#include "zombatar_compose.h"
#include "zombatar_draft.h"
#include "zombatar_layout.h"
#include <algorithm>
#include <cstdio>
#include <string>

namespace Sexy { SexyAppBase* gSexyAppBase = nullptr; }
using Sexy::Image;
using namespace zombatar;

static Image* LoadPng(const std::string& path)
{
    ImageLib::Image* li = ImageLib::GetImage(path, false);
    if (!li) return nullptr;
    auto* m = new Sexy::MemoryImage();
    m->SetBits(li->mBits.get(), li->mWidth, li->mHeight, true);
    return m;
}

static const char* kTabNames[NUM_ZOMBATAR_PAGES] = {"skin", "hair", "fhair", "tidbits", "eyewear", "clothes", "accessory", "hats", "backdrops"};

int main(int argc, char** argv)
{
    if (argc < 3) { std::fprintf(stderr, "usage: draw_screen <out.ppm> <dir>\n"); return 2; }
    const std::string dir = argv[2];
    Image* bg = LoadPng(dir + "/bg.jpg");
    Image* widgetBg = LoadPng(dir + "/widget_bg.png");
    Image* innerBg = LoadPng(dir + "/inner_bg.png");
    Image* cellBg = LoadPng(dir + "/cell_bg.png");
    Image* swatch = LoadPng(dir + "/colorpicker.png");
    if (!bg || !widgetBg || !innerBg || !cellBg || !swatch) { std::fprintf(stderr, "missing image\n"); return 1; }

    // Sizes come from the images, as in the widget.
    ScreenSizes sizes;
    sizes.cellW = cellBg->GetWidth();   sizes.cellH = cellBg->GetHeight();
    sizes.swatchW = swatch->GetWidth(); sizes.swatchH = swatch->GetHeight();
    Image* tab0 = LoadPng(dir + "/tab_skin.png");
    sizes.tabW = tab0->GetWidth();      sizes.tabH = tab0->GetHeight();

    // State: a hair choice with a colour, so the swatches are shown.
    Draft draft;
    draft.SelectPart(ZOMBATAR_PAGE_HAIR, 0);
    draft.SelectColor(ZOMBATAR_PAGE_HAIR, 14);
    const ZombatarPage page = ZOMBATAR_PAGE_HAIR;

    Sexy::MemoryImage canvas;
    canvas.Create(bg->GetWidth(), bg->GetHeight());
    Sexy::Graphics g(&canvas);
    g.DrawImage(bg, 0, 0);
    g.DrawImage(widgetBg, 25, 25);     // ZOMBATAR_PANEL_X/Y
    g.DrawImage(innerBg, 152, 125);    // ZOMBATAR_INNER_X/Y

    // Tabs (every page), the current one first in the code path only to show the position.
    for (int p = 0; p < NUM_ZOMBATAR_PAGES; p++) {
        Image* t = LoadPng(dir + "/tab_" + kTabNames[p] + ".png");
        if (!t) continue;
        const Rect r = PageTabRect(p, sizes);
        g.DrawImage(t, r.x, r.y);
    }

    // Grid of the page: a cell per item, the thumbnail of the part in each cell.
    const int items = kItemsPerPage[page];
    Image* cellNone = LoadPng(dir + "/cell_none.png");
    Image* cellHighlight = LoadPng(dir + "/cell_highlight.png");
    const int chosen = draft.Part(page);
    for (int i = 0; i < items && i < 17; i++) {
        const Rect r = ItemRect(i, sizes);
        const int realIndex = RealPartIndex(0, i);
        g.DrawImage(realIndex == chosen && cellHighlight ? cellHighlight : cellBg, r.x, r.y);
        Image* thumb = LoadPng(dir + "/hair" + std::to_string(i + 1) + ".png");
        if (thumb) {
            // Scale into the cell keeping the proportions, then colour it like the chosen hair colour.
            const double k = std::min(double(r.w - 12) / thumb->GetWidth(), double(r.h - 12) / thumb->GetHeight());
            const int tw = int(thumb->GetWidth() * k), th = int(thumb->GetHeight() * k);
            const int tx = r.x + (r.w - tw) / 2, ty = r.y + (r.h - th) / 2;
            g.SetColorizeImages(true);
            g.SetColor(ZombatarGetColor(draft.Color(page)));
            g.DrawImage(thumb, Sexy::Rect(tx, ty, tw, th), Sexy::Rect(0, 0, thumb->GetWidth(), thumb->GetHeight()));
            g.SetColorizeImages(false);
            g.SetColor(Sexy::Color::White);
        }
    }

    // The "none" cell comes after the last item of a page that allows it.
    if (Draft::PageAllowsNone(page) && cellNone) {
        const Rect r = ItemRect(items, sizes);
        g.DrawImage(chosen < 0 && cellHighlight ? cellHighlight : cellNone, r.x, r.y);
    }

    // Colour swatches of the chosen page (the swatch image coloured with the palette, as DrawColorSwatches does).
    if (draft.PageAllowsColors(page)) {
        for (int c = 0; c < kPartColorCount; c++) {
            const Rect r = ColorRect(c, sizes);
            DrawImageColorized(&g, swatch, r.x, r.y, c);
        }
    }

    // Preview: the avatar from the draft, drawn at the preview position (layers from the layout).
    Image* clothes = LoadPng(dir + "/clothes1.png");
    Image* hair = LoadPng(dir + "/hair1.png");
    Image* hairMask = LoadPng(dir + "/hair1_mask.png");
    const int px = 560, py = 150;
    DrawPart(&g, clothes, nullptr, GetPartLayout(ZOMBATAR_PAGE_CLOTHES, 0), px, py, 0, false);
    DrawPart(&g, hair, hairMask, GetPartLayout(ZOMBATAR_PAGE_HAIR, 0), px, py, draft.Color(page), true);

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
    std::printf("screen %dx%d\n", canvas.GetWidth(), canvas.GetHeight());
    return 0;
}
