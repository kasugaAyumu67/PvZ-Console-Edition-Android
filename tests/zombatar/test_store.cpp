#include "zombatar_store.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
using namespace zombatar;
namespace fs = std::filesystem;
static void fill(uint8_t* rec, int seed) {
    for (int s = 0; s < RECORD_SLOTS; ++s) WriteSlot(rec, s, seed * 100 + s);
}
int main() {
    fs::path dir = fs::temp_directory_path() / "zmbt_test";
    fs::remove_all(dir);
    fs::path file = dir / "zombatars.bin";

    // missing file -> empty store, load succeeds
    Store s(file);
    assert(s.Load() && s.Count() == 0);

    // add 3 records, save, reload
    uint8_t r[RECORD_BYTES];
    for (int i = 0; i < 3; ++i) { fill(r, i); assert(s.Add(r)); }
    assert(s.Save());
    Store t(file);
    assert(t.Load() && t.Count() == 3);
    assert(ReadSlot(t.Get(2), SLOT_HATS_COLOR) == 2 * 100 + SLOT_HATS_COLOR);
    assert(std::memcmp(t.Get(0), s.Get(0), RECORD_BYTES) == 0);
    assert(t.Get(3) == nullptr && t.Get(-1) == nullptr);

    // remove the middle one: the last record moves down
    assert(t.Remove(1));
    assert(t.Count() == 2 && ReadSlot(t.Get(1), SLOT_HATS) == 2 * 100 + SLOT_HATS);
    assert(!t.Remove(5));

    // fill to the limit, then refuse
    Store full(dir / "full.bin");
    for (int i = 0; i < MAX_SAVED_ZOMBATARS; ++i) { fill(r, i); assert(full.Add(r)); }
    assert(!full.Add(r));
    assert(full.Save());
    Store back(dir / "full.bin");
    assert(back.Load() && back.Count() == MAX_SAVED_ZOMBATARS);

    // damaged files are rejected, not wiped
    { std::ofstream bad(dir / "bad.bin", std::ios::binary); bad << "NOPE"; }
    Store b(dir / "bad.bin");
    assert(!b.Load());
    // wrong length for the declared count
    {
        std::ofstream trunc(dir / "trunc.bin", std::ios::binary);
        const char hdr[12] = {'Z','M','B','T', 1,0,0,0, 2,0,0,0};
        trunc.write(hdr, 12);
    }
    Store c(dir / "trunc.bin");
    assert(!c.Load());
    // count above the limit
    {
        std::ofstream over(dir / "over.bin", std::ios::binary);
        const char hdr[12] = {'Z','M','B','T', 1,0,0,0, char(101),0,0,0};
        over.write(hdr, 12);
    }
    Store o(dir / "over.bin");
    assert(!o.Load());

    fs::remove_all(dir);
    printf("zombatar store checks passed\n");
    return 0;
}
