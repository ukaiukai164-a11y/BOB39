#include "board.hpp"
#include "display_session.hpp"
#include "session_main.hpp"

int run_session(p1h::Profile profile) {
    board::init_inputs();
    board::PicoBus bus;
    p1h::Oled display(bus);
    p1h::ButtonDriver buttons(board::debounce_ms);
    p1h::SessionController session(profile);
    while (true) {
        const auto now = board::now_ms();
        const auto event = buttons.sample(board::down(), now);
        if (session.step(p1h::Navigation::action(event), now) ||
            session.screen() == p1h::Screen::Erase) {
            if (p1h::refresh_display(session, display))
                buttons.resume_after_guard(board::down(), board::now_ms());
            if (session.screen() == p1h::Screen::Locked) board::locked();
        }
        board::wait_ms(board::poll_ms);
    }
}
