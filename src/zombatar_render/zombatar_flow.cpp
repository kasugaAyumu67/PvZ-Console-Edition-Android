#include "zombatar_flow.h"

#include <algorithm>

namespace zombatar {

namespace {

// Button rectangles of ZombatarWidget (ZOMBATAR_*_X / _Y and the Resize calls). The widget takes the Back size from its
// image; the fallback sizes are the ones it uses when the image is missing.
constexpr Rect kBack{278, 528, 98, 26};
constexpr Rect kView{65, 472, 115, 26};
constexpr Rect kFinished{445, 472, 103, 26};
constexpr Rect kAccept{155, 345, 103, 26};
constexpr Rect kConfirmBack{385, 345, 98, 26};
constexpr Rect kNew{195, 395, 234, 39};
constexpr Rect kPrevHead{120, 398, 33, 38};
constexpr Rect kNextHead{467, 398, 33, 38};
constexpr Rect kDelete{346, 146, 60, 20};  // the "Delete?" text's hit area (LIST_DELETE_RECT)

}  // namespace

Flow::Flow(Store& store, const ScreenSizes& sizes) : store_(store), editor_(sizes) {}

void Flow::Open()
{
    current_ = 0;
    if (store_.Count() > 0) {
        mode_ = FlowMode::List;
        ShowListHead(0);
    } else {
        mode_ = FlowMode::Create;
        editor_.Reset();
    }
}

FlowEvent Flow::Touch(int x, int y)
{
    const int count = store_.Count();
    switch (mode_) {
    case FlowMode::List:
        if (kBack.Contains(x, y)) return GoBack();
        if (kNew.Contains(x, y)) return NewHead();
        if (count > 1 && current_ > 0 && kPrevHead.Contains(x, y)) {
            ShowListHead(--current_);
            return {.redraw = true};
        }
        if (count > 1 && current_ + 1 < count && kNextHead.Contains(x, y)) {
            ShowListHead(++current_);
            return {.redraw = true};
        }
        if (count > 0 && kDelete.Contains(x, y)) return {.askDelete = true};
        return {};

    case FlowMode::Create:
        if (kBack.Contains(x, y)) return GoBack();
        if (count > 0 && kView.Contains(x, y)) return ViewList();
        if (kFinished.Contains(x, y)) return Finish();
        if (editor_.Touch(x, y)) return {.redraw = true};
        return {};

    case FlowMode::Confirm:
        if (kBack.Contains(x, y)) return GoBack();
        if (kConfirmBack.Contains(x, y)) {
            mode_ = FlowMode::Create;
            return {.redraw = true};
        }
        if (kAccept.Contains(x, y)) return Save();
        return {};
    }
    return {};
}

FlowEvent Flow::Cancel()
{
    if (mode_ == FlowMode::Confirm) {
        mode_ = FlowMode::Create;
        return {.redraw = true};
    }
    return GoBack();
}

FlowEvent Flow::ConfirmDelete()
{
    if (mode_ != FlowMode::List || store_.Count() <= 0) return {};
    store_.Remove(current_);
    FlowEvent event{.redraw = true};
    if (!store_.Save()) event.saveFailed = true;  // the head is gone from memory; the file keeps the old list
    if (store_.Count() > 0) {
        current_ = std::clamp(current_, 0, store_.Count() - 1);
        mode_ = FlowMode::List;
        ShowListHead(current_);
    } else {
        current_ = 0;
        mode_ = FlowMode::Create;
        editor_.Reset();
    }
    return event;
}

FlowEvent Flow::GoBack()
{
    // BackToSelector: the list when there are heads, otherwise the editor, with the draft cleared.
    FlowEvent event{.redraw = true, .exit = true};
    if (store_.Count() > 0) {
        mode_ = FlowMode::List;
        current_ = std::clamp(current_, 0, store_.Count() - 1);
    } else {
        mode_ = FlowMode::Create;
        current_ = 0;
    }
    editor_.Reset();
    return event;
}

FlowEvent Flow::ViewList()
{
    // ButtonDepress(VIEW): the draft is cleared and the list opens on the head it had.
    editor_.Reset();
    mode_ = FlowMode::List;
    current_ = std::clamp(current_, 0, store_.Count() - 1);
    return {.redraw = true};
}

FlowEvent Flow::NewHead()
{
    if (store_.Count() >= MAX_SAVED_ZOMBATARS) return {.limitReached = true};
    editor_.Reset();
    mode_ = FlowMode::Create;
    return {.redraw = true};
}

FlowEvent Flow::Finish()
{
    // The widget refuses to start the confirm step when the store is full (ShowMaxHeadsMessage).
    if (store_.Count() >= MAX_SAVED_ZOMBATARS) return {.limitReached = true};
    mode_ = FlowMode::Confirm;
    return {.redraw = true};
}

FlowEvent Flow::Save()
{
    if (store_.Count() >= MAX_SAVED_ZOMBATARS) {
        mode_ = FlowMode::Create;
        return {.redraw = true, .limitReached = true};
    }
    if (!editor_.SaveTo(store_)) return {.redraw = true, .saveFailed = true};
    // SaveDraft: the new head is the last one and the list opens on it; the draft starts again.
    current_ = store_.Count() - 1;
    editor_.Reset();
    mode_ = FlowMode::List;
    return {.redraw = true};
}

void Flow::ShowListHead(int index)
{
    if (const uint8_t* record = store_.Get(index)) editor_.LoadRecord(record);
}

}  // namespace zombatar
