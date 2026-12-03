#include "display_session.hpp"

namespace p1h {
bool refresh_display(SessionController& session, Oled& display) {
    if (session.screen() == Screen::Locked) return true;
    const bool gate = session.screen() == Screen::Erase;
    if (gate) {
        session.erase_result(display.erase());
        if (session.screen() == Screen::Locked) return true;
    }
    session.draw(display.frame);
    const auto pages = gate ? PageRange{} : session.changed_pages();
    if (display.present(pages.first, pages.last)) return gate || session.rearm_after_draw();

    // Drop the old session before any bus recovery. Attempt one public start
    // screen after a successful wipe. A fault unique to nonzero pixel data
    // must not generate an endless wipe/redraw loop.
    session.display_fault();
    session.erase_result(display.erase());
    if (session.screen() != Screen::Locked) {
        session.draw(display.frame);
        if (!display.present()) {
            session.display_fault();
            display.erase();
            session.lock();
        }
    }
    return true;
}
}
