#include "app/controller.hpp"
#include "p1h/tests/check.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

namespace {
using bob39::app::Controller;
using p1h::Action;
using p1h::Disposal;
using p1h::Frame;
using p1h::Screen;

// Retains pixels across controller resets. A successful display-on command
// requires the complete zeroed 128x64 transfer in the preceding transaction series.
class Panel final : public p1h::DisplayBus {
public:
    void reset() override { ++resets; }
    bool write(std::uint8_t address, const std::uint8_t* data, size_t size) override {
        if (address != 0x3c || disconnected) return false;
        if (data[0] == 0x40) {
            CHECK(size == 129 && page_ >= 0 && page_ <= last_);
            if (fail_word_row && page_ == 3) {
                // A failed write has already changed the number on the two-word page.
                CHECK(!std::equal(data + 1, data + 14, pixels.begin() + page_ * 128));
                std::copy_n(data + 1, 13, pixels.begin() + page_ * 128);
                fail_word_row = false;
                return false;
            }
            std::copy_n(data + 1, 128, pixels.begin() + page_++ * 128);
        } else {
            CHECK(data[0] == 0);
            if (data[1] == 0x21) {
                CHECK(size == 7 && data[2] == 0 && data[3] == 127 && data[4] == 0x22);
                page_ = data[5];
                last_ = data[6];
                CHECK(page_ >= 0 && page_ <= last_ && last_ < 8);
            } else if (data[1] == 0xaf) {
                CHECK(page_ == 8 && std::all_of(pixels.begin(), pixels.end(),
                                                [](auto byte) { return byte == 0; }));
                ++clears;
            }
        }
        return true;
    }
    std::array<std::uint8_t, 1024> pixels{};
    unsigned resets{}, clears{};
    bool disconnected{}, fail_word_row{};
private:
    int page_{}, last_{};
};

template<class Session>
struct Device {
    Panel panel;
    p1h::Oled oled{panel};
    p1h::ButtonDriver buttons{25};
    Session controller;
    std::uint64_t now{}, last_press{};

