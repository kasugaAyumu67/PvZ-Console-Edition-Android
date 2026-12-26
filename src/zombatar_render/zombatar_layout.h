// Geometry of the Zombatar creation screen and the mapping from a touch to an action. The positions and sizes are the
// ones of ZombatarWidget (PvZ-Portable, LGPL-3.0-or-later, see NOTICE.md); the cell and swatch sizes come from the
// images in the pak, so they are parameters here (the widget falls back to 67 and 21/20 when they are not loaded).
#pragma once

#include "zombatar_draft.h"

namespace zombatar {

struct Rect {
    int x = 0, y = 0, w = 0, h = 0;
    bool Contains(int px, int py) const { return px >= x && px < x + w && py >= y && py < y + h; }
};

struct ScreenSizes {
    int cellW = 67, cellH = 67;        // IMAGE_ZOMBATAR_ACCESSORY_BG
    int swatchW = 21, swatchH = 20;    // IMAGE_ZOMBATAR_COLORPICKER
    int tabW = 104, tabH = 39;         // a category image (GetCategoryRect)
    int pageBtnW = 33, pageBtnH = 38;  // next/previous page buttons
};

enum class ActionKind { None, Page, Part, ClearPart, Color, NextSubPage, PrevSubPage };

struct Action {
    ActionKind kind = ActionKind::None;
    int value = 0;  // page for Page, real part index for Part, colour index for Color
};

// What the screen shows at this moment: the page, the sub-page of the grid and the colours allowed.
struct ScreenState {
    ZombatarPage page = ZOMBATAR_PAGE_SKIN;
    int subPage = 0;
    bool pageAllowsNone = false;
    bool pageAllowsColors = false;
    int colorCount = 0;
    int maxSubPages = 1;
};

Rect ItemRect(int gridIndex, const ScreenSizes& s);       // cell of the grid, 0..16 on a sub-page
Rect ItemHitRect(int gridIndex, const ScreenSizes& s);    // the cell inset by 9 px
Rect ColorRect(int colorIndex, const ScreenSizes& s);     // colour swatch
Rect PageTabRect(int page, const ScreenSizes& s);         // tab at the left of the screen
Rect NextPageRect(const ScreenSizes& s);
Rect PrevPageRect(const ScreenSizes& s);

// The action for a touch at (x, y). Tabs first, then the page buttons, the grid (and the "none" cell), then colours.
Action HitTest(int x, int y, const ScreenState& state, const ScreenSizes& sizes);

// Alignment flags of a grid icon (ZOMBATAR_ALIGN_* of the widget) and the alignment of each part (ZombatarGridAlign).
inline constexpr int ALIGN_TOP = 0x02;
inline constexpr int ALIGN_BOTTOM = 0x04;
inline constexpr int ALIGN_LEFT = 0x08;
inline constexpr int ALIGN_RIGHT = 0x10;
inline constexpr int CELL_INSET = 9;  // ZOMBATAR_CELL_INSET
int GridAlign(ZombatarPage page, int partIndex);

// The rectangle an icon of size (w, h) takes inside a cell: scaled down to fit the inset cell, then aligned (FitIconRect).
Rect FitIconRect(int w, int h, const Rect& cell, int align);

// The real part index for a grid cell, skipping one index after 16 (as HandleGridClick does).
int RealPartIndex(int subPage, int gridIndex);

}  // namespace zombatar
