// The state of the Zombatar editor: which part and which colour each page has chosen. It has the rules of
// ZombatarWidget (PvZ-Portable, LGPL-3.0-or-later, see NOTICE.md) and does not depend on any widget, so the same
// rules can drive the Android screen and the tests. Pages and records use the types of Zombatar.h.
#pragma once

#include "Zombatar.h"

#include <cstdint>

namespace zombatar {

inline constexpr int kColorNone = -1;                 // ZOMBATAR_COLOR_NONE
inline constexpr int kSkinColorCount = 12;            // ZOMBATAR_SKIN_COLOR_COUNT
inline constexpr int kPartColorCount = 18;            // ZOMBATAR_PART_COLOR_COUNT
inline constexpr int kBackdropDefaultColor = 47;      // ZOMBATAR_PART_COLOR_NONE_2
inline constexpr int kRecordSize = 0x48;              // ZOMBATAR_RECORD_SIZE

// Colour modes of a part (ZOMBATAR_COLOR_MODE_* in ZombatarWidget.cpp).
inline constexpr int ZOMBATAR_COLOR_MODE_SKIN = 0;
inline constexpr int ZOMBATAR_COLOR_MODE_1 = 1;
inline constexpr int ZOMBATAR_COLOR_MODE_2 = 2;
inline constexpr int ZOMBATAR_COLOR_MODE_NONE = 4;

// Items per page, in the order of ZombatarPage (ZOMBATAR_ITEMS_PER_PAGE).
inline constexpr int kItemsPerPage[NUM_ZOMBATAR_PAGES] = {0, 16, 24, 14, 16, 12, 15, 14, 5};

// Colour mode of a part (GetPartColorMode).
int PartColorMode(ZombatarPage page, int partIndex);

class Draft {
public:
    Draft() { Reset(); }

    // ResetDraft: no part on any page, except the default skin (part 0) and backdrop (part 4).
    void Reset();

    // DecodeRecord and EncodeRecord, with the same clamps as the widget.
    void Decode(const uint8_t* record);
    void Encode(uint8_t* record) const;

    int Part(ZombatarPage page) const { return mPart[page]; }
    int Color(ZombatarPage page) const { return mColor[page]; }

    // HandleGridClick: choosing an item. `partIndex` is the real index (the widget skips one index after 16).
    // The colour is cleared when the new part has no colour mode.
    void SelectPart(ZombatarPage page, int partIndex);

    // Choosing "none" on a page that allows it (PageAllowsNone).
    void ClearPart(ZombatarPage page);

    // HandleColorClick: false when the page has no colours or the index is out of range.
    bool SelectColor(ZombatarPage page, int colorIndex);

    static bool PageAllowsNone(ZombatarPage page) { return page != ZOMBATAR_PAGE_SKIN && page != ZOMBATAR_PAGE_BACKDROPS; }
    bool PageAllowsColors(ZombatarPage page) const;

private:
    int mPart[NUM_ZOMBATAR_PAGES];
    int mColor[NUM_ZOMBATAR_PAGES];
};

}  // namespace zombatar
