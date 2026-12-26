// Host test of the Zombatar screens (List, Create, Confirm): buttons move between them, heads are saved, listed,
// deleted and limited to MAX_ZOMBATAR_HEADS, and the store file keeps what was saved.
#include "zombatar_flow.h"

#include <cstdio>
#include <filesystem>

using namespace zombatar;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); ++failures; } } while (0)

// The centre of a rectangle, the point a finger would hit.
static void Centre(const Rect& r, int& x, int& y) { x = r.x + r.w / 2; y = r.y + r.h / 2; }

// Button centres as ZombatarWidget places them (see zombatar_flow.cpp).
static void At(int x0, int y0, int w, int h, int& x, int& y) { x = x0 + w / 2; y = y0 + h / 2; }
static void Back(int& x, int& y) { At(278, 528, 98, 26, x, y); }
static void View(int& x, int& y) { At(65, 472, 115, 26, x, y); }
static void Finished(int& x, int& y) { At(445, 472, 103, 26, x, y); }
static void Accept(int& x, int& y) { At(155, 345, 103, 26, x, y); }
static void ConfirmBack(int& x, int& y) { At(385, 345, 98, 26, x, y); }
static void New(int& x, int& y) { At(195, 395, 234, 39, x, y); }
static void Prev(int& x, int& y) { At(120, 398, 33, 38, x, y); }
static void Next(int& x, int& y) { At(467, 398, 33, 38, x, y); }
static void Delete(int& x, int& y) { At(346, 146, 60, 20, x, y); }

// Makes one head from an empty editor: a skin colour is picked, then the head is finished and accepted.
// Returns the event of the accepting touch.
static FlowEvent CreateHead(Flow& f, const ScreenSizes& sizes, int colour)
{
    int x = 0, y = 0;
    CHECK(f.Mode() == FlowMode::Create);
    Centre(ColorRect(colour, sizes), x, y);
    CHECK(f.Touch(x, y).redraw);
    Finished(x, y);
    f.Touch(x, y);
    CHECK(f.Mode() == FlowMode::Confirm);
    Accept(x, y);
    return f.Touch(x, y);
}

