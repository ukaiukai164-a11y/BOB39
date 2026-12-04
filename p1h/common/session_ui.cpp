#include "session_ui.hpp"
#include <cstring>

namespace p1h {
int word_line_capacity(int number) {
    return Frame::columns - (number < 10 ? 3 : 4);
}
const char* format_name(Format format) {
    constexpr const char* names[]{"BIP-39", "MONERO LEGACY", "MONERO POLYSEED"};
    return names[static_cast<int>(format)];
}
int words_total(Format format) {
    constexpr int totals[]{24, 25, 16};
    return totals[static_cast<int>(format)];
}

int SessionUi::page_size(int first) const {
    if (first + 1 == words_total(format_)) return 1;
    auto height = [&](int index) {
        const int width = word_line_capacity(index + 1);
        return (static_cast<int>(std::strlen(word_at(index))) + width - 1) / width;
    };
    // Rows 2 through 6, including a blank separator between words.
    return height(first) + 1 + height(first + 1) <= 5 ? 2 : 1;
}
WordPage SessionUi::page(int number) const {
    const int total = words_total(format_);
    for (int first = 0; first < total;) {
        const int size = page_size(first);
        if (number-- == 0) return {first, size};
        first += size;
    }
    return {total, 0};
}
int SessionUi::page_count() const {
    int pages = 0;
    for (int first = 0; first < words_total(format_); first += page_size(first)) ++pages;
    return pages;
}
void SessionUi::on_start(uint64_t) { go(Screen::FormatList); }
void SessionUi::go(Screen screen, int focus) {
    screen_ = screen;
    focus_ = focus;
    invalid_month_ = false;
    incomplete_ = false;
    slide_direction_ = 0;
    slide_elapsed_ = 0;
    transition_start_ = 0;
}
void SessionUi::start_format(Format format) {
    initialize_input(format);
    format_ = format;
    year_ = 2026;
    month_ = 12;
    if (format == Format::Polyseed) go(Screen::Year, year_ - 2021);
    else go(Screen::Dice);
}
void SessionUi::erase(Disposal reason) {
    clear_data();
    armed_ = false;
    last_press_ = 0;
    confirm_focus_ = 0;
    confirm_origin_ = warned_screen_ = Screen::Start;
    year_ = month_ = 0;
    if (reason != Disposal::Restart) format_ = Format::Bip39;
    disposal_ = reason;
    go(Screen::Erase);
}
void SessionUi::display_fault() { erase(Disposal::Fault); }
void SessionUi::lock() {
    erase(Disposal::Fault);
    go(Screen::Locked);
}
void SessionUi::erase_result(bool success) {
    if (screen_ != Screen::Erase) return;
    if (!success) {
        lock();
    } else if (disposal_ == Disposal::Restart) {
        start_format(format_);
    } else {
        go(Screen::Start);
    }
}
void SessionUi::confirm(Disposal reason) {
    confirm_origin_ = screen_;
    confirm_focus_ = focus_;
    disposal_ = reason;
    go(Screen::Confirm1);
}
int SessionUi::choices() const {
    switch (screen_) {
    case Screen::FormatList: return 4;
    case Screen::Year: return 88; // 2021..2107 and BACK
    case Screen::Month: return 13; // 1..12 and UNDO
    case Screen::Dice: return 9;   // 1..6, UNDO, MENU, SHOW
    case Screen::Menu: return 3;   // BACK, RESTART, CANCEL
    case Screen::Words: return page_count() + 1; // FINISH after final page
    case Screen::DateConfirm:
    case Screen::Confirm1:
    case Screen::Confirm2: return 2;
    default: return 1;
    }
}
bool SessionUi::carousel_screen() const {
    return screen_ == Screen::FormatList || screen_ == Screen::Dice || screen_ == Screen::Menu ||
           screen_ == Screen::Year || screen_ == Screen::Month;
}

void SessionUi::finish_transition() {
    if (screen_ == Screen::RollDice)
        go(Screen::Dice, count() == goal() ? 8 : focus_);
    else if (animating()) {
        const Action direction = slide_direction_ > 0 ? Action::Next : Action::Previous;
        go(screen_, Navigation::move(focus_, direction, choices()));
    }
    rearm_after_draw_ = true;
}

bool SessionUi::step(Action action, uint64_t now_ms) {
    changed_pages_ = {};
    rearm_after_draw_ = false;
    if (screen_ == Screen::Erase || screen_ == Screen::Locked) return false;
    const uint64_t idle = now_ms - last_press_;
    if (armed_ && idle >= 330000) {
        erase(Disposal::Timeout);
        return true;
    }
    bool new_warning = false;
    if (armed_ && idle >= 300000 && screen_ != Screen::Warning) {
        // A late clock tick can skip the whole transition.
        if (screen_ == Screen::RollDice || animating()) finish_transition();
        warned_screen_ = screen_;
        screen_ = Screen::Warning;
        new_warning = true;
    }
    if (screen_ == Screen::Warning) {
        if (action == Action::None) return new_warning;
        last_press_ = now_ms;
        screen_ = warned_screen_;
        return true;
    }

    if (screen_ == Screen::RollDice || animating()) {
        const uint64_t elapsed = now_ms - transition_start_;
        const unsigned duration = animating() ? UiTiming::slide_ms : UiTiming::dice_cooldown_ms;
        if (elapsed >= duration) {
            const bool landing = animating();
            finish_transition();
            if (landing) changed_pages_ = {marker_page, hint_last_page};
            return true;
        }
        if (animating() && elapsed >= slide_elapsed_ + UiTiming::frame_ms) {
            slide_elapsed_ = static_cast<unsigned>(elapsed);
            changed_pages_ = {marker_page, carousel_page};
            return true;
        }
        return false;
    }

    if (action == Action::None) return false;
    if (armed_) last_press_ = now_ms;
    if (action == Action::Select) select(now_ms);
    else {
        invalid_month_ = incomplete_ = false;
        if (carousel_screen()) {
            // Hints on pages 5 and 6 can change when moving off an invalid
            // month or an unavailable action. The header and footer stay put.
            changed_pages_ = {marker_page, hint_last_page};
            slide_direction_ = action == Action::Next ? 1 : -1;
            transition_start_ = now_ms;
            slide_elapsed_ = 0;
        } else focus_ = Navigation::move(focus_, action, choices());
    }
    return true;
}
void SessionUi::select(uint64_t now_ms) {
    switch (screen_) {
    case Screen::Start:
        on_start(now_ms);
        break;
    case Screen::FormatList:
        if (focus_ == 3) go(Screen::Start);
        else start_format(static_cast<Format>(focus_));
        break;
    case Screen::Year:
        if (focus_ == 87) go(Screen::FormatList, 2);
        else {
            year_ = 2021 + focus_;
            go(Screen::Month, month_ - 1);
        }
        break;
    case Screen::Month:
        if (focus_ == 12) go(Screen::Year, year_ - 2021);
        else if ((year_ == 2021 && focus_ < 10) || (year_ == 2107 && focus_ > 2))
            invalid_month_ = true;
        else {
            month_ = 1 + focus_;
            go(Screen::DateConfirm);
        }
        break;
    case Screen::DateConfirm:
        if (focus_ == 1) go(Screen::Month, month_ - 1);
        else go(Screen::Dice);
        break;
    case Screen::Dice:
        incomplete_ = false;
        if (focus_ < 6 && count() < goal()) {
            if (!append(static_cast<unsigned>(focus_ + 1))) {
                erase(Disposal::CoreError);
                break;
            }
            arm(now_ms);
            go(Screen::RollDice, focus_);
            transition_start_ = now_ms;
        } else if (focus_ == 6) {
            if (can_undo() && !undo()) erase(Disposal::CoreError);
        } else if (focus_ == 7) go(Screen::Menu);
        else if (focus_ == 8) {
            if (count() != goal()) {
                incomplete_ = true;
                break;
            }
            switch (generate()) {
            case Generation::Success: go(Screen::Words); break;
            case Generation::Reject: erase(Disposal::Rejected); break;
            case Generation::Error: erase(Disposal::CoreError); break;
            }
        }
        break;
    case Screen::Menu:
        if (focus_ == 0) go(Screen::Dice, 7);
        else confirm(focus_ == 1 ? Disposal::Restart : Disposal::Cancel);
        break;
    case Screen::Words:
        if (focus_ == page_count()) confirm(Disposal::Finish);
        break;
    case Screen::Confirm1:
    case Screen::Confirm2:
        if (!focus_) go(confirm_origin_, confirm_focus_);
        else if (screen_ == Screen::Confirm1) go(Screen::Confirm2);
        else erase(disposal_);
        break;
    default: break;
    }
}
bool refresh_display(SessionUi& session, Oled& display) {
    if (session.screen() == Screen::Locked) return true;
    const bool gate = session.screen() == Screen::Erase;
    if (gate) {
        session.erase_result(display.erase());
        if (session.screen() == Screen::Locked) return true;
    }
    session.draw(display.frame);
    const auto pages = gate ? PageRange{} : session.changed_pages();
    if (display.present(pages.first, pages.last)) {
        // The synchronous transfer no longer uses the source. Even a partial
        // refresh starts by redrawing the whole frame on the next call.
        const auto screen = session.screen();
        if (screen == Screen::Dice || screen == Screen::RollDice || screen == Screen::Words)
            display.frame.clear();
        return gate || session.rearm_after_draw();
    }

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
