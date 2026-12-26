#pragma once

#include <Gfx.h>
#include <stdint.h>

// The picture that stays on the panel while the device sleeps.
namespace SleepScreen {

void draw(Gfx& g);

// Until when it stays right: seconds to just after midnight, when the countdown
// changes; 0 for a picture that doesn't change.
uint32_t validForS();

}  // namespace SleepScreen
