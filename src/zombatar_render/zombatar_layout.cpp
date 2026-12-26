#include "zombatar_layout.h"

#include <algorithm>

namespace zombatar {
namespace {

constexpr int PANEL_X = 25, PANEL_Y = 25, PANEL_WIDTH = 560;
constexpr int GRID_COLS = 6, GRID_PAGE = 17, GRID_GAP = -4, GRID_BIAS_X = 50;
constexpr int COLOR_X = 224, COLOR_Y = 360, COLOR_COLS = 9, COLOR_GAP = 4;
constexpr int TABS_X = 58, TABS_Y0 = 128;
constexpr int PREV_PAGE_X = 175, NEXT_PAGE_X = 497, PAGE_BTN_Y = 372;

}  // namespace

Rect ItemRect(int gridIndex, const ScreenSizes& s)
{
    const int stepX = s.cellW + GRID_GAP;
    const int stepY = s.cellH + 3 + GRID_GAP;
    const int originX = PANEL_X + (PANEL_WIDTH - GRID_COLS * stepX) / 2 + GRID_BIAS_X;
    const int originY = PANEL_Y + 2 * GRID_GAP + 120;
    const int col = gridIndex % GRID_COLS;
    const int row = gridIndex / GRID_COLS;
    return Rect{originX + col * stepX, originY + row * stepY, s.cellW, s.cellH};
}

Rect ItemHitRect(int gridIndex, const ScreenSizes& s)
{
    const Rect r = ItemRect(gridIndex, s);
    return Rect{r.x + CELL_INSET, r.y + CELL_INSET, r.w - 2 * CELL_INSET, r.h - 2 * CELL_INSET};
}

Rect ColorRect(int colorIndex, const ScreenSizes& s)
{
    const int stepX = s.swatchW + COLOR_GAP;
    const int stepY = s.swatchH + COLOR_GAP;
    const int col = colorIndex % COLOR_COLS;
    const int row = colorIndex / COLOR_COLS;
    return Rect{COLOR_X + col * stepX, COLOR_Y + row * stepY, s.swatchW, s.swatchH};
}

// The tabs overlap by 3 px (height 39, step 36); HitTest takes the first tab that contains the point, as the widget does.
Rect PageTabRect(int page, const ScreenSizes& s)
{
    const int step = std::max(8, s.tabH - 3);
    return Rect{TABS_X, TABS_Y0 + page * step, s.tabW, s.tabH};
}

Rect NextPageRect(const ScreenSizes& s) { return Rect{NEXT_PAGE_X, PAGE_BTN_Y, s.pageBtnW, s.pageBtnH}; }
Rect PrevPageRect(const ScreenSizes& s) { return Rect{PREV_PAGE_X, PAGE_BTN_Y, s.pageBtnW, s.pageBtnH}; }

int GridAlign(ZombatarPage page, int partIndex)
{
    switch (page) {
    case ZOMBATAR_PAGE_CLOTHES: return partIndex == 5 ? 0 : ALIGN_RIGHT | ALIGN_BOTTOM;
    case ZOMBATAR_PAGE_FACIAL_HAIR: return (partIndex == 14 || partIndex == 21 || partIndex == 23) ? ALIGN_BOTTOM : 0;
    case ZOMBATAR_PAGE_HAIR: return (partIndex == 11 || partIndex == 15) ? ALIGN_TOP : 0;
    case ZOMBATAR_PAGE_HATS: return (partIndex >= 6 && partIndex <= 8) ? ALIGN_TOP : 0;
    default: return 0;
    }
}

Rect FitIconRect(int w, int h, const Rect& cell, int align)
{
    const int availW = cell.w - 2 * CELL_INSET;
    const int availH = cell.h - 2 * CELL_INSET;
    const bool ovflW = w > availW;
    const bool ovflH = h > availH;
    if (ovflW && (!ovflH || w >= h)) {
        h = static_cast<int>(h * (static_cast<float>(availW) / static_cast<float>(w)));
        w = availW;
    } else if (ovflH) {
        w = static_cast<int>(w * (static_cast<float>(availH) / static_cast<float>(h)));
        h = availH;
    }
    int x = cell.x + (cell.w - w) / 2;
    int y = cell.y + (cell.h - h) / 2;
    if (align & ALIGN_TOP) y = cell.y + CELL_INSET;
    if (align & ALIGN_BOTTOM) y = cell.y + cell.h - CELL_INSET - h;
    if (align & ALIGN_LEFT) x = cell.x + CELL_INSET;
    if (align & ALIGN_RIGHT) x = cell.x + cell.w - CELL_INSET - w;
    return Rect{x, y, w, h};
}

int RealPartIndex(int subPage, int gridIndex)
{
    int part = subPage * GRID_PAGE + gridIndex;
    if (part > 16) part += part / 17;
    return part;
}

Action HitTest(int x, int y, const ScreenState& st, const ScreenSizes& sizes)
{
    for (int p = 0; p < NUM_ZOMBATAR_PAGES; p++) {
        if (PageTabRect(p, sizes).Contains(x, y)) return Action{ActionKind::Page, p};
    }
    if (st.subPage + 1 < st.maxSubPages && NextPageRect(sizes).Contains(x, y)) return Action{ActionKind::NextSubPage, 0};
    if (st.subPage > 0 && PrevPageRect(sizes).Contains(x, y)) return Action{ActionKind::PrevSubPage, 0};

    const int total = kItemsPerPage[st.page];
    const int onThisPage = std::clamp(total - st.subPage * GRID_PAGE, 0, GRID_PAGE);
    for (int i = 0; i < onThisPage; i++) {
        if (ItemHitRect(i, sizes).Contains(x, y)) return Action{ActionKind::Part, RealPartIndex(st.subPage, i)};
    }
    if (st.pageAllowsNone && ItemHitRect(onThisPage, sizes).Contains(x, y)) return Action{ActionKind::ClearPart, 0};

    if (st.pageAllowsColors) {
        for (int c = 0; c < st.colorCount; c++) {
            if (ColorRect(c, sizes).Contains(x, y)) return Action{ActionKind::Color, c};
        }
    }
    return Action{};
}

}  // namespace zombatar
