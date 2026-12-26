#include "zombatar_screen.h"

#include <algorithm>

namespace zombatar {

ScreenController::ScreenController(const ScreenSizes& sizes) : sizes_(sizes)
{
    Refresh();
}

void ScreenController::Refresh()
{
    state_.pageAllowsNone = Draft::PageAllowsNone(state_.page);
    state_.pageAllowsColors = draft_.PageAllowsColors(state_.page);
    state_.colorCount = state_.page == ZOMBATAR_PAGE_SKIN ? kSkinColorCount : kPartColorCount;
    const int items = kItemsPerPage[state_.page];
    // One sub-page per 17 cells (16 items and the "none" cell) for pages with more than 16 items.
    state_.maxSubPages = std::max(1, (items + 16) / 17);
    state_.subPage = std::clamp(state_.subPage, 0, state_.maxSubPages - 1);
}

bool ScreenController::Apply(Action a)
{
    switch (a.kind) {
    case ActionKind::None:
        return false;
    case ActionKind::Page:
        state_.page = static_cast<ZombatarPage>(a.value);
        state_.subPage = 0;
        break;
    case ActionKind::Part:
        draft_.SelectPart(state_.page, a.value);
        break;
    case ActionKind::ClearPart:
        draft_.ClearPart(state_.page);
        break;
    case ActionKind::Color:
        if (!draft_.SelectColor(state_.page, a.value)) return false;
        break;
    case ActionKind::NextSubPage:
        if (state_.subPage + 1 >= state_.maxSubPages) return false;
        ++state_.subPage;
        break;
    case ActionKind::PrevSubPage:
        if (state_.subPage == 0) return false;
        --state_.subPage;
        break;
    }
    Refresh();
    return true;
}

bool ScreenController::Touch(int x, int y)
{
    return Apply(HitTest(x, y, state_, sizes_));
}

bool ScreenController::SaveTo(Store& store)
{
    uint8_t record[kRecordSize];
    draft_.Encode(record);
    return store.Add(record) && store.Save();
}

void ScreenController::LoadRecord(const uint8_t* record)
{
    draft_.Decode(record);
    state_.page = ZOMBATAR_PAGE_SKIN;
    state_.subPage = 0;
    Refresh();
}

void ScreenController::Reset()
{
    draft_.Reset();
    state_.page = ZOMBATAR_PAGE_SKIN;
    state_.subPage = 0;
    Refresh();
}

}  // namespace zombatar
