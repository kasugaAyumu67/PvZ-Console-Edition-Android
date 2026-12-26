/*
 * Copyright (C) 2026 Zhou Qiankang <wszqkzqk@qq.com>
 *
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 * This file is part of PvZ-Portable.
 *
 * PvZ-Portable is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * PvZ-Portable is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with PvZ-Portable. If not, see <https://www.gnu.org/licenses/>.
 */

#ifndef PVZP_LAWN_SYSTEM_ZOMBATAR_H
#define PVZP_LAWN_SYSTEM_ZOMBATAR_H

#include "../zombatar_raster/raster.h"

#include <algorithm>
#include <cstdint>
#include <cstring>

enum ZombatarRecordSlot
{
	ZOMBATAR_SLOT_SKIN_PART = 0,
	ZOMBATAR_SLOT_SKIN_COLOR = 1,
	ZOMBATAR_SLOT_CLOTHES = 2,
	ZOMBATAR_SLOT_CLOTHES_COLOR = 3,
	ZOMBATAR_SLOT_TIDBITS = 4,
	ZOMBATAR_SLOT_TIDBITS_COLOR = 5,
	ZOMBATAR_SLOT_ACCESSORY = 6,
	ZOMBATAR_SLOT_ACCESSORY_COLOR = 7,
	ZOMBATAR_SLOT_FACIAL_HAIR = 8,
	ZOMBATAR_SLOT_FACIAL_HAIR_COLOR = 9,
	ZOMBATAR_SLOT_HAIR = 10,
	ZOMBATAR_SLOT_HAIR_COLOR = 11,
	ZOMBATAR_SLOT_EYEWEAR = 12,
	ZOMBATAR_SLOT_EYEWEAR_COLOR = 13,
	ZOMBATAR_SLOT_HATS = 14,
	ZOMBATAR_SLOT_HATS_COLOR = 15,
	ZOMBATAR_SLOT_BACKGROUND = 16,
	ZOMBATAR_SLOT_BACKGROUND_COLOR = 17
};

inline uint32_t ZombatarReadRecordSlot(const uint8_t* theRecord, int theSlot)
{
	uint32_t aValue = 0;
	memcpy(&aValue, theRecord + theSlot * 4, sizeof(aValue));
	return zraster::FromLE32(aValue);
}

inline int ZombatarReadSignedRecordSlot(const uint8_t* theRecord, int theSlot)
{
	uint32_t aValue = ZombatarReadRecordSlot(theRecord, theSlot);
	if (aValue > static_cast<uint32_t>(INT32_MAX))
		return -1;
	return static_cast<int>(aValue);
}

inline void ZombatarWriteRecordSlot(uint8_t* theRecord, int theSlot, int theValue)
{
	uint32_t aValue = zraster::ToLE32(static_cast<uint32_t>(theValue));
	memcpy(theRecord + theSlot * 4, &aValue, sizeof(aValue));
}

inline constexpr zraster::Color gZombatarColors[] =
{
	zraster::Color(134, 147, 122), zraster::Color(79, 135, 94), zraster::Color(127, 135, 94), zraster::Color(120, 130, 50),
	zraster::Color(156, 163, 105), zraster::Color(96, 151, 11), zraster::Color(147, 184, 77), zraster::Color(82, 143, 54),
	zraster::Color(121, 168, 99), zraster::Color(65, 156, 74), zraster::Color(107, 178, 114), zraster::Color(104, 121, 90),
	zraster::Color(151, 33, 33), zraster::Color(199, 53, 53), zraster::Color(220, 112, 47), zraster::Color(251, 251, 172),
	zraster::Color(240, 210, 87), zraster::Color(165, 126, 65), zraster::Color(106, 72, 32), zraster::Color(72, 35, 5),
	zraster::Color(50, 56, 61), zraster::Color(0, 0, 10), zraster::Color(197, 239, 239), zraster::Color(63, 109, 242),
	zraster::Color(13, 202, 151), zraster::Color(158, 183, 19), zraster::Color(30, 210, 64), zraster::Color(225, 65, 230),
	zraster::Color(128, 47, 204), zraster::Color(255, 255, 255), zraster::Color(238, 19, 24), zraster::Color(247, 89, 215),
	zraster::Color(239, 198, 253), zraster::Color(160, 56, 241), zraster::Color(86, 74, 241), zraster::Color(74, 160, 241),
	zraster::Color(199, 244, 251), zraster::Color(49, 238, 237), zraster::Color(16, 194, 66), zraster::Color(112, 192, 33),
	zraster::Color(16, 145, 52), zraster::Color(248, 247, 41), zraster::Color(227, 180, 20), zraster::Color(241, 115, 25),
	zraster::Color(248, 247, 175), zraster::Color(103, 85, 54), zraster::Color(159, 17, 20), zraster::Color(255, 255, 255)
};

constexpr zraster::Color ZombatarGetColor(int theIndex)
{
	if (theIndex < 0)
		return zraster::Color(255, 255, 255);
	return gZombatarColors[std::min(theIndex, static_cast<int>(sizeof(gZombatarColors) / sizeof(gZombatarColors[0])) - 1)];
}

constexpr int ZombatarRemapAccessoryForRuntime(int theIndex)
{
	switch (theIndex)
	{
	case 5: return 14;
	case 6: return 5;
	case 7: return 6;
	case 8: return 12;
	case 9: return 7;
	case 10: return 9;
	case 11: return 10;
	case 12: return 11;
	case 14: return 8;
	default: return theIndex;
	}
}

enum ZombatarPage
{
	ZOMBATAR_PAGE_SKIN,
	ZOMBATAR_PAGE_HAIR,
	ZOMBATAR_PAGE_FACIAL_HAIR,
	ZOMBATAR_PAGE_TIDBITS,
	ZOMBATAR_PAGE_EYEWEAR,
	ZOMBATAR_PAGE_CLOTHES,
	ZOMBATAR_PAGE_ACCESSORY,
	ZOMBATAR_PAGE_HATS,
	ZOMBATAR_PAGE_BACKDROPS,
	NUM_ZOMBATAR_PAGES
};

struct ZombatarPartLayout
{
	int mOffsetX;
	int mOffsetY;
	int mColorOffsetX;
	int mColorOffsetY;
	int mDrawOrder;
};

const ZombatarPartLayout* GetPartLayout(ZombatarPage thePage, int theIndex);

#endif
