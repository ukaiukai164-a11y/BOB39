#pragma once
#include "buttons.hpp"
#include "display.hpp"

namespace p1h {
enum class Format { Bip39, Legacy, Polyseed };
enum class Screen { Start, FormatList, Year, Month, DateConfirm, Dice, RollDice, Menu, Words,
                    Confirm1, Confirm2, Warning, Erase, Locked };
enum class Disposal { Boot, Restart, Cancel, Finish, Timeout, Fault, Rejected, CoreError };

// Timing of the accepted P1-H interaction, using the monotonic button clock.
struct UiTiming {
    static constexpr unsigned dice_cooldown_ms = 1000;
    static constexpr unsigned slide_ms = 180;
    static constexpr unsigned frame_ms = 16;
};

struct PageRange { int first{0}; int last{Frame::pages - 1}; };

constexpr int word_area_rows = 4;
struct WordPage { int first; int size; };
const char* format_name(Format format);
int words_total(Format format);
int word_line_capacity(int number);

enum class Generation { Success, Reject, Error };

class SessionUi {
public:
    bool step(Action action, uint64_t now_ms);
    void draw(Frame& frame) const;
    Screen screen() const { return screen_; }
    int focus() const { return focus_; }
    bool animating() const { return slide_direction_ != 0; }
    PageRange changed_pages() const { return changed_pages_; }
    bool rearm_after_draw() const { return rearm_after_draw_; }
    static constexpr int carousel_page = 4, hint_last_page = 6;
    static constexpr int marker_page = carousel_page - 1;
    Format format() const { return format_; }
    virtual unsigned goal() const = 0;
    virtual unsigned count() const = 0;
    virtual unsigned last() const = 0;
    virtual bool can_undo() const = 0;
    int year() const { return year_; }
    int month() const { return month_; }
    Disposal disposal() const { return disposal_; }
protected:
    friend bool refresh_display(SessionUi&, Oled&);
    void display_fault();
    void lock();
    void erase_result(bool success);
    ~SessionUi() = default;
    virtual void on_start(uint64_t now_ms);
    virtual void initialize_input(Format format) = 0;
    virtual bool append(unsigned face) = 0;
    virtual bool undo() = 0;
    virtual void clear_data() = 0;
    virtual Generation generate() = 0;
    virtual const char* word_at(int index) const = 0;
    virtual void start_banner(Frame& frame) const = 0;
    virtual const char* count_label() const = 0;
    virtual const char* words_label() const = 0;
    void arm(uint64_t now_ms) { armed_ = true; last_press_ = now_ms; }
    void start_format(Format format);
    void go(Screen screen, int focus = 0);
private:
    int page_count() const;
    int page_size(int first) const;
    WordPage page(int number) const;
    void erase(Disposal reason);
    void confirm(Disposal reason);
    void select(uint64_t now_ms);
    bool carousel_screen() const;
    void finish_transition();
    void draw_carousel(Frame& frame) const;
    int choices() const;
    Screen screen_{Screen::Erase}, warned_screen_{}, confirm_origin_{};
    Format format_{};
    int focus_{}, confirm_focus_{}, year_{2026}, month_{12};
    Disposal disposal_{Disposal::Boot};
    uint64_t last_press_{}, transition_start_{};
    int slide_direction_{};
    unsigned slide_elapsed_{};
    PageRange changed_pages_{};
    bool rearm_after_draw_{};
    bool armed_{}, invalid_month_{}, incomplete_{};
};

// Services the zero-transfer gate and normal drawing. Returns true when buttons must rearm.
bool refresh_display(SessionUi& session, Oled& display);
}
