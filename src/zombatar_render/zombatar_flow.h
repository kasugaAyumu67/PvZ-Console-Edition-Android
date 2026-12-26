// The three screens of the Zombatar and the moves between them: the list of the player's saved heads (List), the
// editor (Create) and the name-and-confirm step (Confirm). It follows ZombatarWidget's states (PvZ-Portable,
// LGPL-3.0-or-later, see NOTICE.md) without the widget or its slide animations: a change of state happens at once.
// The caller draws the mode, shows the dialogs asked for in FlowEvent and keeps the screen in the game's menu.
#pragma once

#include "zombatar_screen.h"

namespace zombatar {

enum class FlowMode { List, Create, Confirm };

// What the caller must do after a touch, a key or a dialog answer.
struct FlowEvent {
    bool redraw = false;        // the screen must be drawn again
    bool exit = false;          // leave the Zombatar and return to the game's menu (ZombatarWidget::BackToSelector)
    bool askDelete = false;     // ask "Delete this Zombatar?" and call ConfirmDelete() with the answer
    bool limitReached = false;  // MAX_ZOMBATAR_HEADS saved: show the widget's "Zombatar Limit Reached" message
    bool saveFailed = false;    // the store is full or its file cannot be written
};

class Flow {
public:
    Flow(Store& store, const ScreenSizes& sizes);

    // Opens the screen: the list when there are saved heads, otherwise an empty editor (ZombatarWidget::Open).
    void Open();

    FlowMode Mode() const { return mode_; }
    // Index of the head shown in the list; the last saved head after a save.
    int Current() const { return current_; }
    const ScreenController& Editor() const { return editor_; }
    const Store& Records() const { return store_; }

    // A touch in the screen's coordinates. The buttons of the current mode are tested before the editor's grid.
    FlowEvent Touch(int x, int y);

    // Escape or the gamepad's back button: leaves Confirm for Create, otherwise leaves the Zombatar.
    FlowEvent Cancel();

    // The answer to askDelete: true removes the head shown in the list.
    FlowEvent ConfirmDelete();

private:
    FlowEvent GoBack();
    FlowEvent ViewList();
    FlowEvent NewHead();
    FlowEvent Finish();
    FlowEvent Save();
    void ShowListHead(int index);

    Store& store_;
    ScreenController editor_;
    FlowMode mode_ = FlowMode::Create;
    int current_ = 0;
};

}  // namespace zombatar
