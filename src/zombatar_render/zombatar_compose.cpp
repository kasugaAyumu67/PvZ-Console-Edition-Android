#include "zombatar_compose.h"

namespace zombatar {

void DrawImageColorized(zraster::Canvas& c, const zraster::Image* img, int x, int y, int colorIndex)
{
    if (!img) return;
    c.BlitTinted(*img, x, y, ZombatarGetColor(colorIndex));
}

void DrawPart(zraster::Canvas& c, const zraster::Image* part, const zraster::Image* mask, const ZombatarPartLayout* layout,
              int x, int y, int colorIndex, bool colored)
{
    if (!part) return;
    const int px = x + (layout ? layout->mOffsetX : 0);
    const int py = y + (layout ? layout->mOffsetY : 0);
    if (!colored) {
        c.Blit(*part, px, py);
        return;
    }
    if (mask) {
        DrawImageColorized(c, mask, px + (layout ? layout->mColorOffsetX : 0),
                           py + (layout ? layout->mColorOffsetY : 0), colorIndex);
        c.Blit(*part, px, py);
    } else {
        DrawImageColorized(c, part, px, py, colorIndex);
    }
}

}  // namespace zombatar
