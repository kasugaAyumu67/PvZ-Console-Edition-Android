// Host tests for the Zombatar editor state (zombatar_draft.*). Each assertion is one rule of ZombatarWidget.
#include "zombatar_draft.h"

#include <cstdio>
#include <cstring>

using namespace zombatar;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); ++failures; } } while (0)

int main()
{
    // Defaults: skin 0 in colour 0, backdrop 4 in colour 47, nothing else chosen (ResetDraft).
    Draft d;
    CHECK(d.Part(ZOMBATAR_PAGE_SKIN) == 0 && d.Color(ZOMBATAR_PAGE_SKIN) == 0);
    CHECK(d.Part(ZOMBATAR_PAGE_BACKDROPS) == 4 && d.Color(ZOMBATAR_PAGE_BACKDROPS) == 47);
    CHECK(d.Part(ZOMBATAR_PAGE_HAIR) == -1 && d.Color(ZOMBATAR_PAGE_HAIR) == kColorNone);

    // Colour modes (GetPartColorMode).
    CHECK(PartColorMode(ZOMBATAR_PAGE_HAIR, 2) == ZOMBATAR_COLOR_MODE_NONE);
    CHECK(PartColorMode(ZOMBATAR_PAGE_HAIR, 3) == ZOMBATAR_COLOR_MODE_1);
    CHECK(PartColorMode(ZOMBATAR_PAGE_EYEWEAR, 11) == ZOMBATAR_COLOR_MODE_2);
    CHECK(PartColorMode(ZOMBATAR_PAGE_EYEWEAR, 12) == ZOMBATAR_COLOR_MODE_NONE);
    CHECK(PartColorMode(ZOMBATAR_PAGE_HATS, 12) == ZOMBATAR_COLOR_MODE_NONE);
    CHECK(PartColorMode(ZOMBATAR_PAGE_HATS, 0) == ZOMBATAR_COLOR_MODE_2);
    CHECK(PartColorMode(ZOMBATAR_PAGE_TIDBITS, 3) == ZOMBATAR_COLOR_MODE_NONE);
    CHECK(PartColorMode(ZOMBATAR_PAGE_ACCESSORY, 7) == ZOMBATAR_COLOR_MODE_2);
    CHECK(PartColorMode(ZOMBATAR_PAGE_CLOTHES, 0) == ZOMBATAR_COLOR_MODE_NONE);

    // Colours: the skin has 12, the parts 18; out of range is refused.
    CHECK(d.SelectColor(ZOMBATAR_PAGE_SKIN, 11));
    CHECK(!d.SelectColor(ZOMBATAR_PAGE_SKIN, 12));
    d.SelectPart(ZOMBATAR_PAGE_HAIR, 3);
    CHECK(d.SelectColor(ZOMBATAR_PAGE_HAIR, 17));
    CHECK(!d.SelectColor(ZOMBATAR_PAGE_HAIR, 18));

    // Choosing a part with no colour mode clears its colour; the page then refuses colours.
    d.SelectPart(ZOMBATAR_PAGE_HAIR, 2);
    CHECK(d.Color(ZOMBATAR_PAGE_HAIR) == kColorNone);
    CHECK(!d.PageAllowsColors(ZOMBATAR_PAGE_HAIR));
    CHECK(!d.SelectColor(ZOMBATAR_PAGE_HAIR, 1));

    // "None" on pages that allow it; skin and backdrop never clear.
    d.SelectPart(ZOMBATAR_PAGE_CLOTHES, 5);
    d.ClearPart(ZOMBATAR_PAGE_CLOTHES);
    CHECK(d.Part(ZOMBATAR_PAGE_CLOTHES) == -1);
    d.ClearPart(ZOMBATAR_PAGE_SKIN);
    CHECK(d.Part(ZOMBATAR_PAGE_SKIN) == 0);
    d.ClearPart(ZOMBATAR_PAGE_BACKDROPS);
    CHECK(d.Part(ZOMBATAR_PAGE_BACKDROPS) == 4);

    // Round trip: encode, decode, same draft.
    Draft a;
    a.SelectColor(ZOMBATAR_PAGE_SKIN, 5);
    a.SelectPart(ZOMBATAR_PAGE_HAIR, 3);
    a.SelectColor(ZOMBATAR_PAGE_HAIR, 14);
    a.SelectPart(ZOMBATAR_PAGE_EYEWEAR, 11);
    a.SelectColor(ZOMBATAR_PAGE_EYEWEAR, 9);
    a.SelectPart(ZOMBATAR_PAGE_BACKDROPS, 2);
    uint8_t rec[kRecordSize];
    a.Encode(rec);
    Draft b;
    b.Decode(rec);
    for (int p = 0; p < NUM_ZOMBATAR_PAGES; p++) {
        CHECK(a.Part(static_cast<ZombatarPage>(p)) == b.Part(static_cast<ZombatarPage>(p)));
        CHECK(a.Color(static_cast<ZombatarPage>(p)) == b.Color(static_cast<ZombatarPage>(p)));
    }

    // Decode clamps: a backdrop past its 5 items goes to the last one; other pages out of range become "none".
    uint8_t bad[kRecordSize];
    std::memset(bad, 0, sizeof bad);
    ZombatarWriteRecordSlot(bad, ZOMBATAR_SLOT_BACKGROUND, 99);
    ZombatarWriteRecordSlot(bad, ZOMBATAR_SLOT_HAIR, 40);
    ZombatarWriteRecordSlot(bad, ZOMBATAR_SLOT_SKIN_COLOR, 30);
    Draft c;
    c.Decode(bad);
    CHECK(c.Part(ZOMBATAR_PAGE_BACKDROPS) == 4);
    CHECK(c.Part(ZOMBATAR_PAGE_HAIR) == -1);
    CHECK(c.Color(ZOMBATAR_PAGE_SKIN) == 11);

    // The grid skips one index after 16: facial hair has 24 items, so its valid indices go up to 24.
    uint8_t facial[kRecordSize];
    std::memset(facial, 0, sizeof facial);
    ZombatarWriteRecordSlot(facial, ZOMBATAR_SLOT_FACIAL_HAIR, 24);
    Draft f;
    f.Decode(facial);
    CHECK(f.Part(ZOMBATAR_PAGE_FACIAL_HAIR) == 24);
    ZombatarWriteRecordSlot(facial, ZOMBATAR_SLOT_FACIAL_HAIR, 25);
    f.Decode(facial);
    CHECK(f.Part(ZOMBATAR_PAGE_FACIAL_HAIR) == -1);  // index 25 is past the 25 valid indices (24 items + skip)

    if (failures == 0) std::printf("zombatar draft checks passed\n");
    return failures ? 1 : 0;
}
