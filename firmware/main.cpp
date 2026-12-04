#include "app/controller.hpp"
#include "board.hpp"
#include "pico.h"

namespace {
// Static storage keeps the OLED frame and retained session off the MCU stack.
// The startup code initializes their storage before the first display gate.
board::PicoBus bus;
p1h::Oled display(bus);
bob39::app::Controller session;
volatile bool board_ready{};
}

// The SDK can panic before main or while an I2C operation is running. A
// second panic during the best-effort wipe must never re-enter that bus.
extern "C" [[noreturn]] void bob39_panic() {
    if (board_ready) {
        board_ready = false;
        session.emergency_stop(display);
        board::locked();
    }
    for (;;) tight_loop_contents();
}
int main() {
    board::init_inputs();
    board_ready = true;
    p1h::ButtonDriver buttons(board::debounce_ms);
    while (true) {
        const auto now = board::now_ms();
        const auto action = p1h::Navigation::action(buttons.sample(board::down(), now));
        if (session.step(action, now) || session.screen() == p1h::Screen::Erase) {
            if (p1h::refresh_display(session, display))
                buttons.resume_after_guard(board::down(), board::now_ms());
            if (session.screen() == p1h::Screen::Locked) board::locked();
        }
        board::wait_ms(board::poll_ms);
    }
}
