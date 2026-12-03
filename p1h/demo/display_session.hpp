#pragma once
#include "session.hpp"

namespace p1h {
// Services an initial/terminal erase gate or draws the current screen.
// Returns true if input must be re-armed after a gate or communication fault.
bool refresh_display(SessionController& session, Oled& display);
}
