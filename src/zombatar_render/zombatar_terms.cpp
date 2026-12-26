#include "zombatar_terms.h"

#include <fstream>

namespace zombatar {

Terms::Terms(std::filesystem::path flagFile) : flagFile_(std::move(flagFile))
{
    std::ifstream in(flagFile_);
    accepted_ = in && in.get() == '1';
}

void Terms::SetChecked(bool checked)
{
    checked_ = checked;
    if (checked) flashArrow_ = false;  // ticking the box stops the arrow (CheckboxChecked)
}

Terms::Result Terms::Accept()
{
    if (!checked_) {
        flashArrow_ = true;  // the arrow flashes (ZombatarTOS_Accept with the box unticked)
        return Result::Stay;
    }
    accepted_ = true;
    std::ofstream out(flagFile_, std::ios::trunc);
    out << '1';
    return out ? Result::Accepted : Result::Stay;
}

}  // namespace zombatar
