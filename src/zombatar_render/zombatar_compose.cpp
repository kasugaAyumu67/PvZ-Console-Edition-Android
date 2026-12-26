#include "zombatar_compose.h"

namespace zombatar {

void DrawImageColorized(Sexy::Graphics* g, Sexy::Image* img, int x, int y, int colorIndex)
{
    if (!img) return;
    g->SetColorizeImages(true);
    g->SetColor(ZombatarGetColor(colorIndex));
    g->DrawImage(img, x, y);
    g->SetColorizeImages(false);
    g->SetColor(Sexy::Color::White);
}

void DrawPart(Sexy::Graphics* g, Sexy::Image* part, Sexy::Image* mask, const ZombatarPartLayout* layout,
              int x, int y, int colorIndex, bool colored)
{
    if (!part) return;
    const int px = x + (layout ? layout->mOffsetX : 0);
    const int py = y + (layout ? layout->mOffsetY : 0);
    if (!colored) {
        g->DrawImage(part, px, py);
        return;
    }
    if (mask) {
        DrawImageColorized(g, mask, px + (layout ? layout->mColorOffsetX : 0),
                           py + (layout ? layout->mColorOffsetY : 0), colorIndex);
        g->DrawImage(part, px, py);
    } else {
        DrawImageColorized(g, part, px, py, colorIndex);
    }
}

}  // namespace zombatar