int main()
{
    const std::filesystem::path file = std::filesystem::temp_directory_path() / "zombatar_flow_test.bin";
    std::filesystem::remove(file);
    ScreenSizes sizes;
    int x = 0, y = 0;

    // 1. No heads: the screen opens on an empty editor. Back leaves the Zombatar.
    {
        Store store(file);
        CHECK(store.Load());
        Flow f(store, sizes);
        f.Open();
        CHECK(f.Mode() == FlowMode::Create);
        Back(x, y);
        CHECK(f.Touch(x, y).exit);
        CHECK(f.Mode() == FlowMode::Create);
    }

    // 2. Make one head, confirm it, and find it again after reading the file back.
    {
        Store store(file);
        CHECK(store.Load());
        Flow f(store, sizes);
        f.Open();
        Centre(ColorRect(5, sizes), x, y);
        CHECK(f.Touch(x, y).redraw);
        CHECK(f.Editor().CurrentDraft().Color(ZOMBATAR_PAGE_SKIN) == 5);
        Finished(x, y);
        CHECK(!f.Touch(x, y).limitReached);
        CHECK(f.Mode() == FlowMode::Confirm);

        // Confirm's own Back returns to the editor, and the draft is still there.
        ConfirmBack(x, y);
        CHECK(f.Touch(x, y).redraw);
        CHECK(f.Mode() == FlowMode::Create);
        CHECK(f.Editor().CurrentDraft().Color(ZOMBATAR_PAGE_SKIN) == 5);

        Finished(x, y);
        f.Touch(x, y);
        Accept(x, y);
        FlowEvent e = f.Touch(x, y);
        CHECK(e.redraw && !e.saveFailed);
        CHECK(f.Mode() == FlowMode::List);
        CHECK(f.Current() == 0);
        CHECK(store.Count() == 1);
    }
    {
        Store store(file);
        CHECK(store.Load());
        CHECK(store.Count() == 1);
        Flow f(store, sizes);
        f.Open();
        CHECK(f.Mode() == FlowMode::List);
        CHECK(f.Editor().CurrentDraft().Color(ZOMBATAR_PAGE_SKIN) == 5);

        // With a head saved, the editor shows View, which goes back to the list.
        New(x, y);
        CHECK(f.Touch(x, y).redraw && f.Mode() == FlowMode::Create);
        View(x, y);
        CHECK(f.Touch(x, y).redraw);
        CHECK(f.Mode() == FlowMode::List);
    }

    // 3. List: New starts a second head; saving it opens the list on the newest one; Prev and Next move between them.
    {
        Store store(file);
        CHECK(store.Load());
        Flow f(store, sizes);
        f.Open();
        New(x, y);
        CHECK(f.Touch(x, y).redraw);
        CHECK(f.Mode() == FlowMode::Create);
        CHECK(CreateHead(f, sizes, 2).redraw);
        CHECK(f.Mode() == FlowMode::List);
        CHECK(store.Count() == 2 && f.Current() == 1);
        // The list draws from the store, so the saved record (not the reset draft) holds the new head's colour.
        Draft saved;
        saved.Decode(store.Get(f.Current()));
        CHECK(saved.Color(ZOMBATAR_PAGE_SKIN) == 2);

        Prev(x, y);
        CHECK(f.Touch(x, y).redraw);
        CHECK(f.Current() == 0);
        CHECK(f.Editor().CurrentDraft().Color(ZOMBATAR_PAGE_SKIN) == 5);
        // Before the first head the Prev button is not there: the touch does nothing.
        CHECK(!f.Touch(x, y).redraw);
        Next(x, y);
        CHECK(f.Touch(x, y).redraw);
        CHECK(f.Current() == 1);
        // After the last head the Next button is not there.
        CHECK(!f.Touch(x, y).redraw);

        // Delete asks first; the answer removes the head shown (the second one).
        Delete(x, y);
        CHECK(f.Touch(x, y).askDelete);
        CHECK(store.Count() == 2);
        CHECK(f.ConfirmDelete().redraw);
        CHECK(store.Count() == 1);
        CHECK(f.Mode() == FlowMode::List && f.Current() == 0);

        // Deleting the last head leaves the editor, empty.
        Delete(x, y);
        CHECK(f.Touch(x, y).askDelete);
        f.ConfirmDelete();
        CHECK(store.Count() == 0);
        CHECK(f.Mode() == FlowMode::Create);
    }
    {
        // The deletes reached the file.
        Store store(file);
        CHECK(store.Load());
        CHECK(store.Count() == 0);
    }

    // 4. Cancel: from Confirm it goes back to the editor; from the editor it leaves the Zombatar.
    {
        Store store(file);
        CHECK(store.Load());
        Flow f(store, sizes);
        f.Open();
        Finished(x, y);
        f.Touch(x, y);
        CHECK(f.Mode() == FlowMode::Confirm);
        FlowEvent e = f.Cancel();
        CHECK(e.redraw && !e.exit);
        CHECK(f.Mode() == FlowMode::Create);
        e = f.Cancel();
        CHECK(e.exit);
    }

    // 5. The limit: a full store (MAX_SAVED_ZOMBATARS) refuses New and the confirm step, and saves nothing more.
    {
        uint8_t record[kRecordSize] = {};
        Store store(file);
        CHECK(store.Load());
        while (store.Count() < MAX_SAVED_ZOMBATARS) CHECK(store.Add(record));
        CHECK(store.Save());
    }
    {
        Store store(file);
        CHECK(store.Load());
        CHECK(store.Count() == MAX_SAVED_ZOMBATARS);
        Flow f(store, sizes);
        f.Open();
        CHECK(f.Mode() == FlowMode::List);
        New(x, y);
        CHECK(f.Touch(x, y).limitReached);
        CHECK(f.Mode() == FlowMode::List);
        CHECK(store.Count() == MAX_SAVED_ZOMBATARS);
    }
    {
        // One below the limit: the last head can still be made; then the limit applies again.
        Store store(file);
        CHECK(store.Load());
        CHECK(store.Remove(store.Count() - 1));
        CHECK(store.Save());
        CHECK(store.Count() == MAX_SAVED_ZOMBATARS - 1);
        Flow f(store, sizes);
        f.Open();
        New(x, y);
        CHECK(f.Touch(x, y).redraw);
        CHECK(CreateHead(f, sizes, 7).redraw);
        CHECK(store.Count() == MAX_SAVED_ZOMBATARS);
        New(x, y);
        CHECK(f.Touch(x, y).limitReached);
    }

    std::filesystem::remove(file);
    if (failures) {
        std::fprintf(stderr, "%d zombatar flow check(s) failed\n", failures);
        return 1;
    }
    std::printf("zombatar flow checks passed\n");
    return 0;
}
