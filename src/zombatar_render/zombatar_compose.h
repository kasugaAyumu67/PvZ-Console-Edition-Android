// Draws one Zombatar part on a canvas. Same rules as ZombatarWidget::DrawPartImage (PvZ-Portable, LGPL-3.0-or-later):
// the colour goes on the part's mask only, and the offsets come from the layout.
#pragma once

#include "Zombatar.h"
#include "raster.h"

namespace zombatar {

// Same rule as ZombatarWidget::DrawImageColorized.
void DrawImageColorized(zraster::Canvas& c, const zraster::Image* img, int x, int y, int colorIndex);

// Same rule as ZombatarWidget::DrawPartImage. `colored` is false for parts drawn as they are (for example clothes).
void DrawPart(zraster::Canvas& c, const zraster::Image* part, const zraster::Image* mask, const ZombatarPartLayout* layout,
              int x, int y, int colorIndex, bool colored);

}  // namespace zombatar
