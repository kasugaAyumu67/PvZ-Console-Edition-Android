#include "zombatar_core.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace zombatar;
int main() {
    // record roundtrip, little-endian byte order
    uint8_t rec[RECORD_BYTES];
    memset(rec, 0, sizeof rec);
    WriteSlot(rec, SLOT_HAIR, 7);
    assert(rec[SLOT_HAIR * 4] == 7 && rec[SLOT_HAIR * 4 + 1] == 0);
    assert(ReadSlot(rec, SLOT_HAIR) == 7);
    WriteSlot(rec, SLOT_BACKGROUND_COLOR, 47);
    assert(ReadSlot(rec, SLOT_BACKGROUND_COLOR) == 47);
    // a value above INT32_MAX reads as -1 (no part), as in the original
    WriteSlot(rec, SLOT_HATS, -1);
    assert(ReadSlot(rec, SLOT_HATS) == -1);
    // palette: size, clamp and white for negative
    assert(PaletteSize() == 48);
    Color c = GetColor(-3); assert(c.r == 255 && c.g == 255 && c.b == 255);
    Color last = GetColor(999); Color ref = GetColor(47);
    assert(last.r == ref.r && last.g == ref.g && last.b == ref.b);
    Color first = GetColor(0); assert(first.r == 134 && first.g == 147 && first.b == 122);
    // accessory remap spot checks
    assert(RemapAccessoryForRuntime(5) == 14 && RemapAccessoryForRuntime(14) == 8 && RemapAccessoryForRuntime(0) == 0);
    // layouts: bounds and a few values
    assert(GetPartLayout(PAGE_CLOTHES, 12) == nullptr);
    const PartLayout* cl0 = GetPartLayout(PAGE_CLOTHES, 0); assert(cl0 && cl0->offsetX == 88 && cl0->offsetY == 110);
    const PartLayout* hair2 = GetPartLayout(PAGE_HAIR, 2); assert(hair2 && hair2->drawOrder == 8);
    const PartLayout* hats0 = GetPartLayout(PAGE_HATS, 0); assert(hats0 && hats0->drawOrder == 12);
    // facial hair skip rule from the original: 17 -> 16, 18 -> 17
    const PartLayout* fh16 = GetPartLayout(PAGE_FACIAL_HAIR, 16);
    const PartLayout* fh17 = GetPartLayout(PAGE_FACIAL_HAIR, 17);
    const PartLayout* fh18 = GetPartLayout(PAGE_FACIAL_HAIR, 18);
    assert(fh17 == fh16);      // 17 -> 16
    assert(fh18 == &fh16[1]);  // 18 -> 17
    // slots: every page has a part slot and a color slot, distinct per page
    assert(PartSlot(PAGE_SKIN) == SLOT_SKIN_PART && ColorSlot(PAGE_SKIN) == SLOT_SKIN_COLOR);
    assert(PartSlot(PAGE_BACKDROPS) == SLOT_BACKGROUND && ColorSlot(PAGE_BACKDROPS) == SLOT_BACKGROUND_COLOR);
    assert(PartSlot(PAGE_HAIR) == SLOT_HAIR && ColorSlot(PAGE_HAIR) == SLOT_HAIR_COLOR);
    printf("all zombatar_core checks passed\n");
    return 0;
}
