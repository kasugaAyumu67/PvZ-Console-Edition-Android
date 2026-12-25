/*
 * Zombatar core data: the 18-slot record, the color palette, the accessory remap and the
 * part layouts. No engine dependencies, so the same code can run on the Xbox 360 port's host side.
 *
 * Derived from PvZ-Portable (https://github.com/wszqkzqk/PvZ-Portable), SPDX-License-Identifier: LGPL-3.0-or-later.
 * Copyright (C) 2026 Zhou Qiankang <wszqkzqk@qq.com>
 *
 * This file is part of the PvZ Xbox 360 Android port work. It is free software under the terms of the
 * GNU Lesser General Public License as published by the Free Software Foundation, either version 3 of the
 * License, or (at your option) any later version. It is distributed WITHOUT ANY WARRANTY.
 * See <https://www.gnu.org/licenses/>.
 */
#ifndef PVZ_ZOMBATAR_CORE_H
#define PVZ_ZOMBATAR_CORE_H

#include <cstddef>
#include <cstdint>

namespace zombatar {

// One zombatar is stored as 18 little-endian 32-bit slots (part index and color index per page).
enum RecordSlot : int {
    SLOT_SKIN_PART = 0,     SLOT_SKIN_COLOR = 1,
    SLOT_CLOTHES = 2,       SLOT_CLOTHES_COLOR = 3,
    SLOT_TIDBITS = 4,       SLOT_TIDBITS_COLOR = 5,
    SLOT_ACCESSORY = 6,     SLOT_ACCESSORY_COLOR = 7,
    SLOT_FACIAL_HAIR = 8,   SLOT_FACIAL_HAIR_COLOR = 9,
    SLOT_HAIR = 10,         SLOT_HAIR_COLOR = 11,
    SLOT_EYEWEAR = 12,      SLOT_EYEWEAR_COLOR = 13,
    SLOT_HATS = 14,         SLOT_HATS_COLOR = 15,
    SLOT_BACKGROUND = 16,   SLOT_BACKGROUND_COLOR = 17,
    RECORD_SLOTS = 18
};

constexpr size_t RECORD_BYTES = RECORD_SLOTS * 4;
constexpr int MAX_SAVED_ZOMBATARS = 100;  // same limit as the PC GOTY save (MAX_NUM_ZOMBATARS)

struct Color {
    uint8_t r, g, b;
};

// Pages of the creator, in the order of the tabs.
enum Page : int {
    PAGE_SKIN, PAGE_HAIR, PAGE_FACIAL_HAIR, PAGE_TIDBITS, PAGE_EYEWEAR,
    PAGE_CLOTHES, PAGE_ACCESSORY, PAGE_HATS, PAGE_BACKDROPS,
    NUM_PAGES
};

struct PartLayout {
    int offsetX, offsetY;
    int colorOffsetX, colorOffsetY;
    int drawOrder;
};

// Reads slot `slot` from a record. Values above INT32_MAX are treated as -1 (no part), as in the original.
int ReadSlot(const uint8_t* record, int slot);
// Writes slot `slot` into a record, little-endian.
void WriteSlot(uint8_t* record, int slot, int value);

// Palette of 48 colors. Index < 0 gives white; indexes past the end clamp to the last color.
Color GetColor(int index);
size_t PaletteSize();

// Accessory index used by the runtime for a stored accessory index (see PvZ-Portable).
int RemapAccessoryForRuntime(int index);

// Layout of one part of a page. Returns nullptr when the index has no layout.
const PartLayout* GetPartLayout(Page page, int index);

// Slot that holds the part index and the color index of a page.
int PartSlot(Page page);  // every page has its own part slot
int ColorSlot(Page page);  // every page has its own color slot

}  // namespace zombatar

#endif  // PVZ_ZOMBATAR_CORE_H
