/*
 * Saved zombatars for the PvZ Xbox 360 Android port. Kept in the app's user folder, in a file of its own,
 * so the game's Xbox save format does not change.
 *
 * File layout (little-endian): "ZMBT", u32 version (1), u32 count, then count records of RECORD_BYTES each.
 * Derived from PvZ-Portable's zombatar save data (LGPL-3.0-or-later). Copyright (C) 2026 Zhou Qiankang.
 * See zombatar_core.h for the license notice.
 */
#ifndef PVZ_ZOMBATAR_STORE_H
#define PVZ_ZOMBATAR_STORE_H

#include "zombatar_core.h"

#include <filesystem>
#include <vector>

namespace zombatar {

class Store {
public:
    explicit Store(std::filesystem::path file) : file_(std::move(file)) {}

    // Reads the file. A missing file is an empty store (true). A damaged file is left alone (false), so a
    // broken save is never overwritten by an empty one.
    bool Load();
    // Writes through a temporary file and a rename, so a crash mid-write keeps the old file.
    bool Save() const;

    int Count() const { return static_cast<int>(records_.size()); }
    // Pointer to the record at index, or nullptr when out of range.
    const uint8_t* Get(int index) const;
    // Appends a copy of record. False when the store is full (MAX_SAVED_ZOMBATARS).
    bool Add(const uint8_t* record);
    // Removes index; later records move down one place, as PlayerInfo::DeleteZombatarFromIndex does.
    bool Remove(int index);

    const std::filesystem::path& File() const { return file_; }

private:
    std::filesystem::path file_;
    std::vector<std::vector<uint8_t>> records_;
};

}  // namespace zombatar

#endif  // PVZ_ZOMBATAR_STORE_H
