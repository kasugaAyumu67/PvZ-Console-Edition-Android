#include "zombatar_screen_draw.h"

#include "zombatar_compose.h"

#include <algorithm>
#include <vector>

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
    // The blank head is drawn behind a cell only on the skin page; the parts' grids show the part alone.
    if (page == ZOMBATAR_PAGE_SKIN && a.zombieBlankSkin.width) {
        zraster::Color skin = ZombatarGetColor(skinColor);
        skin.a = dim ? 128 : 255;
        c.BlitScaledTinted(a.zombieBlankSkin, headR, skin);
    }
    if (page == ZOMBATAR_PAGE_SKIN && a.zombieBlank.width) c.BlitScaledTinted(a.zombieBlank, headR, dimTint);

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
    const char* const bgFiles[5] = {"backdrop0.png", "backdrop1.png", "backdrop2.png", "backdrop3.png", "backdrop4.png"};
    for (int i = 0; i < 5; i++) Load(dir / "backgrounds" / bgFiles[i], a.backdrops[i]);
    Load(dir / "colors_bg.png", a.colorsBg);
    if (Load(dir / "frame.png", a.frame)) {
        // Drop the logo above the frame (the first 78 rows), so the rim starts at the top of the plate.
        const size_t cut = static_cast<size_t>(78) * a.frame.width;
        a.frame.pixels.erase(a.frame.pixels.begin(), a.frame.pixels.begin() + cut);
        a.frame.height -= 78;
    }
    Load(dir / "colorpicker_none.png", a.colorpickerNone);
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

void DrawAvatar(zraster::Canvas& c, int x, int y, const Draft& d, const ScreenAssets& a)
{
    const int bgIndex = std::clamp(d.Part(ZOMBATAR_PAGE_BACKDROPS), 0, 4);
    const zraster::Image& bg = a.backdrops[bgIndex];
    if (bg.width) {
        if (PartColorMode(ZOMBATAR_PAGE_BACKDROPS, d.Part(ZOMBATAR_PAGE_BACKDROPS)) == ZOMBATAR_COLOR_MODE_2)
            DrawImageColorized(c, &bg, x, y, d.Color(ZOMBATAR_PAGE_BACKDROPS));
        else
            c.Blit(bg, x, y);
    }

    // The blank head sits at the bottom-right of the blank backdrop, as in the widget.
    int blankX = x, blankY = y;
    const zraster::Image& blankBg = a.backdrops[4];
    if (blankBg.width && a.zombieBlank.width) {
        blankX = x + (blankBg.width - a.zombieBlank.width);
        blankY = y + (blankBg.height - a.zombieBlank.height);
    }
    DrawImageColorized(c, &a.zombieBlankSkin, blankX, blankY, d.Color(ZOMBATAR_PAGE_SKIN));
    if (a.zombieBlank.width) c.Blit(a.zombieBlank, blankX, blankY);

    struct Piece { ZombatarPage page; int index; int color; int order; };
    std::vector<Piece> pieces;
    for (int p = ZOMBATAR_PAGE_HAIR; p < ZOMBATAR_PAGE_BACKDROPS; p++) {
        const auto page = static_cast<ZombatarPage>(p);
        const int index = d.Part(page);
        if (index < 0 || index >= 40) continue;
        const ZombatarPartLayout* layout = GetPartLayout(page, index);
        pieces.push_back(Piece{page, index, d.Color(page), layout ? layout->mDrawOrder : 0});
    }
    std::stable_sort(pieces.begin(), pieces.end(), [](const Piece& l, const Piece& r) { return l.order < r.order; });
    for (const Piece& pc : pieces) {
        const zraster::Image* part = a.part[pc.page][pc.index].width ? &a.part[pc.page][pc.index] : nullptr;
        const zraster::Image* mask = a.mask[pc.page][pc.index].width ? &a.mask[pc.page][pc.index] : nullptr;
        const bool colored = PartColorMode(pc.page, pc.index) != ZOMBATAR_COLOR_MODE_NONE;
        DrawPart(c, part, mask, GetPartLayout(pc.page, pc.index), x, y, pc.color, colored);
    }
}

// A stone plate for a panel: the plate is scaled to the panel rectangle. `portrait` only names the panel in the code.
void DrawPanel(zraster::Canvas& c, const ScreenAssets& a, const zraster::Rect& r, bool portrait)
{
    (void)portrait;
    if (!a.frame.width) return;
    // The rim of the main frame at half size: 30 px sides, 25 px top (below the logo), 61 px bottom.
    c.BlitNineSlice(a.frame, r, 30, 30, 25, 61, 15, 15, 12, 30, false);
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
        // Frame of the colours, then the swatches. On the parts, the last slot is the "none" X (as in the reference).
        if (a.colorsBg.width) c.Blit(a.colorsBg, 210, 335);
        const bool partPage = st.page != ZOMBATAR_PAGE_SKIN;
        const int count = st.page == ZOMBATAR_PAGE_SKIN ? kSkinColorCount : kPartColorCount;
        for (int k = 0; k < count; k++) {
            const Rect r = ColorRect(k, sizes);
            if (partPage && k == count - 1 && a.colorpickerNone.width) {
                c.Blit(a.colorpickerNone, r.x, r.y);
            } else {
                c.BlitTinted(a.swatch, r.x, r.y, ZombatarGetColor(k));
            }
        }
    }

    // The two panels on the right (PORTRAIT and AVATAR): the stone plates, and the zombie clipped to each one.
    DrawPanel(c, a, zraster::Rect{618, 117, 148, 211}, true);
    DrawPanel(c, a, zraster::Rect{618, 355, 148, 193}, false);
    if (a.backdrops[4].width && a.zombieBlank.width) {
        // The zombie is centred on its backdrop: the portrait shows the upper part, the avatar the whole zombie.
        const int bw = a.backdrops[4].width, bh = a.backdrops[4].height;
        c.SetClip(zraster::Rect{633, 129, 118, 185});
        DrawAvatar(c, 618 + 74 - bw / 2, 117 + 106 - bh / 2 - 30, d, a);
        c.ClearClip();
        c.SetClip(zraster::Rect{633, 367, 118, 167});
        DrawAvatar(c, 618 + 74 - bw / 2, 355 + 96 - bh / 2, d, a);
        c.ClearClip();
    }

    // Buttons at the widget's positions: VIEW (65,472), FINISHED (445,472), BACK (278,528).
    if (a.view.width) c.Blit(a.view, 65, 472);
    if (a.finished.width) c.Blit(a.finished, 445, 472);
    if (a.back.width) c.Blit(a.back, 278, 528);
}

}  // namespace zombatar
