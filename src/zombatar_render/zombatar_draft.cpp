#include "zombatar_draft.h"

#include <algorithm>
#include <cstring>

namespace zombatar {

namespace {

// Record slots of each page (SlotForPart / SlotForColor in ZombatarWidget.cpp).
int SlotForPart(ZombatarPage page)
{
    switch (page) {
    case ZOMBATAR_PAGE_SKIN: return ZOMBATAR_SLOT_SKIN_PART;
    case ZOMBATAR_PAGE_CLOTHES: return ZOMBATAR_SLOT_CLOTHES;
    case ZOMBATAR_PAGE_TIDBITS: return ZOMBATAR_SLOT_TIDBITS;
    case ZOMBATAR_PAGE_ACCESSORY: return ZOMBATAR_SLOT_ACCESSORY;
    case ZOMBATAR_PAGE_FACIAL_HAIR: return ZOMBATAR_SLOT_FACIAL_HAIR;
    case ZOMBATAR_PAGE_HAIR: return ZOMBATAR_SLOT_HAIR;
    case ZOMBATAR_PAGE_EYEWEAR: return ZOMBATAR_SLOT_EYEWEAR;
    case ZOMBATAR_PAGE_HATS: return ZOMBATAR_SLOT_HATS;
    case ZOMBATAR_PAGE_BACKDROPS: return ZOMBATAR_SLOT_BACKGROUND;
    default: return ZOMBATAR_SLOT_SKIN_PART;
    }
}

int SlotForColor(ZombatarPage page)
{
    switch (page) {
    case ZOMBATAR_PAGE_SKIN: return ZOMBATAR_SLOT_SKIN_COLOR;
    case ZOMBATAR_PAGE_CLOTHES: return ZOMBATAR_SLOT_CLOTHES_COLOR;
    case ZOMBATAR_PAGE_TIDBITS: return ZOMBATAR_SLOT_TIDBITS_COLOR;
    case ZOMBATAR_PAGE_ACCESSORY: return ZOMBATAR_SLOT_ACCESSORY_COLOR;
    case ZOMBATAR_PAGE_FACIAL_HAIR: return ZOMBATAR_SLOT_FACIAL_HAIR_COLOR;
    case ZOMBATAR_PAGE_HAIR: return ZOMBATAR_SLOT_HAIR_COLOR;
    case ZOMBATAR_PAGE_EYEWEAR: return ZOMBATAR_SLOT_EYEWEAR_COLOR;
    case ZOMBATAR_PAGE_HATS: return ZOMBATAR_SLOT_HATS_COLOR;
    case ZOMBATAR_PAGE_BACKDROPS: return ZOMBATAR_SLOT_BACKGROUND_COLOR;
    default: return ZOMBATAR_SLOT_SKIN_COLOR;
    }
}

}  // namespace

int PartColorMode(ZombatarPage page, int partIndex)
{
    switch (page) {
    case ZOMBATAR_PAGE_SKIN: return ZOMBATAR_COLOR_MODE_SKIN;
    case ZOMBATAR_PAGE_CLOTHES: return ZOMBATAR_COLOR_MODE_NONE;
    case ZOMBATAR_PAGE_FACIAL_HAIR: return ZOMBATAR_COLOR_MODE_1;
    case ZOMBATAR_PAGE_HAIR: return partIndex == 2 ? ZOMBATAR_COLOR_MODE_NONE : ZOMBATAR_COLOR_MODE_1;
    case ZOMBATAR_PAGE_BACKDROPS: return partIndex == 4 ? ZOMBATAR_COLOR_MODE_2 : ZOMBATAR_COLOR_MODE_NONE;
    case ZOMBATAR_PAGE_TIDBITS:
        switch (partIndex) {
        case 0: case 1: case 2: case 9: case 10: case 11: return ZOMBATAR_COLOR_MODE_2;
        default: return ZOMBATAR_COLOR_MODE_NONE;
        }
    case ZOMBATAR_PAGE_EYEWEAR: return partIndex < 12 ? ZOMBATAR_COLOR_MODE_2 : ZOMBATAR_COLOR_MODE_NONE;
    case ZOMBATAR_PAGE_ACCESSORY:
        switch (partIndex) {
        case 7: case 9: case 11: case 12: return ZOMBATAR_COLOR_MODE_2;
        default: return ZOMBATAR_COLOR_MODE_NONE;
        }
    case ZOMBATAR_PAGE_HATS: return partIndex == 12 ? ZOMBATAR_COLOR_MODE_NONE : ZOMBATAR_COLOR_MODE_2;
    default: return ZOMBATAR_COLOR_MODE_NONE;
    }
}

void Draft::Reset()
{
    for (int i = 0; i < NUM_ZOMBATAR_PAGES; i++) {
        mPart[i] = -1;
        mColor[i] = kColorNone;
    }
    mPart[ZOMBATAR_PAGE_SKIN] = 0;
    mColor[ZOMBATAR_PAGE_SKIN] = 0;
    mPart[ZOMBATAR_PAGE_BACKDROPS] = 4;
    mColor[ZOMBATAR_PAGE_BACKDROPS] = kBackdropDefaultColor;
}

void Draft::Decode(const uint8_t* record)
{
    for (int i = 0; i < NUM_ZOMBATAR_PAGES; i++) {
        mPart[i] = -1;
        mColor[i] = kColorNone;
    }
    mPart[ZOMBATAR_PAGE_SKIN] = 0;
    const int skinColor = ZombatarReadSignedRecordSlot(record, ZOMBATAR_SLOT_SKIN_COLOR);
    mColor[ZOMBATAR_PAGE_SKIN] = skinColor < 0 ? 0 : std::min(skinColor, 11);

    for (int i = ZOMBATAR_PAGE_HAIR; i < NUM_ZOMBATAR_PAGES; i++) {
        const auto page = static_cast<ZombatarPage>(i);
        int count = kItemsPerPage[i];
        if (count > 16) count += count / 17;     // the grid skips one index after 16
        const int part = ZombatarReadSignedRecordSlot(record, SlotForPart(page));
        const int color = ZombatarReadSignedRecordSlot(record, SlotForColor(page));
        if (page == ZOMBATAR_PAGE_BACKDROPS)
            mPart[i] = std::clamp(part, 0, count - 1);
        else
            mPart[i] = (part >= 0 && part < count) ? part : -1;
        mColor[i] = color < 0 ? kColorNone : std::min(color, 47);
    }
}

void Draft::Encode(uint8_t* record) const
{
    std::memset(record, 0, kRecordSize);
    ZombatarWriteRecordSlot(record, ZOMBATAR_SLOT_SKIN_PART, kColorNone);
    ZombatarWriteRecordSlot(record, ZOMBATAR_SLOT_SKIN_COLOR, std::clamp(mColor[ZOMBATAR_PAGE_SKIN], 0, 11));
    for (int i = ZOMBATAR_PAGE_HAIR; i < NUM_ZOMBATAR_PAGES; i++) {
        const auto page = static_cast<ZombatarPage>(i);
        ZombatarWriteRecordSlot(record, SlotForPart(page), mPart[i]);
        ZombatarWriteRecordSlot(record, SlotForColor(page), mColor[i]);
    }
}

void Draft::SelectPart(ZombatarPage page, int partIndex)
{
    mPart[page] = partIndex;
    if (PartColorMode(page, partIndex) == ZOMBATAR_COLOR_MODE_NONE)
        mColor[page] = kColorNone;
}

void Draft::ClearPart(ZombatarPage page)
{
    if (!PageAllowsNone(page)) return;
    mPart[page] = -1;
    mColor[page] = kColorNone;
}

bool Draft::PageAllowsColors(ZombatarPage page) const
{
    if (page == ZOMBATAR_PAGE_SKIN) return true;
    if (mPart[page] < 0) return false;
    return PartColorMode(page, mPart[page]) != ZOMBATAR_COLOR_MODE_NONE;
}

bool Draft::SelectColor(ZombatarPage page, int colorIndex)
{
    if (!PageAllowsColors(page)) return false;
    const int count = page == ZOMBATAR_PAGE_SKIN ? kSkinColorCount : kPartColorCount;
    if (colorIndex < 0 || colorIndex >= count) return false;
    mColor[page] = colorIndex;
    return true;
}

}  // namespace zombatar
