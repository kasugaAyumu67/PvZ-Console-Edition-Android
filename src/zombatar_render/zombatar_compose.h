// Draws one Zombatar part and composes an avatar, with the framework's Graphics. The rules are the ones of
// ZombatarWidget::DrawPartImage and ZombatarWidget::DrawImageColorized (PvZ-Portable, LGPL-3.0-or-later, see
// NOTICE.md): the colour goes on the part's mask only, and the offsets come from the layout.
#pragma once

#include "Zombatar.h"

#include "graphics/Graphics.h"
#include "graphics/Image.h"

namespace zombatar {

// Same rule as ZombatarWidget::DrawImageColorized.
void DrawImageColorized(Sexy::Graphics* g, Sexy::Image* img, int x, int y, int colorIndex);

// Same rule as ZombatarWidget::DrawPartImage, for the pages that have a colour (the mask is optional).
// `colored` is false for parts that are drawn as they are (for example clothes).
void DrawPart(Sexy::Graphics* g, Sexy::Image* part, Sexy::Image* mask, const ZombatarPartLayout* layout,
              int x, int y, int colorIndex, bool colored);

}  // namespace zombatar
