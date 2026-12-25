/*
 * Zombatar core data (generated from PvZ-Portable's Zombatar.h / Zombatar.cpp, LGPL-3.0-or-later).
 * Copyright (C) 2026 Zhou Qiankang <wszqkzqk@qq.com>
 * See zombatar_core.h for the license notice.
 */
#include "zombatar_core.h"

#include <algorithm>

namespace zombatar {

namespace {

const Color kPalette[] = {
    {134, 147, 122},
    {79, 135, 94},
    {127, 135, 94},
    {120, 130, 50},
    {156, 163, 105},
    {96, 151, 11},
    {147, 184, 77},
    {82, 143, 54},
    {121, 168, 99},
    {65, 156, 74},
    {107, 178, 114},
    {104, 121, 90},
    {151, 33, 33},
    {199, 53, 53},
    {220, 112, 47},
    {251, 251, 172},
    {240, 210, 87},
    {165, 126, 65},
    {106, 72, 32},
    {72, 35, 5},
    {50, 56, 61},
    {0, 0, 10},
    {197, 239, 239},
    {63, 109, 242},
    {13, 202, 151},
    {158, 183, 19},
    {30, 210, 64},
    {225, 65, 230},
    {128, 47, 204},
    {255, 255, 255},
    {238, 19, 24},
    {247, 89, 215},
    {239, 198, 253},
    {160, 56, 241},
    {86, 74, 241},
    {74, 160, 241},
    {199, 244, 251},
    {49, 238, 237},
    {16, 194, 66},
    {112, 192, 33},
    {16, 145, 52},
    {248, 247, 41},
    {227, 180, 20},
    {241, 115, 25},
    {248, 247, 175},
    {103, 85, 54},
    {159, 17, 20},
    {255, 255, 255}
};

constexpr PartLayout kClothes[12] = {
    {88, 110, 0, 0, 0},
    {75, 100, 0, 0, 0},
    {85, 112, 0, 0, 0},
    {76, 110, 0, 0, 0},
    {89, 115, 0, 0, 0},
    {93, 110, 0, 0, 0},
    {78, 105, 0, 0, 0},
    {88, 110, 0, 0, 0},
    {88, 102, 0, 0, 0},
    {85, 110, 0, 0, 0},
    {85, 110, 0, 0, 0},
    {79, 112, 0, 0, 0}
};

constexpr PartLayout kTidbits[14] = {
    {28, 63, 18, 48, 2},
    {28, 63, 0, 0, 2},
    {46, 111, 0, 0, 2},
    {31, 62, 0, 0, 2},
    {31, 58, 0, 0, 2},
    {28, 66, 0, 0, 2},
    {28, 72, 0, 0, 2},
    {33, 55, 0, 0, 2},
    {21, 76, 0, 0, 2},
    {36, 71, 0, 0, 2},
    {36, 70, 0, 0, 2},
    {86, 91, 0, 6, 2},
    {88, 50, 0, 8, 2},
    {113, 115, 0, 0, 2}
};

constexpr PartLayout kAccessory[15] = {
    {103, 110, 0, 0, 4},
    {108, 110, 0, 0, 4},
    {86, 113, 0, 0, 4},
    {131, 95, 0, 0, 4},
    {131, 100, 0, 0, 4},
    {131, 100, 0, 0, 4},
    {104, 111, 0, 0, 4},
    {118, 65, 0, 0, 4},
    {61, 118, 0, 0, 4},
    {43, 100, 0, 0, 4},
    {135, 92, 0, 0, 4},
    {78, 130, 0, 0, 4},
    {68, 145, 0, 0, 4},
    {133, 70, 0, 0, 4},
    {13, 40, 0, 0, 10}
};

constexpr PartLayout kFacialHair[24] = {
    {35, 107, 1, 0, 6},
    {51, 110, 0, 0, 6},
    {45, 110, 0, 0, 6},
    {38, 105, 3, 2, 6},
    {69, 145, 0, 0, 6},
    {48, 112, 0, 0, 6},
    {13, 107, 0, 0, 6},
    {45, 105, 1, 1, 6},
    {41, 105, 1, 1, 6},
    {44, 112, 1, 2, 6},
    {43, 88, 1, 4, 6},
    {28, 105, 8, 1, 6},
    {45, 110, 0, 0, 6},
    {18, 103, 1, 1, 6},
    {63, 145, 2, 1, 6},
    {63, 140, 1, 1, 6},
    {43, 110, 0, 0, 6},
    {58, 96, 1, 3, 6},
    {46, 92, 0, 0, 6},
    {114, 80, 0, 0, 6},
    {118, 83, 1, 1, 6},
    {13, 87, 3, 4, 6},
    {58, 145, 1, 1, 6},
    {38, 108, 4, 2, 6}
};

constexpr PartLayout kHair[16] = {
    {23, 0, 8, 1, 8},
    {23, 25, 2, 3, 8},
    {23, 30, 0, 0, 8},
    {30, 15, 0, 0, 8},
    {36, 37, 0, 0, 8},
    {39, 13, 0, 0, 8},
    {51, 22, 0, 0, 8},
    {28, 15, 0, 0, 8},
    {128, 55, 0, 0, 8},
    {22, 32, 0, 0, 8},
    {25, 19, 2, 2, 8},
    {51, -5, 2, 2, 8},
    {33, 13, 2, 2, 8},
    {9, -2, 1, 5, 8},
    {45, 4, 0, -1, 8},
    {26, 20, 0, 0, 8}
};

constexpr PartLayout kEyewear[16] = {
    {28, 73, 0, 0, 10},
    {31, 85, 0, -1, 10},
    {28, 69, 0, 1, 10},
    {28, 78, 0, -1, 10},
    {30, 75, -1, -1, 10},
    {30, 78, -1, -1, 10},
    {50, 90, -1, -1, 10},
    {32, 70, -1, -1, 10},
    {36, 100, -1, -1, 10},
    {31, 75, -1, -1, 10},
    {31, 67, -1, -1, 10},
    {38, 95, -1, -1, 10},
    {30, 81, 0, 0, 10},
    {35, 64, 0, 0, 10},
    {42, 65, 0, 0, 10},
    {35, 65, 0, 0, 10}
};

constexpr PartLayout kHats[14] = {
    {28, 5, 2, 1, 12},
    {47, 12, 0, 0, 12},
    {36, 20, 15, -1, 12},
    {11, 10, 0, 0, 12},
    {41, 16, 0, 0, 12},
    {18, 3, 4, -2, 12},
    {53, 17, 0, 15, 12},
    {3, 0, 0, -2, 12},
    {38, 0, -1, -2, 12},
    {13, 45, 0, 0, 12},
    {63, 8, 1, 14, 12},
    {43, 15, 0, 0, 12},
    {18, 0, 0, 0, 12},
    {23, 5, 0, 0, 12}
};

}  // namespace

int ReadSlot(const uint8_t* record, int slot) {
    uint32_t v = static_cast<uint32_t>(record[slot * 4]) | (static_cast<uint32_t>(record[slot * 4 + 1]) << 8) |
                 (static_cast<uint32_t>(record[slot * 4 + 2]) << 16) | (static_cast<uint32_t>(record[slot * 4 + 3]) << 24);
    if (v > static_cast<uint32_t>(INT32_MAX)) return -1;
    return static_cast<int>(v);
}

void WriteSlot(uint8_t* record, int slot, int value) {
    uint32_t v = static_cast<uint32_t>(value);
    record[slot * 4] = static_cast<uint8_t>(v);
    record[slot * 4 + 1] = static_cast<uint8_t>(v >> 8);
    record[slot * 4 + 2] = static_cast<uint8_t>(v >> 16);
    record[slot * 4 + 3] = static_cast<uint8_t>(v >> 24);
}

size_t PaletteSize() { return sizeof(kPalette) / sizeof(kPalette[0]); }

Color GetColor(int index) {
    if (index < 0) return Color{255, 255, 255};
    return kPalette[std::min(static_cast<size_t>(index), PaletteSize() - 1)];
}

int RemapAccessoryForRuntime(int index) {
    switch (index) {
        case 5: return 14;
        case 6: return 5;
        case 7: return 6;
        case 8: return 12;
        case 9: return 7;
        case 10: return 9;
        case 11: return 10;
        case 12: return 11;
        case 14: return 8;
        default: return index;
    }
}

const PartLayout* GetPartLayout(Page page, int index) {
    switch (page) {
        case PAGE_CLOTHES: return index < 12 ? &kClothes[index] : nullptr;
        case PAGE_TIDBITS: return index < 14 ? &kTidbits[index] : nullptr;
        case PAGE_ACCESSORY: return index < 15 ? &kAccessory[index] : nullptr;
        case PAGE_FACIAL_HAIR: {
            int i = index;
            if (i > 16) i -= i / 17;
            return i < 24 ? &kFacialHair[i] : nullptr;
        }
        case PAGE_HAIR: return index < 16 ? &kHair[index] : nullptr;
        case PAGE_EYEWEAR: return index < 16 ? &kEyewear[index] : nullptr;
        case PAGE_HATS: return index < 14 ? &kHats[index] : nullptr;
        default: return nullptr;
    }
}

int PartSlot(Page page) {
    switch (page) {
        case PAGE_SKIN: return SLOT_SKIN_PART;
        case PAGE_CLOTHES: return SLOT_CLOTHES;
        case PAGE_TIDBITS: return SLOT_TIDBITS;
        case PAGE_ACCESSORY: return SLOT_ACCESSORY;
        case PAGE_FACIAL_HAIR: return SLOT_FACIAL_HAIR;
        case PAGE_HAIR: return SLOT_HAIR;
        case PAGE_EYEWEAR: return SLOT_EYEWEAR;
        case PAGE_HATS: return SLOT_HATS;
        case PAGE_BACKDROPS: return SLOT_BACKGROUND;
        default: return SLOT_SKIN_PART;
    }
}

int ColorSlot(Page page) {
    switch (page) {
        case PAGE_SKIN: return SLOT_SKIN_COLOR;
        case PAGE_CLOTHES: return SLOT_CLOTHES_COLOR;
        case PAGE_TIDBITS: return SLOT_TIDBITS_COLOR;
        case PAGE_ACCESSORY: return SLOT_ACCESSORY_COLOR;
        case PAGE_FACIAL_HAIR: return SLOT_FACIAL_HAIR_COLOR;
        case PAGE_HAIR: return SLOT_HAIR_COLOR;
        case PAGE_EYEWEAR: return SLOT_EYEWEAR_COLOR;
        case PAGE_HATS: return SLOT_HATS_COLOR;
        case PAGE_BACKDROPS: return SLOT_BACKGROUND_COLOR;
        default: return SLOT_SKIN_COLOR;
    }
}

}  // namespace zombatar
