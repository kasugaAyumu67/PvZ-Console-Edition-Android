// The terms of use of the Zombatar (ZombatarTOS): the player must tick the box before "accept" works. Accepting is kept
// per player (in the PlayerInfo of the widget; here a small flag file next to the store). Rules from ZombatarTOS.cpp.
#pragma once

#include <filesystem>

namespace zombatar {

class Terms {
public:
    enum class Result { Stay, Accepted, Back };

    explicit Terms(std::filesystem::path flagFile);

    bool Accepted() const { return accepted_; }
    bool Checked() const { return checked_; }
    bool ArrowFlashing() const { return flashArrow_; }

    void SetChecked(bool checked);

    // "Accept": with the box unticked the arrow flashes and nothing else happens; otherwise the acceptance is saved.
    Result Accept();

    // "Back": leaves without accepting.
    Result Back() const { return Result::Back; }

private:
    std::filesystem::path flagFile_;
    bool accepted_ = false;
    bool checked_ = false;
    bool flashArrow_ = false;
};

}  // namespace zombatar
