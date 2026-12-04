#include "session.hpp"
#include <cstring>

namespace p1h {
namespace {
constexpr unsigned counts[]{102, 99, 60};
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
    return profile_ == Profile::ShortUI ? 3 : counts[static_cast<int>(format())];
}
void SessionController::on_start(uint64_t now_ms) {
    if (profile_ == Profile::Timer) {
        start_format(Format::Bip39);
        progress_.append(1);
        arm(now_ms);
    } else SessionUi::on_start(now_ms);
}
void SessionController::start_banner(Frame& frame) const {
    frame.line(0).text(profile_ == Profile::ShortUI ? "H5 NAVIGATION" :
                       profile_ == Profile::Timer ? "H6 TIMER" : "H8 DEMO");
    frame.line(2).text("PUBLIC DUMMY ONLY");
    frame.line(6).text(profile_ == Profile::Timer ? "ENTER TO ARM" : "ENTER TO START");
}
}
