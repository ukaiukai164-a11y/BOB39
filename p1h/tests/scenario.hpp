#pragma once
#include "session.hpp"
#include "check.hpp"

struct Run {
    explicit Run(p1h::Profile profile) : session(profile) {
        CHECK(session.screen() == p1h::Screen::Erase);
        session.erase_result(true);
    }
    void key(p1h::Key k) {
        last_press = ++now;
        session.step(p1h::Navigation::action({p1h::Edge::Press,k}), now);
        // Scenario steps represent separate button presses after a settled screen.
        if (session.animating()) now += p1h::UiTiming::slide_ms;
        else if (session.screen() == p1h::Screen::RollDice) now += p1h::UiTiming::dice_cooldown_ms;
        else return;
        session.step(p1h::Action::None, now);
    }
    void enter() { key(p1h::Key::Enter); }
    void right(int n = 1) { while (n-- > 0) key(p1h::Key::Right); }
    void left(int n = 1) { while (n-- > 0) key(p1h::Key::Left); }
    void open(int format = 0) {
        enter();
        CHECK(session.screen() == p1h::Screen::FormatList);
        right(format);
        enter();
        if (format == 2) {
            CHECK(session.screen() == p1h::Screen::Year);
            enter(); enter(); enter();
        }
        CHECK(session.screen() == p1h::Screen::Dice);
    }
    p1h::SessionController session;
    uint64_t now{17}, last_press{};
};
