#include "scenario.hpp"
#include <cstring>

using namespace p1h;
namespace {
void dates() {
    Run r(Profile::ShortUI);
    r.enter(); r.left(); r.enter(); // BACK from format list
    CHECK(r.session.screen() == Screen::Start);
    r.enter(); r.right(2); r.enter();
    CHECK(r.session.year() == 2026 && r.session.focus() == 5);
    r.enter();
    CHECK(r.session.month() == 12 && r.session.focus() == 11);
    r.enter(); r.right(); r.enter(); // date confirm UNDO to December
    CHECK(r.session.screen() == Screen::Month && r.session.focus() == 11);
    r.right(); r.enter(); // month UNDO to year
    CHECK(r.session.screen() == Screen::Year && r.session.focus() == 5);
    r.left(5); r.enter(); // 2021
    r.left(2); r.enter(); // October, below minimum
    CHECK(r.session.screen() == Screen::Month);
    r.right(); r.enter(); // November
    CHECK(r.session.screen() == Screen::DateConfirm);
    CHECK(r.session.year() == 2021 && r.session.month() == 11);
    r.right(); r.enter(); r.right(2); r.enter(); // UNDO to year
    r.left(2); r.enter(); // From year 2021, left BACK, left 2107
    r.left(7); r.enter(); // April, above maximum
    CHECK(r.session.screen() == Screen::Month);
    r.left(); r.enter();
    CHECK(r.session.year() == 2107 && r.session.month() == 3);
    r.enter();
    CHECK(r.session.screen() == Screen::Dice && r.session.progress().count == 0);
}

void progress_and_erase() {
    Run r(Profile::ShortUI);
    r.open();
    r.left(); r.enter(); // SHOW with insufficient input
    CHECK(r.session.screen() == Screen::Dice && r.session.progress().count == 0);
    r.left(2); r.enter(); // UNDO before input
    CHECK(r.session.progress().count == 0);
    r.right(3); r.enter(); // FACE 1
    r.right(5);
    CHECK(r.session.progress().count == 1 && r.session.progress().last == 1);
    r.enter(); // FACE 6
    CHECK(r.session.progress().count == 2 && r.session.progress().last == 6);
    r.right(); r.enter(); // UNDO
    CHECK(r.session.progress().count == 1 && r.session.progress().last == 1);
    r.enter();
    CHECK(r.session.progress().count == 1);
    r.right(); r.enter(); r.right(); r.enter(); // MENU RESTART
    CHECK(r.session.screen() == Screen::Confirm1 && r.session.focus() == 0);
    r.enter(); // NO on first stage
    CHECK(r.session.screen() == Screen::Menu && r.session.progress().count == 1);
    r.enter(); r.right(); r.enter();
    CHECK(r.session.screen() == Screen::Confirm2 && r.session.focus() == 0);
    r.enter(); // NO after first YES
    CHECK(r.session.screen() == Screen::Menu && r.session.progress().count == 1);
    r.enter(); r.right(); r.enter(); r.right(); r.enter();
    CHECK(r.session.screen() == Screen::Erase && r.session.disposal() == Disposal::Restart);
    CHECK(r.session.progress().count == 0 && r.session.progress().last == 0);
    r.right(); r.enter(); // gate cannot be bypassed
    CHECK(r.session.screen() == Screen::Erase);
    r.session.erase_result(true);
    CHECK(r.session.screen() == Screen::Dice && !r.session.progress().undoable);
    r.left(2); r.enter(); r.left(); r.enter(); // MENU CANCEL
    r.right(); r.enter(); r.right(); r.enter();
    CHECK(r.session.screen() == Screen::Erase && r.session.disposal() == Disposal::Cancel);
    r.session.erase_result(true);
    CHECK(r.session.screen() == Screen::Start);
}

void display_words(int format, int count, int total_words) {
    Run r(Profile::Full);
    r.open(format);
    CHECK(r.session.goal() == static_cast<unsigned>(count));
    for (int i = 0; i < count; ++i) {
        r.enter();
        CHECK(r.session.screen() == Screen::Dice && r.session.progress().count == unsigned(i+1));
    }
    CHECK(r.session.focus() == 8);
    r.enter();
    CHECK(r.session.screen() == Screen::Words);
    const auto type = r.session.format();
    CHECK(words_total(type) == total_words);
    int expected_first = 0;
    for (int page = 0; page < word_pages(type); ++page) {
        CHECK(r.session.focus() == page);
        const WordPage content = word_page(type, page);
        CHECK(content.first == expected_first);
        CHECK(content.size == 1 || content.size == 2);
        Frame actual, lettering, chrome;
        r.session.draw(actual);
        lettering.clear();
        chrome.clear();
        chrome.line(0).text(format_name(type));
        chrome.line(1).number(total_words).text(" DUMMY WORDS");
        chrome.line(7).text("L/R PAGE OR FINISH");
        // Lay out text on aligned pages, then place each pixel independently
        // on the panel. This also checks words that cross SSD1306 page bytes.
        int row = 0;
        bool wraps = false;
        for (int item = 0; item < content.size; ++item) {
            const int index = expected_first + item;
            const char* word = dummy_word(index);
            const int number = index + 1;
            const int room = number < 10 ? 18 : 17;
            lettering.line(row++).number(number).text(". ").text(word, room);
            size_t used = room;
            while (used < std::strlen(word)) {
                wraps = true;
                CHECK(row < 4);
                lettering.line(row++).text(number < 10 ? "   " : "    ").text(word+used, room);
                used += room;
            }
            ++row;
        }
        const int start_y = wraps ? 20 : 24;
        for (int y = 0; y < 64; ++y) {
            for (int x = 0; x < 128; ++x) {
                const unsigned bit = 1u << (y % 8);
                bool lit = (chrome.page(y/8).data[1+x] & bit) || y == 17 || y == 54;
                const int dy = y - start_y;
                if (dy >= 0 && dy < 32)
                    lit |= (lettering.page(dy/8).data[1+x] >> (dy % 8)) & 1;
                CHECK(lit == ((actual.page(y/8).data[1+x] & bit) != 0));
            }
        }
        if (page == 1) {
            CHECK(content.size == 2 && content.first == 2);
            CHECK(std::strcmp(dummy_word(2), "MOCK-INTERCONTINENTAL") == 0);
            r.left(); CHECK(r.session.focus() == 0);
            r.right(); CHECK(r.session.focus() == 1);
        }
        expected_first += content.size;
        r.right();
    }
    CHECK(expected_first == total_words);
    r.enter();
    CHECK(r.session.screen() == Screen::Confirm1 && r.session.focus() == 0);
    r.right(); r.enter(); r.enter(); // return to FINISH without erasing
    CHECK(r.session.screen() == Screen::Words && r.session.focus() == word_pages(type));
    r.enter(); r.right(); r.enter(); r.right(); r.enter();
    CHECK(r.session.screen() == Screen::Erase && r.session.disposal() == Disposal::Finish);
    r.session.erase_result(true);
    CHECK(r.session.screen() == Screen::Start && r.session.progress().count == 0);
}
}
int main() {
    dates();
    progress_and_erase();
    display_words(0,102,24);
    display_words(1,99,25);
    display_words(2,60,16);
}