    void tick(std::uint8_t raw, std::uint64_t at) {
        now = at;
        const auto event = buttons.sample(raw, now);
        if (event.edge == p1h::Edge::Press) last_press = now;
        if (controller.step(p1h::Navigation::action(event), now) || controller.screen() == Screen::Erase)
            if (p1h::refresh_display(controller, oled))
                buttons.resume_after_guard(raw, now);
    }
    void press(p1h::Key key) {
        const auto raw = static_cast<std::uint8_t>(key);
        tick(raw, now + 1);
        tick(raw, now + 25);
        tick(0, now + 1);
        tick(0, now + 25);
        if (controller.animating()) tick(0, last_press + 180);
        else if (controller.screen() == Screen::RollDice) {
            tick(0, last_press + 999);
            CHECK(controller.screen() == Screen::RollDice);
            check_source_erased();
            tick(0, last_press + 1000);
        }
    }
    void enter() { press(p1h::Key::Enter); }
    void right(int n = 1) { while (n-- > 0) press(p1h::Key::Right); }
    void left(int n = 1) { while (n-- > 0) press(p1h::Key::Left); }
    void boot() {
        CHECK(controller.screen() == Screen::Erase);
        tick(0, 0);
        tick(0, 25);
    }
    void choose_format(int format, int year = 2026, int month = 12) {
        CHECK(controller.screen() == Screen::Start);
        enter(); right(format); enter();
        if (format == 2) {
            CHECK(controller.screen() == Screen::Year && controller.focus() == 5);
            enter(); // 2026
            CHECK(controller.screen() == Screen::Month && controller.focus() == 11);
            right(); enter(); // UNDO to year
            CHECK(controller.screen() == Screen::Year);
            while (controller.focus() < year - 2021) right();
            while (controller.focus() > year - 2021) left();
            enter();
            while (controller.focus() > month - 1) left();
            enter(); // check the requested month
            CHECK(controller.screen() == Screen::DateConfirm);
            right(); enter(); // UNDO to month
            CHECK(controller.screen() == Screen::Month);
            enter(); enter();
        }
        CHECK(controller.screen() == Screen::Dice && controller.count() == 0);
    }
    void rolls(unsigned n) { while (n-- > 0) enter(); }
    void compare_row(const Frame& expected, int row) const {
        CHECK(std::memcmp(&panel.pixels[row*128], expected.page(row).data + 1, 128) == 0);
    }
    void check_source_erased() const {
        for (int row = 0; row < Frame::pages; ++row) {
            const auto& data = oled.frame.page(row).data;
            CHECK(data[0] == 0x40);
            CHECK(std::all_of(data + 1, data + 1 + Frame::width, [](auto b) { return b == 0; }));
        }
    }
};

using Run = Device<Controller>;

// Published all-one dice examples in CRYPTO_SPEC §§4–6. For Polyseed the
// zero secret plus b=60 gives coefficient 1051 and metadata bits in positions
// 11–14. For Legacy the s=1 LE scalar has CRC32(prefixes) modulo 24 = 13.
const char* public_word(int format, int position) {
    if (format == 0) return position == 24 ? "art" : "abandon";
    if (format == 1) return position <= 3 ? "abducts" : "abbey";
    if (position == 1) return "lock";
    return position >= 11 && position <= 14 ? "ability" : "abandon";
}

void word_chrome(Frame& frame, int format) {
    constexpr const char* names[]{"BIP-39", "MONERO LEGACY", "MONERO POLYSEED"};
    constexpr unsigned totals[]{24, 25, 16};
    frame.clear();
    frame.line(0).text(names[format]);
    frame.line(1).number(totals[format]).text(" WORDS");
    frame.horizontal_rule(17);
    frame.horizontal_rule(54);
    frame.line(7).text("L/R PAGE OR FINISH");
}

void generate_and_read(int format) {
    constexpr int lengths[]{24, 25, 16};
    constexpr unsigned counts[]{102, 99, 60};
    Run r;
    r.boot();
    r.choose_format(format);
    r.left(); r.enter(); // incomplete SHOW
    CHECK(r.controller.screen() == Screen::Dice && r.controller.count() == 0);
    r.right(); r.right(); r.enter(); // a 2, then undo it
    CHECK(r.controller.count() == 1 && r.controller.last() == 2);
    r.check_source_erased();
    r.left(4); r.enter(); r.enter();
    CHECK(r.controller.count() == 0 && !r.controller.can_undo());
    r.right(3); // face 1
    r.rolls(counts[format]);
    CHECK(r.controller.goal() == counts[format] && r.controller.focus() == 8);
    r.enter();
    CHECK(r.controller.screen() == Screen::Words && r.controller.count() == 0);
    for (int first = 1; first <= lengths[format]; first += 2) {
        Frame expected;
        word_chrome(expected, format);
        expected.line(3).number(first).text(". ").text(public_word(format, first));
        if (first < lengths[format])
            expected.line(5).number(first + 1).text(". ").text(public_word(format, first + 1));
        for (int row = 0; row < 8; ++row) r.compare_row(expected, row);
        r.check_source_erased();
        r.right();
    }
    r.left(); r.right(); r.enter();
    CHECK(r.controller.screen() == Screen::Confirm1 && r.controller.focus() == 0);
    r.right(); r.enter();
    CHECK(r.controller.screen() == Screen::Confirm2 && r.controller.focus() == 0);
    r.right();
    r.tick(0, r.last_press + 300000);
    CHECK(r.controller.screen() == Screen::Warning);
    r.enter(); // consumes the press, even with the second YES selected
    CHECK(r.controller.screen() == Screen::Confirm2 && r.controller.focus() == 1);
    r.left(); r.enter(); // NO returns to the original FINISH item
    CHECK(r.controller.screen() == Screen::Words);
    r.enter(); r.right(); r.enter(); r.right(); r.enter();
    CHECK(r.controller.screen() == Screen::Start && r.controller.disposal() == Disposal::Finish);
    CHECK(r.panel.clears == 2);
    r.choose_format(format);
}

void input_faces(Run& r, const std::string& faces) {
    for (char face : faces) {
        CHECK(face >= '1' && face <= '6');
        const int target = face - '1';
        while (r.controller.focus() < target) r.right();
        while (r.controller.focus() > target) r.left();
        r.enter();
        CHECK(r.controller.last() == static_cast<unsigned>(target + 1));
    }
    CHECK(r.controller.focus() == 8);
    r.enter();
    CHECK(r.controller.screen() == Screen::Words);
}

// Exercise the real input/SSD1306 loop against the independently generated
// fixtures. Read one full mixed-face vector per format, including a
// nondefault Polyseed creation month.
void mixed_vectors(const char* path, bool preview) {
    std::ifstream file(path);
    CHECK(file);
    std::string line;
    unsigned found = 0;
    while (std::getline(file, line)) {
        std::istringstream row(line);
        std::string id, label, faces, hex;
        unsigned y, m, birthday;
        row >> id;
        int format;
        if (id == "trezor-10") format = 0;
        else if (id == "legacy-check-scalar-2") format = 1;
        else if (id == "poly-upstream-en1") format = 2;
        else continue;
        CHECK(row >> label >> y >> m >> birthday >> faces >> hex);
        for (char c = '1'; c <= '6'; ++c) CHECK(faces.find(c) != std::string::npos);
        Run r;
        r.boot();
        r.choose_format(format, y, m);
        CHECK(faces.size() == r.controller.goal());
        input_faces(r, faces);
        constexpr int totals[]{24, 25, 16};
        const int total = totals[format];
        for (int i = 0; i < total; ++i) {
            unsigned index;
            CHECK(row >> index);
        }
        for (int first = 1; first <= total; first += 2) {
            Frame expected;
            word_chrome(expected, format);
            for (int i = 0; i < 2 && first + i <= total; ++i) {
                std::string word;
                CHECK(row >> word);
                expected.line(3 + 2*i).number(first + i).text(". ").text(word.c_str());
            }
            for (int page = 0; page < 8; ++page) r.compare_row(expected, page);
            if (preview && id == "poly-upstream-en1" && first == 15) {
                // Export just this checked public page from the simulated panel.
                Frame public_page;
                word_chrome(public_page, 2);
                public_page.line(3).text("15. airport");
                public_page.line(5).text("16. language");
                for (int page = 0; page < 8; ++page) r.compare_row(public_page, page);
                std::puts("P1\n128 64");
                for (int y = 0; y < 64; ++y) {
                    for (int x = 0; x < 128; ++x) {
                        const auto data = r.panel.pixels[(y / 8) * 128 + x];
                        std::putchar(data & (1u << (y % 8)) ? '0' : '1'); // PBM uses 0 for white
                        std::putchar(x == 127 ? '\n' : ' ');
                    }
                }
            }
            r.right();
        }
        found |= 1u << format;
    }
    CHECK(file.eof() && found == 7);
}
void longest_word() {
    // Public synthetic scalar 1516 puts Monero English entry 1516 first.
    // X=1515 in base 6 is 11003, left-padded to 99 rolls, each digit + 1.
    Run r;
    r.boot(); r.choose_format(1);
    input_faces(r, std::string(94, '1') + "22114");
    Frame expected;
    expected.clear();
    expected.line(3).text("1. verification");
    r.compare_row(expected, 3);
}

// A Host-only provider returns the error outcome at SHOW. This exercises
// fail-closed navigation and full wipe after a detected processing fault.
class BrokenProvider final : public p1h::SessionUi {
public:
    unsigned goal() const override { return 1; }
    unsigned count() const override { return stored_; }
    unsigned last() const override { return stored_; }
    bool can_undo() const override { return false; }
    unsigned wipes{};
private:
    unsigned stored_{};
    void initialize_input(p1h::Format) override { stored_ = 0; }
    bool append(unsigned face) override { stored_ = face; return true; }
    bool undo() override { return false; }
    void clear_data() override { stored_ = 0; ++wipes; }
    p1h::Generation generate() override { return p1h::Generation::Error; }
    const char* word_at(int) const override { CHECK(false); return nullptr; }
    void start_banner(Frame&) const override {}
    const char* count_label() const override { return ""; }
    const char* words_label() const override { return ""; }
};
void processing_error() {
    Device<BrokenProvider> r;
    r.boot(); r.choose_format(0); r.enter();
    CHECK(r.controller.count() == 1 && r.controller.focus() == 8);
    r.enter();
    CHECK(r.controller.disposal() == Disposal::CoreError && r.controller.screen() == Screen::Start);
    CHECK(r.controller.count() == 0 && r.controller.wipes == 1 && r.panel.clears == 2);
}

void rejection(int format) {
    Run r;
    r.boot();
    r.choose_format(format);
    r.left(4); // face 6
    r.rolls(r.controller.goal());
    r.enter();
    CHECK(r.controller.screen() == Screen::Start && r.controller.disposal() == Disposal::Rejected);
    CHECK(r.panel.clears == 2 && r.controller.count() == 0 && !r.controller.can_undo());
    Frame expected;
    expected.clear();
    expected.line(4).text("REJECTED / REROLL ALL");
    r.compare_row(expected, 4);
    r.choose_format(format);
}

void cancel_and_restart() {
    Run r;
    r.boot(); r.choose_format(1);
    for (const int item : {1, 2}) {
        r.enter(); r.left(2); r.enter(); // MENU
        r.right(item); r.enter(); r.enter(); // first NO
        CHECK(r.controller.screen() == Screen::Menu && r.controller.count() == 1);
        r.enter(); r.right(); r.enter(); r.right(); r.enter();
        CHECK(r.controller.screen() == (item == 1 ? Screen::Dice : Screen::Start));
        CHECK(r.controller.count() == 0 && !r.controller.can_undo());
        CHECK(r.panel.clears == 1u + static_cast<unsigned>(item));
    }
}
void timeout_and_bus_fault() {
    for (const auto key : {p1h::Key::Left, p1h::Key::Right, p1h::Key::Enter}) {
        Run r;
        r.boot(); r.choose_format(0); r.enter();
        r.tick(0, r.last_press + 299999);
        CHECK(r.controller.screen() == Screen::Dice);
        r.tick(0, r.last_press + 300000);
        CHECK(r.controller.screen() == Screen::Warning);
        r.press(key);
        CHECK(r.controller.focus() == 0 && r.controller.count() == 1);
        r.tick(0, r.last_press + 299999);
        CHECK(r.controller.screen() == Screen::Dice);
        r.tick(0, r.last_press + 300000);
        CHECK(r.controller.screen() == Screen::Warning);
        r.tick(2, r.last_press + 329975);
        r.tick(2, r.last_press + 330000);
        CHECK(r.controller.screen() == Screen::Start && r.controller.disposal() == Disposal::Timeout);
        CHECK(r.panel.clears == 2 && r.controller.count() == 0);
    }
    Run failed_boot;
    failed_boot.panel.disconnected = true;
    failed_boot.boot();
    CHECK(failed_boot.controller.screen() == Screen::Locked && failed_boot.panel.resets == 3);
    for (bool persistent : {false, true}) {
        Run r;
        r.boot(); r.choose_format(0);
        r.rolls(102); r.enter();
        CHECK(r.controller.screen() == Screen::Words);
        r.panel.fail_word_row = true;
        r.panel.disconnected = persistent;
        r.right(); // transfer partial or missing
        CHECK(r.controller.disposal() == Disposal::Fault);
        CHECK(r.controller.screen() == (persistent ? Screen::Locked : Screen::Start));
        CHECK(r.controller.count() == 0 && !r.controller.can_undo());
        if (persistent) {
            CHECK(r.panel.resets == 4 && !r.oled.ready());
            r.check_source_erased();
            r.panel.disconnected = false;
            r.enter();
            CHECK(r.controller.screen() == Screen::Locked);
        } else CHECK(!r.panel.fail_word_row && r.panel.clears == 2 && r.oled.ready());
    }
}

void emergency_stop() {
    for (bool disconnected : {false, true}) {
        Run r;
        r.boot(); r.choose_format(0); r.enter();
        r.panel.disconnected = disconnected;
        r.controller.emergency_stop(r.oled);
        CHECK(r.controller.screen() == Screen::Locked && r.controller.count() == 0);
        CHECK(r.oled.ready() == !disconnected && r.panel.clears == (disconnected ? 1u : 2u));
        r.check_source_erased();
    }
}

void font_and_lengths() {
    // Distinct lowercase glyphs, with no accidental replacement glyph.
    const char alphabet[] = "abcdefghijklmnopqrstuvwxyz?";
    std::array<std::array<std::uint8_t, 5>, sizeof(alphabet)-1> glyphs{};
    Frame frame;
    for (size_t i = 0; i < glyphs.size(); ++i) {
        frame.clear();
        const char text[]{alphabet[i], 0};
        frame.text_at(0, 0, text);
        std::copy_n(frame.page(0).data + 1, 5, glyphs[i].begin());
        CHECK(std::any_of(glyphs[i].begin(), glyphs[i].end(), [](auto b) { return b != 0; }));
        CHECK(std::find(glyphs.begin(), glyphs.begin() + i, glyphs[i]) == glyphs.begin() + i);
    }
    // Read the bottom scanline independently of glyph_at. Exactly the five
    // lowercase descenders extend below the baseline. Check the tail strokes as well as whole-glyph uniqueness.
    for (size_t i = 0; i < glyphs.size(); ++i) {
        unsigned tail = 0;
        for (auto column : glyphs[i]) tail = (tail << 1) | (column >> 7);
        const char c = alphabet[i];
        const unsigned expected = c == 'g' || c == 'y' ? 14 : c == 'j' ? 12 :
                                  c == 'p' ? 16 : c == 'q' ? 1 : 0;
        CHECK(tail == expected);
    }
    for (auto format : {bob39::Format::Bip39, bob39::Format::Legacy, bob39::Format::Polyseed}) {
        size_t maximum = 0;
        const int size = format == bob39::Format::Legacy ? 1626 : 2048;
        for (int i = 0; i < size; ++i) {
            const char* text = bob39::word(format, i);
            CHECK(text && *text);
            const auto n = std::strlen(text);
            CHECK(n == std::strspn(text, "abcdefghijklmnopqrstuvwxyz"));
            maximum = std::max(n, maximum);
            CHECK(n <= static_cast<size_t>(p1h::word_line_capacity(25)));
        }
        CHECK(maximum == (format == bob39::Format::Legacy ? 12u : 8u));
    }
}
}
int main(int argc, char** argv) {
    const bool preview = argc == 3 && std::strcmp(argv[2], "--public-preview") == 0;
    CHECK(argc == 2 || preview);
    mixed_vectors(argv[1], preview);
    longest_word();
    processing_error();
    for (int format = 0; format < 3; ++format) {
        generate_and_read(format);
        rejection(format);
    }
    cancel_and_restart();
    timeout_and_bus_fault();
    emergency_stop();
    font_and_lengths();
}
