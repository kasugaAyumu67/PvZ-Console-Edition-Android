#include "zombatar_screen_draw.h"

#include "zombatar_compose.h"

#include <algorithm>

namespace zombatar {
namespace {

const char* const kTabFiles[NUM_ZOMBATAR_PAGES] = {"tab_skin.png", "tab_hair.png", "tab_fhair.png", "tab_tidbits.png",
                                                   "tab_eyewear.png", "tab_clothes.png", "tab_accessory.png",
                                                   "tab_hats.png", "tab_backdrops.png"};

bool Load(const std::filesystem::path& p, zraster::Image& img) { return img.Load(p); }

// One grid cell with its part (ZombatarWidget::DrawGridItem): the zombie head in the skin colour, then the part fitted to
// the cell with its alignment, its mask in the part colour, and the part on top. The cell is clipped to its inset, and
// the cells that are not chosen are dimmed.
void DrawCell(zraster::Canvas& c, const ScreenAssets& a, ZombatarPage page, int partIndex, const Rect& cell,
              bool chosen, int partColor, int skinColor, bool dim)
{
    const zraster::Rect cellR{cell.x, cell.y, cell.w, cell.h};
    const zraster::Color dimTint = dim ? zraster::Color(128, 128, 128, 128) : zraster::Color(255, 255, 255, 255);
    c.SetClip(zraster::Rect{cell.x + CELL_INSET, cell.y + CELL_INSET, cell.w - CELL_INSET, cell.h - CELL_INSET});
    const int margin = 10;  // ZOMBATAR_CELL_ZOMBIE_MARGIN
    const zraster::Rect headR{cell.x - margin, cell.y - margin, cell.w, cell.h};
    if (a.zombieBlankSkin.width) {
        zraster::Color skin = ZombatarGetColor(skinColor);
        skin.a = dim ? 128 : 255;
        c.BlitScaledTinted(a.zombieBlankSkin, headR, skin);
    }
    if (a.zombieBlank.width) c.BlitScaledTinted(a.zombieBlank, headR, dimTint);

    if (page != ZOMBATAR_PAGE_BACKDROPS && partIndex >= 0 && partIndex < 40 && a.part[page][partIndex].width > 0) {
        const zraster::Image& img = a.part[page][partIndex];
        const Rect icon = FitIconRect(img.width, img.height, cell, GridAlign(page, partIndex));
        const zraster::Rect iconR{icon.x, icon.y, icon.w, icon.h};
        const zraster::Image* mask = a.mask[page][partIndex].width ? &a.mask[page][partIndex] : nullptr;
        if (mask) {
            const float sx = float(icon.w) / img.width, sy = float(icon.h) / img.height;
            const ZombatarPartLayout* layout = GetPartLayout(page, partIndex);
            const zraster::Color partC = ZombatarGetColor(chosen ? partColor : 0);
            const zraster::Image coloured = zraster::ColorizeMask(*mask, partC);
            const zraster::Rect maskR{
                icon.x + int((layout ? layout->mColorOffsetX : 0) * sx), icon.y + int((layout ? layout->mColorOffsetY : 0) * sy),
                int(mask->width * sx), int(mask->height * sy)};
            c.BlitScaledTinted(coloured, maskR, dimTint);
        }
        c.BlitScaledTinted(img, iconR, dimTint);
    }
    c.ClearClip();
    (void)cellR;
}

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
    Load(dir / "zombie_blank.png", a.zombieBlank);
    Load(dir / "zombie_blank_skin.png", a.zombieBlankSkin);
    const char* const pageNames[NUM_ZOMBATAR_PAGES] = {"", "hair", "facialhair", "tidbits", "eyewear", "clothes", "accessory", "hats", ""};
    for (int p = 0; p < NUM_ZOMBATAR_PAGES; p++) {
        if (!pageNames[p][0]) continue;
        for (int i = 0; i < 40; i++) {
            const std::string base = std::string(pageNames[p]) + "_" + std::to_string(i + 1);
            Load(dir / "parts" / (base + ".png"), a.part[p][i]);
            Load(dir / "parts" / (base + "_mask.png"), a.mask[p][i]);
        }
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

    // The grid of the current sub-page, drawn cell by cell as ZombatarWidget does it.
    const int total = kItemsPerPage[st.page];
    const int onPage = std::clamp(total - st.subPage * 17, 0, 17);
    const int chosen = d.Part(st.page);
    for (int i = 0; i < onPage; i++) {
        const Rect r = ItemRect(i, sizes);
        const int real = RealPartIndex(st.subPage, i);
        const bool isChosen = real == chosen;
        c.Blit(isChosen && a.cellHighlight.width ? a.cellHighlight : a.cellBg, r.x, r.y);
        DrawCell(c, a, st.page, real, r, isChosen, d.Color(st.page), d.Color(ZOMBATAR_PAGE_SKIN), !isChosen);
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
