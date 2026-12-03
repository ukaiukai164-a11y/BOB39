#pragma once
#include "buttons.hpp"
#include "display.hpp"

namespace p1h {
enum class Profile { ShortUI, Timer, Full };
enum class Format { Bip39, Legacy, Polyseed };
enum class Screen { Start, FormatList, Year, Month, DateConfirm, Dice, RollDice, Menu, Words,
                    Confirm1, Confirm2, Warning, Erase, Locked };
enum class Disposal { Boot, Restart, Cancel, Finish, Timeout, Fault };

// Owner's prototype settings, measured using the monotonic button clock.
struct UiTiming {
    static constexpr unsigned dice_cooldown_ms = 1000;
    static constexpr unsigned slide_ms = 180;
    static constexpr unsigned frame_ms = 16;
};

struct PageRange { int first{0}; int last{Frame::pages - 1}; };

struct WordPage { int first; int size; };
const char* format_name(Format format);
const char* dummy_word(int index);
int words_total(Format format);
WordPage word_page(Format format, int page_number);
int word_pages(Format format);
int word_line_capacity(int number);

// Public stand-in for the input boundary. It retains only the progress and
// the most recent display/undo information; it performs no entropy arithmetic.
struct DemoProgress {
    unsigned count{}, last{}, previous{};
    bool undoable{};
    void append(unsigned face);
    void undo();
};

class SessionController {
public:
    explicit SessionController(Profile profile) : profile_(profile) {}
    bool step(Action action, uint64_t now_ms);
    void display_fault();
    void lock();
    void erase_result(bool success);
    void draw(Frame& frame) const;
    Screen screen() const { return screen_; }
    int focus() const { return focus_; }
    bool animating() const { return slide_direction_ != 0; }
    PageRange changed_pages() const { return changed_pages_; }
    bool rearm_after_draw() const { return rearm_after_draw_; }
    static constexpr int carousel_page = 4, hint_last_page = 6;
    static constexpr int marker_page = carousel_page - 1;
    Format format() const { return format_; }
    unsigned goal() const;
    const DemoProgress& progress() const { return progress_; }
    int year() const { return year_; }
    int month() const { return month_; }
    Disposal disposal() const { return disposal_; }
private:
    void start_format(Format format);
    void go(Screen screen, int focus = 0);
    void erase(Disposal reason);
    void confirm(Disposal reason);
    void select(uint64_t now_ms);
    bool carousel_screen() const;
    void finish_transition();
    void draw_carousel(Frame& frame) const;
    int choices() const;
    Profile profile_;
    Screen screen_{Screen::Erase}, warned_screen_{}, confirm_origin_{};
    Format format_{};
    int focus_{}, confirm_focus_{}, year_{2026}, month_{12};
    DemoProgress progress_{};
    Disposal disposal_{Disposal::Boot};
    uint64_t last_press_{}, transition_start_{};
    int slide_direction_{};
    unsigned slide_elapsed_{};
    PageRange changed_pages_{};
    bool rearm_after_draw_{};
    bool armed_{}, invalid_month_{}, incomplete_{};
};
}
