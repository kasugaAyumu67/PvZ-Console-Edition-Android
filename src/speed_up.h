#pragma once

namespace pvz::speed {

/** 0 = 1.0x, 1 = 1.5x, 2 = 2.0x, 3 = 2.5x. Set from the touch screen; the board runs faster only in a level. */
void SetLevel(int level);

/** True while a level is on screen (menus and the rest answer false). Used to show the speed button. */
bool IsPlaying();

}  // namespace pvz::speed
