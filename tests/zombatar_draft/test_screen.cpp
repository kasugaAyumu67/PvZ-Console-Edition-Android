// Host test of the creation screen flow: touches change the draft, the draft is saved to a store file and read back.
#include "zombatar_screen.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>

using namespace zombatar;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); ++failures; } } while (0)

// The centre of a rectangle, the point a finger would hit.
static void Centre(const Rect& r, int& x, int& y) { x = r.x + r.w / 2; y = r.y + r.h / 2; }

int main()
{
    ScreenSizes sizes;
    ScreenController c(sizes);
    int x = 0, y = 0;

    // Tap the HAIR tab: the page changes and the grid is set for hair.
    Centre(PageTabRect(ZOMBATAR_PAGE_HAIR, sizes), x, y);
    CHECK(c.Touch(x, y));
    CHECK(c.State().page == ZOMBATAR_PAGE_HAIR);
    CHECK(c.State().pageAllowsNone && c.State().pageAllowsColors == false);

    // Tap grid cell 3: part 3 is chosen, the page now allows colours.
    Centre(ItemHitRect(3, sizes), x, y);
    CHECK(c.Touch(x, y));
    CHECK(c.CurrentDraft().Part(ZOMBATAR_PAGE_HAIR) == 3);
    CHECK(c.State().pageAllowsColors);

    // Tap colour 14 in the swatches.
    Centre(ColorRect(14, sizes), x, y);
    CHECK(c.Touch(x, y));
    CHECK(c.CurrentDraft().Color(ZOMBATAR_PAGE_HAIR) == 14);

    // Tap the "none" cell after the last hair item: the part and its colour are cleared.
    Centre(ItemHitRect(16, sizes), x, y);
    CHECK(c.Touch(x, y));
    CHECK(c.CurrentDraft().Part(ZOMBATAR_PAGE_HAIR) == -1);
    CHECK(c.CurrentDraft().Color(ZOMBATAR_PAGE_HAIR) == kColorNone);

    // Choose again, then save: the record goes to a store file and comes back the same.
    Centre(ItemHitRect(5, sizes), x, y);
    c.Touch(x, y);
    Centre(ColorRect(9, sizes), x, y);
    c.Touch(x, y);

    const std::filesystem::path file = std::filesystem::temp_directory_path() / "zombatar_screen_test.bin";
    std::filesystem::remove(file);
    {
        Store store(file);
        CHECK(store.Load());
        CHECK(c.SaveTo(store));
    }
    Store reread(file);
    CHECK(reread.Load());
    CHECK(reread.Count() == 1);

    ScreenController d(sizes);
    d.LoadRecord(reread.Get(0));
    CHECK(d.CurrentDraft().Part(ZOMBATAR_PAGE_HAIR) == 5);
    CHECK(d.CurrentDraft().Color(ZOMBATAR_PAGE_HAIR) == 9);
    CHECK(d.CurrentDraft().Part(ZOMBATAR_PAGE_SKIN) == 0);
    std::filesystem::remove(file);

    // Facial hair has two sub-pages: next moves to the second, previous goes back, and the first has no previous.
    ScreenController f(sizes);
    Centre(PageTabRect(ZOMBATAR_PAGE_FACIAL_HAIR, sizes), x, y);
    f.Touch(x, y);
    CHECK(f.State().maxSubPages == 2);
    CHECK(!f.Touch(PrevPageRect(sizes).x + 1, PrevPageRect(sizes).y + 1));
    Centre(NextPageRect(sizes), x, y);
    CHECK(f.Touch(x, y) && f.State().subPage == 1);
    // On the second sub-page, grid cell 0 is part 17 + 1 = 18 (the index skips 17 after 16).
    Centre(ItemHitRect(0, sizes), x, y);
    f.Touch(x, y);
    CHECK(f.CurrentDraft().Part(ZOMBATAR_PAGE_FACIAL_HAIR) == 18);

    if (failures == 0) std::printf("zombatar screen flow checks passed\n");
    return failures ? 1 : 0;
}
