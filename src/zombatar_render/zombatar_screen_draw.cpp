#include "zombatar_screen_draw.h"

#include "zombatar_compose.h"

#include <algorithm>

namespace zombatar {
namespace {

const char* const kTabFiles[NUM_ZOMBATAR_PAGES] = {"tab_skin.png", "tab_hair.png", "tab_fhair.png", "tab_tidbits.png",
                                                   "tab_eyewear.png", "tab_clothes.png", "tab_accessory.png",
                                                   "tab_hats.png", "tab_backdrops.png"};

bool Load(const std::filesystem::path& p, zraster::Image& img) { return img.Load(p); }

}  // namespace

bool LoadScreenAssets(const std::filesystem::path& dir, ScreenAssets& a)
{
    bool ok = Load(dir / "bg.jpg", a.bg) && Load(dir / "widget_bg.png", a.widgetBg) && Load(dir / "inner_bg.png", a.innerBg) &&
              Load(dir / "cell_bg.png", a.cellBg) && Load(dir / "colorpicker.png", a.swatch) &&
              Load(dir / "clothes1.png", a.clothes1) && Load(dir / "hair1.png", a.hair1) &&
              Load(dir / "hair1_mask.png", a.hair1Mask);
    Load(dir / "cell_highlight.png", a.cellHighlight);
    Load(dir / "cell_none.png", a.cellNone);
    Load(dir / "finished.png", a.finished);
    Load(dir / "view.png", a.view);
    Load(dir / "back.png", a.back);
    for (int p = 0; p < NUM_ZOMBATAR_PAGES; p++) {
        a.hasTabs[p] = Load(dir / kTabFiles[p], a.tabs[p]);
    }
    for (int i = 0; i < 16; i++) {
        Load(dir / ("hair" + std::to_string(i + 1) + ".png"), a.hair[i]);
    }
    return ok;
}

ScreenSizes SizesFrom(const ScreenAssets& a)
{
    ScreenSizes s;
    if (a.cellBg.width > 0) { s.cellW = a.cellBg.width; s.cellH = a.cellBg.height; }
    if (a.swatch.width > 0) { s.swatchW = a.swatch.width; s.swatchH = a.swatch.height; }
    if (a.hasTabs[0]) { s.tabW = a.tabs[0].width; s.tabH = a.tabs[0].height; }
    return s;
}

void DrawScreen(zraster::Canvas& c, const ScreenController& controller, const ScreenAssets& a)
{
    const ScreenState& st = controller.State();
    const Draft& d = controller.CurrentDraft();
    const ScreenSizes sizes = SizesFrom(a);

    c.Blit(a.bg, 0, 0);
    c.Blit(a.widgetBg, 25, 25);   // ZOMBATAR_PANEL_X/Y
    c.Blit(a.innerBg, 152, 125);  // ZOMBATAR_INNER_X/Y

    for (int p = 0; p < NUM_ZOMBATAR_PAGES; p++) {
        if (!a.hasTabs[p]) continue;
        const Rect r = PageTabRect(p, sizes);
        c.BlitScaled(a.tabs[p], zraster::Rect{r.x, r.y, r.w, r.h});
    }

    // The grid of the current sub-page. Only the hair page has thumbnails in this build.
    const int total = kItemsPerPage[st.page];
    const int onPage = std::clamp(total - st.subPage * 17, 0, 17);
    const int chosen = d.Part(st.page);
    for (int i = 0; i < onPage; i++) {
        const Rect r = ItemRect(i, sizes);
        const int real = RealPartIndex(st.subPage, i);
        const bool isChosen = real == chosen;
        c.Blit(isChosen && a.cellHighlight.width ? a.cellHighlight : a.cellBg, r.x, r.y);
        if (st.page == ZOMBATAR_PAGE_HAIR && real < 16 && a.hair[real].width > 0) {
            const zraster::Image& t = a.hair[real];
            const double k = std::min(double(r.w - 12) / t.width, double(r.h - 12) / t.height);
            const int tw = int(t.width * k), th = int(t.height * k);
            c.BlitTinted(t, r.x + (r.w - tw) / 2, r.y + (r.h - th) / 2, ZombatarGetColor(d.Color(st.page)));
        }
    }
    if (st.pageAllowsNone && a.cellNone.width > 0) {
        const Rect r = ItemRect(onPage, sizes);
        c.Blit(chosen < 0 && a.cellHighlight.width ? a.cellHighlight : a.cellNone, r.x, r.y);
    }

    if (st.pageAllowsColors) {
        const int count = st.page == ZOMBATAR_PAGE_SKIN ? kSkinColorCount : kPartColorCount;
        for (int k = 0; k < count; k++) {
            const Rect r = ColorRect(k, sizes);
            c.BlitTinted(a.swatch, r.x, r.y, ZombatarGetColor(k));
        }
    }

    // Preview: the fixed clothes and hair of this build (the other parts need their images extracted).
    DrawPart(c, &a.clothes1, nullptr, GetPartLayout(ZOMBATAR_PAGE_CLOTHES, 0), 560, 150, 0, false);
    DrawPart(c, &a.hair1, &a.hair1Mask, GetPartLayout(ZOMBATAR_PAGE_HAIR, 0), 560, 150, d.Color(ZOMBATAR_PAGE_HAIR), true);

    // Buttons at the widget's positions: VIEW (65,472), FINISHED (445,472), BACK (278,528).
    if (a.view.width) c.Blit(a.view, 65, 472);
    if (a.finished.width) c.Blit(a.finished, 445, 472);
    if (a.back.width) c.Blit(a.back, 278, 528);
}

}  // namespace zombatar
