// Host tests for the creation screen geometry (zombatar_layout.*). Expected values are worked out by hand from the
// formulas of ZombatarWidget::GetItemRect, GetColorRect, GetCategoryRect and HandleGridClick.
#include "zombatar_layout.h"

#include <cstdio>

using namespace zombatar;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); ++failures; } } while (0)

int main()
{
    ScreenSizes s;  // the 67x67 cells and 21x20 swatches of the widget's fallbacks

    // Grid origin: x = 25 + (560 - 6*63)/2 + 50 = 166; y = 25 + 2*(-4) + 120 = 137.
    Rect c0 = ItemRect(0, s);
    CHECK(c0.x == 166 && c0.y == 137 && c0.w == 67 && c0.h == 67);
    // Index 6 is the first cell of the second row: y = 137 + (67 + 3 - 4) = 203.
    CHECK(ItemRect(6, s).x == 166 && ItemRect(6, s).y == 203);
    // Inset hit rect: 9 px in from every side.
    CHECK(ItemHitRect(0, s).x == 175 && ItemHitRect(0, s).w == 49);

    // Colour swatches: 9 per row, step 21+4 in x and 20+4 in y; swatch 0 at (238,367), swatch 9 at (238,391).
    CHECK(ColorRect(0, s).x == 238 && ColorRect(0, s).y == 367);
    CHECK(ColorRect(9, s).x == 238 && ColorRect(9, s).y == 391);

    // Tabs: step max(8, 39-3) = 36; tab 1 at y = 128 + 36.
    CHECK(PageTabRect(1, s).y == 164 && PageTabRect(1, s).x == 58);

    // Real part index: sub-page 0 is 0..16; sub-page 1 starts at 17, which is past 16, so it becomes 18.
    CHECK(RealPartIndex(0, 16) == 16);
    CHECK(RealPartIndex(1, 0) == 18);
    CHECK(RealPartIndex(1, 16) == 34);

    // A touch on the centre of grid cell 5 of the hair page picks part 5 (hair has 16 items).
    ScreenState st;
    st.page = ZOMBATAR_PAGE_HAIR;
    st.pageAllowsNone = true;
    Rect cell5 = ItemHitRect(5, s);
    Action a = HitTest(cell5.x + 5, cell5.y + 5, st, s);
    CHECK(a.kind == ActionKind::Part && a.value == 5);

    // The "none" cell sits after the last item of the page (hair: 16 items, so index 16 is "none").
    Rect none = ItemHitRect(16, s);
    a = HitTest(none.x + 5, none.y + 5, st, s);
    CHECK(a.kind == ActionKind::ClearPart);

    // Skin has no "none" cell.
    st.page = ZOMBATAR_PAGE_SKIN;
    st.pageAllowsNone = false;
    a = HitTest(none.x + 5, none.y + 5, st, s);
    CHECK(a.kind == ActionKind::None);

    // Colours only when the page allows them.
    st.page = ZOMBATAR_PAGE_SKIN;
    st.pageAllowsColors = true;
    st.colorCount = 12;
    Rect sw9 = ColorRect(9, s);
    a = HitTest(sw9.x + 2, sw9.y + 2, st, s);
    CHECK(a.kind == ActionKind::Color && a.value == 9);
    st.pageAllowsColors = false;
    a = HitTest(sw9.x + 2, sw9.y + 2, st, s);
    CHECK(a.kind == ActionKind::None);

    // Tabs and page buttons take priority and work on any page.
    // Tabs overlap by 3 px (height 39, step 36): aim at the part of the tab that no other tab covers.
    Rect tab = PageTabRect(ZOMBATAR_PAGE_CLOTHES, s);
    a = HitTest(tab.x + 1, tab.y + 10, st, s);
    CHECK(a.kind == ActionKind::Page && a.value == ZOMBATAR_PAGE_CLOTHES);

    // Sub-pages: facial hair has 24 items, so it has two sub-pages; next is shown on the first only.
    st.page = ZOMBATAR_PAGE_FACIAL_HAIR;
    st.subPage = 0;
    st.maxSubPages = 2;
    Rect next = NextPageRect(s);
    CHECK(HitTest(next.x + 1, next.y + 1, st, s).kind == ActionKind::NextSubPage);
    st.subPage = 1;
    CHECK(HitTest(next.x + 1, next.y + 1, st, s).kind == ActionKind::None);
    Rect prev = PrevPageRect(s);
    CHECK(HitTest(prev.x + 1, prev.y + 1, st, s).kind == ActionKind::PrevSubPage);

    if (failures == 0) std::printf("zombatar layout checks passed\n");
    return failures ? 1 : 0;
}
