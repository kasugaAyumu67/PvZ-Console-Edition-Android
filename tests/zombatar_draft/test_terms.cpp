// Host test of the terms gate: accept needs the box ticked, the acceptance is kept in a file, back leaves without it.
#include "zombatar_terms.h"

#include <cstdio>
#include <filesystem>

using namespace zombatar;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); ++failures; } } while (0)

int main()
{
    const auto flag = std::filesystem::temp_directory_path() / "zombatar_terms_test.flag";
    std::filesystem::remove(flag);

    {
        Terms t(flag);
        CHECK(!t.Accepted());
        // Accept without the box: stay, and the arrow flashes.
        CHECK(t.Accept() == Terms::Result::Stay);
        CHECK(t.ArrowFlashing());
        CHECK(!t.Accepted());
        // Back leaves without accepting.
        CHECK(t.Back() == Terms::Result::Back);
        CHECK(!std::filesystem::exists(flag));
        // Tick the box: the arrow stops; accept now saves the acceptance.
        t.SetChecked(true);
        CHECK(!t.ArrowFlashing());
        CHECK(t.Accept() == Terms::Result::Accepted);
        CHECK(t.Accepted());
    }
    // A new session reads the flag: the terms are not shown again.
    Terms again(flag);
    CHECK(again.Accepted());
    std::filesystem::remove(flag);

    if (failures == 0) std::printf("zombatar terms checks passed\n");
    return failures ? 1 : 0;
}
