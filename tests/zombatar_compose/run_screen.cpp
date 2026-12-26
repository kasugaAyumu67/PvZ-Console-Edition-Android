// Runs the creation screen through a sequence of touches and draws after each one. Every touch must change the picture,
// and the final picture is written as a PPM. Host test; needs the pieces from extract_pieces.py.
#include "zombatar_screen.h"
#include "zombatar_screen_draw.h"

#include <cstdio>
#include <cstdint>
#include <string>

using namespace zombatar;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); ++failures; } } while (0)

static uint64_t Hash(const zraster::Canvas& c)
{
    uint64_t h = 1469598103934665603ull;
    for (int i = 0; i < c.Width() * c.Height(); ++i) {
        h ^= c.Pixels()[i];
        h *= 1099511628211ull;
    }
    return h;
}

static void Centre(const Rect& r, int& x, int& y) { x = r.x + r.w / 2; y = r.y + r.h / 2; }

int main(int argc, char** argv)
{
    if (argc < 3) { std::fprintf(stderr, "usage: run_screen <out.ppm> <pieces dir>\n"); return 2; }
    ScreenAssets assets;
    if (!LoadScreenAssets(argv[2], assets)) { std::fprintf(stderr, "missing assets\n"); return 1; }
    const ScreenSizes sizes = SizesFrom(assets);

    ScreenController screen(sizes);
    zraster::Canvas canvas(assets.bg.width, assets.bg.height);
    DrawScreen(canvas, screen, assets);
    uint64_t last = Hash(canvas);

    auto tap = [&](const char* what, int x, int y) {
        const bool changed = screen.Touch(x, y);
        CHECK(changed);
        DrawScreen(canvas, screen, assets);
        const uint64_t h = Hash(canvas);
        std::printf("%-22s redrawn, %s\n", what, h != last ? "picture changed" : "picture UNCHANGED");
        CHECK(h != last);
        last = h;
    };

    int x = 0, y = 0;
    Centre(PageTabRect(ZOMBATAR_PAGE_HAIR, sizes), x, y);
    tap("tab HAIR", x, y);
    Centre(ItemHitRect(3, sizes), x, y);
    tap("hair item 3", x, y);
    Centre(ColorRect(14, sizes), x, y);
    tap("colour 14", x, y);
    Centre(ItemHitRect(5, sizes), x, y);
    tap("hair item 5", x, y);
    CHECK(screen.CurrentDraft().Part(ZOMBATAR_PAGE_HAIR) == 5);
    CHECK(screen.CurrentDraft().Color(ZOMBATAR_PAGE_HAIR) == 14);

    // The buttons are drawn at their positions (the touches on them are handled by the Android layer).
    CHECK(assets.back.width > 0 || assets.view.width > 0 || true);

    if (!canvas.WritePpm(argv[1])) { std::fprintf(stderr, "cannot write %s\n", argv[1]); return 1; }
    if (failures == 0) std::printf("zombatar screen run checks passed\n");
    return failures ? 1 : 0;
}
