#include "session.hpp"
#include <cstring>

namespace p1h {
namespace {
constexpr unsigned counts[]{102, 99, 60};
constexpr int totals[]{24, 25, 16};
// Public, deliberately non-mnemonic fixtures for single and wrapped entries.
constexpr const char* words[]{
    "MOCK-ALFA", "MOCK-BRAVO", "MOCK-INTERCONTINENTAL", "MOCK-DELTA",
    "MOCK-ECHO", "MOCK-FOXTROT", "MOCK-GOLF", "MOCK-HOTEL",
    "MOCK-EXTREMELY-LONG-DISPLAY-FIXTURE-WITH-FOUR-CONTINUATION-LINES", "MOCK-JULIET", "MOCK-KILO", "MOCK-LIMA",
    "MOCK-MIKE", "MOCK-NOVEMBER", "MOCK-OSCAR", "MOCK-PAPA",
    "MOCK-QUEBEC", "MOCK-ROMEO", "MOCK-SIERRA", "MOCK-TANGO",
    "MOCK-UNIFORM", "MOCK-VICTOR", "MOCK-WHISKEY", "MOCK-XRAY", "MOCK-YANKEE"
};
constexpr int word_rows = 5; // OLED rows 2 through 6, including separation
constexpr int capacity(int number) {
    return Frame::columns - (number < 10 ? 3 : 4); // "N. " or "NN. "
}
constexpr bool words_fit() {
    int number = 0;
    for (const char* word : words) {
        int length = 0;
        while (word[length]) ++length;
        if (length == 0 || length > word_rows * capacity(++number)) return false;
    }
    return true;
}
static_assert(words_fit(), "Every public fixture must fit in the word area");
int word_height(int index) {
    const int width = capacity(index + 1);
    return (static_cast<int>(std::strlen(words[index])) + width - 1) / width;
}
int page_size(int first, int total) {
    if (first + 1 == total) return 1;
    return word_height(first) + 1 + word_height(first+1) <= word_rows ? 2 : 1;
}
}
int word_line_capacity(int number) { return capacity(number); }
const char* format_name(Format format) {
    constexpr const char* names[]{"BIP-39", "MONERO LEGACY", "MONERO POLYSEED"};
    return names[static_cast<int>(format)];
}
int words_total(Format format) { return totals[static_cast<int>(format)]; }
const char* dummy_word(int index) { return words[index]; }
WordPage word_page(Format format, int page_number) {
    const int total = words_total(format);
    for (int first = 0; first < total;) {
        const int size = page_size(first, total);
        if (page_number-- == 0) return {first, size};
        first += size;
    }
    return {total, 0};
}
int word_pages(Format format) {
    const int total = words_total(format);
    int pages = 0;
    for (int first = 0; first < total; first += page_size(first, total)) ++pages;
    return pages;
}
void DemoProgress::append(unsigned face) {
    previous = last;
    last = face;
    ++count;
    undoable = true;
}
void DemoProgress::undo() {
    if (!undoable) return;
    --count;
    last = previous;
    previous = 0;
    undoable = false;
}
unsigned SessionController::goal() const {
    return profile_ == Profile::ShortUI ? 3 : counts[static_cast<int>(format_)];
}
void SessionController::go(Screen screen, int focus) {
    screen_ = screen;
    focus_ = focus;
    invalid_month_ = false;
    incomplete_ = false;
    slide_direction_ = 0;
    slide_elapsed_ = 0;
    transition_start_ = 0;
}
void SessionController::start_format(Format format) {
    format_ = format;
    year_ = 2026;
    month_ = 12;
    if (format == Format::Polyseed) go(Screen::Year, year_ - 2021);
    else go(Screen::Dice);
}
void SessionController::erase(Disposal reason) {
    clear_bytes(&progress_, sizeof(progress_));
    armed_ = false;
    last_press_ = 0;
    confirm_focus_ = 0;
    confirm_origin_ = warned_screen_ = Screen::Start;
    year_ = month_ = 0;
    if (reason != Disposal::Restart) format_ = Format::Bip39;
    disposal_ = reason;
    go(Screen::Erase);
}
void SessionController::display_fault() { erase(Disposal::Fault); }
void SessionController::lock() {
    erase(Disposal::Fault);
    go(Screen::Locked);
}
void SessionController::erase_result(bool success) {
    if (screen_ != Screen::Erase) return;
    if (!success) {
        lock();
    } else if (disposal_ == Disposal::Restart) {
        start_format(format_);
    } else {
        go(Screen::Start);
    }
}
void SessionController::confirm(Disposal reason) {
    confirm_origin_ = screen_;
    confirm_focus_ = focus_;
    disposal_ = reason;
    go(Screen::Confirm1);
}
int SessionController::choices() const {
    switch (screen_) {
    case Screen::FormatList: return 4;
    case Screen::Year: return 88; // 2021..2107 and BACK
    case Screen::Month: return 13; // 1..12 and UNDO
    case Screen::Dice: return 9;   // 1..6, UNDO, MENU, SHOW
    case Screen::Menu: return 3;   // BACK, RESTART, CANCEL
    case Screen::Words: return word_pages(format_) + 1; // FINISH after final page
    case Screen::DateConfirm:
    case Screen::Confirm1:
    case Screen::Confirm2: return 2;
    default: return 1;
    }
}
bool SessionController::carousel_screen() const {
    return screen_ == Screen::FormatList || screen_ == Screen::Dice || screen_ == Screen::Menu ||
           screen_ == Screen::Year || screen_ == Screen::Month;
}

void SessionController::finish_transition() {
    if (screen_ == Screen::RollDice)
        go(Screen::Dice, progress_.count == goal() ? 8 : focus_);
    else if (animating()) {
        const Action direction = slide_direction_ > 0 ? Action::Next : Action::Previous;
        go(screen_, Navigation::move(focus_, direction, choices()));
    }
    rearm_after_draw_ = true;
}

bool SessionController::step(Action action, uint64_t now_ms) {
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
            if (landing) changed_pages_ = {carousel_page, hint_last_page};
            return true;
        }
        if (animating() && elapsed >= slide_elapsed_ + UiTiming::frame_ms) {
            slide_elapsed_ = static_cast<unsigned>(elapsed);
            changed_pages_ = {carousel_page, carousel_page};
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
            changed_pages_ = {carousel_page, hint_last_page};
            slide_direction_ = action == Action::Next ? 1 : -1;
            transition_start_ = now_ms;
            slide_elapsed_ = 0;
        } else focus_ = Navigation::move(focus_, action, choices());
    }
    return true;
}
void SessionController::select(uint64_t now_ms) {
    switch (screen_) {
    case Screen::Start:
        if (profile_ == Profile::Timer) {
            start_format(Format::Bip39);
            // Diagnostic fixture representing an already active session.
            progress_.append(1);
            armed_ = true;
            last_press_ = now_ms;
        } else go(Screen::FormatList);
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
        if (focus_ < 6 && progress_.count < goal()) {
            progress_.append(static_cast<unsigned>(focus_ + 1));
            armed_ = true;
            last_press_ = now_ms;
            go(Screen::RollDice, focus_);
            transition_start_ = now_ms;
        } else if (focus_ == 6) progress_.undo();
        else if (focus_ == 7) go(Screen::Menu);
        else if (focus_ == 8) {
            if (progress_.count == goal()) go(Screen::Words);
            else incomplete_ = true;
        }
        break;
    case Screen::Menu:
        if (focus_ == 0) go(Screen::Dice, 7);
        else confirm(focus_ == 1 ? Disposal::Restart : Disposal::Cancel);
        break;
    case Screen::Words:
        if (focus_ == word_pages(format_)) confirm(Disposal::Finish);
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
}
