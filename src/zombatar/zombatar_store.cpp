#include "zombatar_store.h"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <system_error>

namespace zombatar {
namespace {
constexpr char kMagic[4] = {'Z', 'M', 'B', 'T'};
constexpr uint32_t kVersion = 1;
constexpr size_t kHeaderBytes = 4 + 4 + 4;

void PutLE32(uint8_t* out, uint32_t v) {
    out[0] = static_cast<uint8_t>(v);
    out[1] = static_cast<uint8_t>(v >> 8);
    out[2] = static_cast<uint8_t>(v >> 16);
    out[3] = static_cast<uint8_t>(v >> 24);
}
uint32_t GetLE32(const uint8_t* in) {
    return static_cast<uint32_t>(in[0]) | (static_cast<uint32_t>(in[1]) << 8) | (static_cast<uint32_t>(in[2]) << 16) |
           (static_cast<uint32_t>(in[3]) << 24);
}
}  // namespace

bool Store::Load() {
    records_.clear();
    std::error_code ec;
    if (!std::filesystem::exists(file_, ec)) return true;
    std::ifstream in(file_, std::ios::binary);
    if (!in) return false;
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (bytes.size() < kHeaderBytes || std::memcmp(bytes.data(), kMagic, 4) != 0) return false;
    if (GetLE32(bytes.data() + 4) != kVersion) return false;
    const uint32_t count = GetLE32(bytes.data() + 8);
    if (count > static_cast<uint32_t>(MAX_SAVED_ZOMBATARS)) return false;
    if (bytes.size() != kHeaderBytes + size_t(count) * RECORD_BYTES) return false;
    for (uint32_t i = 0; i < count; ++i) {
        const uint8_t* at = bytes.data() + kHeaderBytes + size_t(i) * RECORD_BYTES;
        records_.emplace_back(at, at + RECORD_BYTES);
    }
    return true;
}

bool Store::Save() const {
    std::error_code ec;
    if (file_.has_parent_path()) std::filesystem::create_directories(file_.parent_path(), ec);

    std::vector<uint8_t> bytes(kHeaderBytes + records_.size() * RECORD_BYTES);
    std::memcpy(bytes.data(), kMagic, 4);
    PutLE32(bytes.data() + 4, kVersion);
    PutLE32(bytes.data() + 8, static_cast<uint32_t>(records_.size()));
    for (size_t i = 0; i < records_.size(); ++i)
        std::memcpy(bytes.data() + kHeaderBytes + i * RECORD_BYTES, records_[i].data(), RECORD_BYTES);

    std::filesystem::path tmp = file_;
    tmp += ".tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) return false;
        out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        if (!out) return false;
    }
    std::filesystem::rename(tmp, file_, ec);
    return !ec;
}

const uint8_t* Store::Get(int index) const {
    if (index < 0 || index >= Count()) return nullptr;
    return records_[size_t(index)].data();
}

bool Store::Add(const uint8_t* record) {
    if (Count() >= MAX_SAVED_ZOMBATARS) return false;
    records_.emplace_back(record, record + RECORD_BYTES);
    return true;
}

bool Store::Remove(int index) {
    if (index < 0 || index >= Count()) return false;
    records_.erase(records_.begin() + index);
    return true;
}

}  // namespace zombatar
