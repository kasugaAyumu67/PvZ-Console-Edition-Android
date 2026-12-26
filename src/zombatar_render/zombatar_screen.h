// The creation screen as a controller: a touch goes through HitTest, changes the Draft and says whether the screen
// must be drawn again. Saving puts the draft in the player's store. No widgets are used, so the same code can be
// driven by the Android screen, by the buttons and gamepad (they produce the same touches) and by the tests.
#pragma once

#include "zombatar_draft.h"
#include "zombatar_layout.h"
#include "zombatar/zombatar_store.h"

namespace zombatar {

class ScreenController {
public:
    explicit ScreenController(const ScreenSizes& sizes);

    const ScreenState& State() const { return state_; }
    const Draft& CurrentDraft() const { return draft_; }

    // Applies a touch. True when something changed and the screen must be drawn again.
    bool Touch(int x, int y);

    // Writes the draft as a new record of the store. False when the store is full or the file cannot be written.
    bool SaveTo(Store& store);

    // Loads an existing record (for example one picked from the list) as the draft.
    void LoadRecord(const uint8_t* record);

    // ResetDraft and the first page: an empty draft, as "New" and "Back" leave it.
    void Reset();

private:
    void Refresh();          // recomputes the page flags from the draft
    bool Apply(Action a);

    ScreenSizes sizes_;
    Draft draft_;
    ScreenState state_;
};

}  // namespace zombatar
