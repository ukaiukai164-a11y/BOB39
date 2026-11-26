#include "scenario.hpp"

using namespace p1h;
namespace {
Run at(Screen target) {
    Run r(Profile::ShortUI);
    r.open();
    r.enter(); // first public face arms the timer
    if (target == Screen::Words) { r.enter(); r.enter(); r.enter(); }
    if (target == Screen::Menu || target == Screen::Confirm1 || target == Screen::Confirm2) {
        r.left(2); r.enter(); // MENU
        if (target != Screen::Menu) { r.right(); r.enter(); } // RESTART
        if (target == Screen::Confirm2) { r.right(); r.enter(); r.right(); } // YES highlighted
    }
    CHECK(r.session.screen() == target);
    return r;
}
void boundary(Screen screen, Action clear) {
    Run r = at(screen);
    const int focus = r.session.focus();
    const auto count = r.session.progress().count;
    const uint64_t start = r.last_press;
    r.session.step(Action::None,start+299999);
    CHECK(r.session.screen() == screen);
    r.session.step(Action::None,start+300000);
    CHECK(r.session.screen() == Screen::Warning);
    r.session.step(Action::None,start+329000);
    CHECK(r.session.screen() == Screen::Warning);
    r.session.step(clear,start+329999);
    CHECK(r.session.screen() == screen && r.session.focus() == focus);
    CHECK(r.session.progress().count == count);
    const auto wake = start+329999;
    r.session.step(Action::None,wake+299999);
    CHECK(r.session.screen() == screen);
    r.session.step(Action::None,wake+300000);
    CHECK(r.session.screen() == Screen::Warning);
    r.session.step(Action::Select,wake+330000);
    CHECK(r.session.screen() == Screen::Erase && r.session.disposal() == Disposal::Timeout);
    CHECK(r.session.progress().count == 0 && !r.session.progress().undoable);
}
void held_and_bounce() {
    Run r(Profile::Timer);
    ButtonDriver b(25);
    auto tick = [&](unsigned raw, uint64_t t) {
        r.session.step(Navigation::action(b.sample(raw,t)),t);
    };
    tick(0,0); tick(0,25); tick(2,100); tick(2,125);
    CHECK(r.session.screen() == Screen::Dice && r.session.progress().count == 1);
    tick(2,300125);
    CHECK(r.session.screen() == Screen::Warning);
    tick(0,300140); tick(2,300147); tick(0,300157); tick(0,300182);
    CHECK(r.session.screen() == Screen::Warning); // no release activity
    tick(4,300200); tick(4,300225);
    CHECK(r.session.screen() == Screen::Dice && r.session.focus() == 0);
    tick(4,630225); // skip over warning, still erase on absolute deadline
    CHECK(r.session.screen() == Screen::Erase);
}
}
int main() {
    constexpr Screen screens[]{Screen::Dice,Screen::Menu,Screen::Words,Screen::Confirm1,Screen::Confirm2};
    constexpr Action actions[]{Action::Previous,Action::Next,Action::Select};
    for (auto screen : screens)
        for (auto action : actions) boundary(screen,action);
    held_and_bounce();
    Run r(Profile::ShortUI);
    r.open();
    r.session.step(Action::None,99999999);
    CHECK(r.session.screen() == Screen::Dice); // no retained data yet
    r.session.step(Action::Select,100000000);
    r.session.step(Action::Select,100300000); // press exactly as warning becomes due
    CHECK(r.session.screen() == Screen::Dice && r.session.progress().count == 1);
    r.session.step(Action::Next,100599000); // normal navigation restarts timer
    r.session.step(Action::None,100600000);
    CHECK(r.session.screen() == Screen::Dice && r.session.focus() == 1);
}
