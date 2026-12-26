// Draws the creation screen from a ScreenController: background, tabs, the grid of the current page, the colour swatches,
// the preview and the buttons. The art is the Zombatar art of the player's pak (see tests/zombatar_compose for how the
// pieces are extracted). Uses only zraster, so no PopCap-licensed code is involved.
#pragma once

#include <filesystem>
#include <string>

#include "raster.h"
#include "zombatar_layout.h"
#include "zombatar_screen.h"

namespace zombatar {

struct ScreenAssets {
    zraster::Image bg, widgetBg, innerBg, cellBg, cellHighlight, cellNone, swatch;
    zraster::Image tabs[NUM_ZOMBATAR_PAGES];
    // Grid art: [page][part index] with the index from 0 (the file of index i is i + 1). Masks are optional.
    zraster::Image part[NUM_ZOMBATAR_PAGES][40];
    zraster::Image mask[NUM_ZOMBATAR_PAGES][40];
    zraster::Image zombieBlank, zombieBlankSkin;
    zraster::Image backdrops[5];  // index 0..4 as the backdrop page
    zraster::Image colorsBg, colorpickerNone;
    zraster::Image frame;         // the stone frame of the main panel: its rim is the base of the two panels
    zraster::Image clothes1, hair1, hair1Mask;  // preview pieces
    zraster::Image finished, view, back;
    bool hasTabs[NUM_ZOMBATAR_PAGES] = {};
};

// Loads every image from a directory with the names used by tests/zombatar_compose/extract_pieces.py. False when a
// required image is missing.
bool LoadScreenAssets(const std::filesystem::path& dir, ScreenAssets& out);

// Sizes of the screen's controls from the loaded images (the widget's fallbacks when an image is missing).
ScreenSizes SizesFrom(const ScreenAssets& a);

void DrawScreen(zraster::Canvas& c, const ScreenController& controller, const ScreenAssets& a);

// The whole Zombatar at (x, y), as ZombatarWidget::DrawAvatar: backdrop, the blank head in the skin colour, then the
// parts from hair to hats in draw order (the layout's mDrawOrder).
void DrawAvatar(zraster::Canvas& c, int x, int y, const Draft& d, const ScreenAssets& a);

}  // namespace zombatar
