#include "session.hpp"
#include <charconv>
#include <cstring>
#include <initializer_list>

namespace p1h {
namespace {
int draw_word(Frame& frame, int row, int number, const char* word) {
    const int capacity = word_line_capacity(number);
    const char* indent = number < 10 ? "   " : "    ";
    size_t remaining = std::strlen(word);
    bool first_line = true;
    while (remaining) {
        auto line = frame.line(row++);
        if (first_line) line.number(number).text(". ");
        else line.text(indent);
        const size_t take = remaining > static_cast<size_t>(capacity) ? capacity : remaining;
        line.text(word, take);
        remaining -= take;
        word += take;
        first_line = false;
    }
    return row;
}

const char* label(Screen screen, int index, char (&digits)[6]) {
    switch (screen) {
    case Screen::FormatList: return index == 3 ? "BACK" : format_name(static_cast<Format>(index));
    case Screen::Menu: {
        constexpr const char* items[]{"BACK", "RESTART", "CANCEL"};
        return items[index];
    }
    case Screen::Dice: {
        constexpr const char* items[]{"1", "2", "3", "4", "5", "6", "UNDO", "MENU", "SHOW"};
        return items[index];
    }
    case Screen::Year:
        if (index == 87) return "BACK";
        index += 2021;
        break;
    case Screen::Month:
        if (index == 12) return "UNDO";
        ++index;
        break;
    default: return "";
    }
    *std::to_chars(digits, digits+5, index).ptr = 0;
    return digits;
}

int half_width(const char* item) {
    return static_cast<int>(std::strlen(item)) * Frame::glyph_pitch / 2;
}

void draw_pair(Frame& frame, int page, int focus, int left, const char* first,
               int right, const char* second) {
    if (focus == 0) {
        frame.text_at(page, right - half_width(second), second);
        frame.selected_label(page, left, first);
    } else {
        frame.text_at(page, left - half_width(first), first);
        frame.selected_label(page, right, second);
    }
}

// Leave a visible gap between long labels and space short labels evenly.
int spacing(int half_a, int half_b) {
    const int natural = half_a + half_b + 8;
    return natural < 48 ? 48 : natural;
}
}

void SessionController::draw_carousel(Frame& frame) const {
    char digits[6];
    const int count = choices();
    const int center_half = half_width(label(screen_, focus_, digits));
    int center = Frame::width / 2;
    if (animating()) {
        const Action action = slide_direction_ > 0 ? Action::Next : Action::Previous;
        const int next = Navigation::move(focus_, action, count);
        const int distance = spacing(center_half, half_width(label(screen_, next, digits)));
        constexpr int duration = UiTiming::slide_ms;
        const int remaining = duration - static_cast<int>(slide_elapsed_);
        const int moved = distance * (duration * duration - remaining * remaining) /
                          (duration * duration);
        center -= slide_direction_ * moved;
    }
    // Render only visible neighbors, including the entering item around wrap.
    for (int direction : {-1, 1}) {
        int index = focus_;
        int x = center;
        int previous_half = center_half;
        const Action action = direction < 0 ? Action::Previous : Action::Next;
        for (;;) {
            index = Navigation::move(index, action, count);
            const char* item = label(screen_, index, digits);
            const int half = half_width(item);
            x += direction * spacing(previous_half, half);
            if ((direction < 0 && x + half <= 0) || (direction > 0 && x - half >= Frame::width))
                break;
            frame.text_at(carousel_page, x - half, item);
            previous_half = half;
        }
    }
    frame.selected_label(carousel_page, center, label(screen_, focus_, digits));
}
void SessionController::draw(Frame& f) const {
    f.clear();
    if (carousel_screen()) draw_carousel(f);
    switch (screen_) {
    case Screen::Start:
        f.line(0).text(profile_ == Profile::ShortUI ? "H5 NAVIGATION" :
                       profile_ == Profile::Timer ? "H6 TIMER" : "H8 DEMO");
        f.line(2).text("PUBLIC DUMMY ONLY");
        if (disposal_ == Disposal::Fault) f.line(4).text("I2C FAULT / CLEARED");
        else if (disposal_ == Disposal::Timeout) f.line(4).text("TIMEOUT / CLEARED");
        else if (disposal_ != Disposal::Boot) f.line(4).text("SESSION CLEARED");
        f.line(6).text(profile_ == Profile::Timer ? "ENTER TO ARM" : "ENTER TO START");
        return;
    case Screen::FormatList:
        f.line(0).text("SELECT FORMAT");
        break;
    case Screen::Year:
        f.line(0).text("POLYSEED YEAR");
        break;
    case Screen::Month:
        f.line(0).text("POLYSEED MONTH");
        f.line(1).text("YEAR ").number(year_);
        if (invalid_month_) f.line(5).text("OUT OF RANGE");
        break;
    case Screen::DateConfirm:
        f.line(0).text("CHECK CREATION MONTH");
        f.line(1).number(year_).text("-").number(month_);
        f.line(3).text("MANUAL / NO CLOCK");
        f.line(4).text("USE ACTUAL OR EARLIER");
        draw_pair(f, 6, focus_, 18, "OK", 82, "UNDO TO MONTH");
        return;
    case Screen::Dice:
    case Screen::RollDice:
        f.line(0).text(format_name(format_));
        f.line(1).text("DUMMY ").number(progress_.count).text("/").number(goal());
        if (progress_.last) f.line(2).text("LAST ").number(progress_.last);
        else f.line(2).text("LAST -");
        if (screen_ == Screen::RollDice) {
            f.text_at(4, 37, "ROLL DICE");
            return;
        }
        if (incomplete_) f.line(6).text("ENTER MORE FACES");
        else if (focus_ == 6 && !progress_.undoable) f.line(6).text("NO UNDO AVAILABLE");
        else if (progress_.count == goal()) f.line(6).text("SELECT SHOW");
        break;
    case Screen::Menu:
        f.line(0).text("DICE MENU");
        break;
    case Screen::Words: {
        f.line(0).text(format_name(format_));
        f.line(1).number(words_total(format_)).text(" DUMMY WORDS");
        const WordPage page = word_page(format_, focus_);
        if (!page.size) {
            f.selected_label(4, Frame::width / 2, "FINISH");
            f.line(6).text("ENTER TO CONFIRM");
        } else {
            int row = 2;
            for (int i = 0; i < page.size; ++i) {
                const int index = page.first + i;
                row = draw_word(f, row, index+1, dummy_word(index)) + 1;
            }
        }
        f.line(7).text("L/R PAGE OR FINISH");
        return;
    }
    case Screen::Confirm1:
    case Screen::Confirm2:
        f.line(0).text(screen_ == Screen::Confirm1 ? "ERASE SEED?" : "CONFIRM ERASE");
        f.line(1).text(disposal_ == Disposal::Restart ? "RESTART" :
                       disposal_ == Disposal::Cancel ? "CANCEL" : "FINISH");
        f.line(2).text("CONFIRM ").number(screen_ == Screen::Confirm1 ? 1 : 2).text("/2");
        draw_pair(f, 4, focus_, 32, "NO", 96, "YES");
        break;
    case Screen::Warning:
        f.line(0).text("INACTIVITY WARNING");
        f.line(2).text("ERASE AT 330 SECONDS");
        f.line(4).text("PRESS ANY KEY");
        f.line(5).text("TO RESUME");
        return;
    case Screen::Erase:
    case Screen::Locked: return;
    }
    f.line(7).text("L/R MOVE ENTER PICK");
}
}
