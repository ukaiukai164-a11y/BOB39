#include "display_session.hpp"
#include "scenario.hpp"
#include <cstring>
#include <initializer_list>
#include <utility>

using namespace p1h;
namespace {
void same_row(const Frame& actual, const Frame& expected, int row) {
    CHECK(std::memcmp(actual.page(row).data, expected.page(row).data, Frame::width+1) == 0);
}

// Use ordinary glyphs as the black-ink mask. Check every column of the two
// pages, including the white padding, triangle outline, and old focus position.
void check_choice(const Frame& actual, int page, int center, const char* word,
                  const Frame* neighbors = nullptr) {
    Frame ink;
    ink.clear();
    const int ink_width = static_cast<int>(std::strlen(word)) * 6 - 1;
    const int first = center - ink_width / 2;
    ink.text_at(page, first, word);
    const int left = first - 3, right = first + ink_width + 2;
    CHECK(left >= 0 && right < 128);
    for (int x = 0; x < 128; ++x) {
        const bool selected = x >= left && x <= right;
        uint8_t marker = selected ? 0x80 : 0;
        for (int y = 0; y < 5; ++y)
            if (x >= center - 4 + y && x <= center + 4 - y)
                marker |= static_cast<uint8_t>(1u << y);
        CHECK(actual.page(page-1).data[1+x] == marker);
        const uint8_t visible = actual.page(page).data[1+x];
        if (selected)
            CHECK(visible == static_cast<uint8_t>(~ink.page(page).data[1+x]));
        else if (x == left-1 || x == right+1)
            CHECK(visible == 0);
        else if (neighbors)
            CHECK(visible == neighbors->page(page).data[1+x]);
        else
            CHECK((visible & 0x80) == 0); // no inverse band outside the selection
    }
}

void check_roll_and_erase() {
    Run r(Profile::ShortUI);
    r.open();
    const uint64_t start = ++r.now;
    r.session.step(Action::Select,start);
    CHECK(r.session.screen() == Screen::RollDice && r.session.progress().count == 1);
    Frame actual, expected;
    r.session.draw(actual);
    expected.clear();
    expected.text_at(4,37,"ROLL DICE");
    expected.line(1).text("DUMMY 1/3");
    expected.line(2).text("LAST 1");
    for (int row : {1,2,3,4}) same_row(actual,expected,row);
    r.session.step(Action::Next,start+30);
    r.session.step(Action::Select,start+999);
    CHECK(r.session.screen() == Screen::RollDice && r.session.focus() == 0);
    r.session.step(Action::Select,start+1000);
    CHECK(r.session.rearm_after_draw() && r.session.screen() == Screen::Dice);
    CHECK(r.session.progress().count == 1 && r.session.focus() == 0);
    r.session.step(Action::None,start+300000);
    CHECK(r.session.screen() == Screen::Warning); // ignored presses did not extend it

    Run late(Profile::ShortUI);
    late.open();
    late.session.step(Action::Select,5000);
    late.session.step(Action::Select,335000); // timeout outranks even an unfinished guard
    CHECK(late.session.screen() == Screen::Erase && late.session.progress().count == 0);

    Run end(Profile::ShortUI);
    end.open(); end.enter(); end.enter();
    end.session.step(Action::Select,++end.now);
    CHECK(end.session.screen() == Screen::RollDice && end.session.progress().count == 3);
    end.now += 1000;
    end.session.step(Action::Select,end.now);
    CHECK(end.session.screen() == Screen::Dice && end.session.focus() == 8);
    end.enter(); end.left();
    end.session.draw(actual);
    check_choice(actual,4,64,"FINISH");
    end.enter();
    for (int stage = 1; stage <= 2; ++stage) {
        end.session.draw(actual);
        expected.clear();
        expected.line(0).text(stage == 1 ? "ERASE SEED?" : "CONFIRM ERASE");
        expected.line(2).text(stage == 1 ? "CONFIRM 1/2" : "CONFIRM 2/2");
        expected.text_at(4,87,"YES");
        for (int row : {0,2}) same_row(actual,expected,row);
        CHECK(end.session.focus() == 0);
        check_choice(actual,4,32,"NO",&expected);
        end.right();
        end.session.draw(actual);
        expected.clear();
        expected.text_at(4,26,"NO");
        CHECK(end.session.focus() == 1);
        check_choice(actual,4,96,"YES",&expected);
        end.enter();
        if (stage == 1) CHECK(end.session.progress().count == 3);
    }
    CHECK(end.session.screen() == Screen::Erase);
}

void check_positions(const SessionController& s, int old_face_center) {
    Frame actual, expected;
    s.draw(actual);
    expected.clear();
    // Faces 1/2/3 are 48 pixels apart. At wrap, SHOW sits immediately left of 1.
    expected.text_at(4,old_face_center-48-12,"SHOW");
    if (s.focus() == 1) expected.text_at(4,old_face_center-3,"1");
    else expected.text_at(4,old_face_center+48-3,"2");
    expected.text_at(4,old_face_center+96-3,"3");
    if (s.focus() == 0) check_choice(actual,4,old_face_center,"1",&expected);
    else check_choice(actual,4,old_face_center+48,"2",&expected);
}
void animation() {
    Run r(Profile::ShortUI);
    r.open();
    const auto start = ++r.now;
    r.session.step(Action::Next,start);
    check_positions(r.session,64);
    // The first 45 ms cover more pixels than the final 45 ms.
    for (auto [ms,moved] : {std::pair<int,int>{45,21},{90,36},{135,45}}) {
        r.session.step(Action::Select,start+ms);
        CHECK(r.session.animating() && r.session.focus() == 0 && r.session.progress().count == 0);
        check_positions(r.session,64-moved);
    }
    r.session.step(Action::Previous,start+179);
    r.session.step(Action::Next,start+180);
    CHECK(!r.session.animating() && r.session.focus() == 1);
    check_positions(r.session,16);
    r.session.step(Action::Previous,start+181);
    r.session.step(Action::None,start+271);
    check_positions(r.session,16+36);
    r.session.step(Action::Select,start+361);
    CHECK(!r.session.animating() && r.session.focus() == 0 && r.session.progress().count == 0);
    check_positions(r.session,64);
    r.session.step(Action::Select,start+500);
    r.session.display_fault();
    CHECK(r.session.screen() == Screen::Erase && r.session.progress().count == 0);
}

void format_wrap() {
    Run r(Profile::ShortUI);
    r.enter();
    const auto start = ++r.now;
    r.session.step(Action::Previous,start);
    auto check = [&](int bip_center) {
        Frame actual, expected;
        r.session.draw(actual);
        expected.clear();
        // BIP-39 wraps left to BACK, whose left neighbor is MONERO POLYSEED.
        expected.text_at(4,bip_center-48-65-45,"MONERO POLYSEED");
        if (r.session.focus() == 0) expected.text_at(4,bip_center-48-12,"BACK");
        else expected.text_at(4,bip_center-18,"BIP-39");
        expected.text_at(4,bip_center+65-39,"MONERO LEGACY");
        if (r.session.focus() == 0) check_choice(actual,4,bip_center,"BIP-39",&expected);
        else check_choice(actual,4,bip_center-48,"BACK",&expected);
    };
    check(64);
    r.session.step(Action::Select,start+90); check(100);
    r.session.step(Action::Next,start+180); check(112);
    CHECK(r.session.focus() == 3 && r.session.screen() == Screen::FormatList);
    r.session.step(Action::Next,start+190);
    r.session.step(Action::Select,start+280); check(76);
    r.session.step(Action::None,start+370); check(64);
    CHECK(r.session.focus() == 0 && r.session.screen() == Screen::FormatList);
}

void long_choices_and_dates() {
    Run r(Profile::ShortUI);
    Frame actual, neighbors;
    auto check = [&](Screen screen, int focus, int center, const char* word) {
        CHECK(r.session.screen() == screen && r.session.focus() == focus);
        r.session.draw(actual);
        check_choice(actual,4,center,word);
    };
    r.enter(); r.right(); // Legacy
    check(Screen::FormatList,1,64,"MONERO LEGACY");
    const auto t = ++r.now;
    r.session.step(Action::Next,t);
    r.session.step(Action::Select,t+90);
    check(Screen::FormatList,1,41,"MONERO LEGACY"); // clamp to the left
    r.session.step(Action::None,t+179);
    check(Screen::FormatList,1,41,"MONERO LEGACY");
    r.session.step(Action::None,t+180);
    check(Screen::FormatList,2,64,"MONERO POLYSEED");
    r.session.step(Action::Previous,t+200);
    r.session.step(Action::Select,t+290);
    check(Screen::FormatList,2,80,"MONERO POLYSEED"); // clamp to the right
    r.session.step(Action::None,t+380);
    check(Screen::FormatList,1,64,"MONERO LEGACY");
    r.now = t+380;
    r.right(); r.enter();
    check(Screen::Year,5,64,"2026");
    r.enter();
    check(Screen::Month,11,64,"12");
    r.enter();
    CHECK(r.session.screen() == Screen::DateConfirm && r.session.focus() == 0);
    r.session.draw(actual);
    neighbors.clear(); neighbors.text_at(6,43,"UNDO TO MONTH");
    check_choice(actual,6,18,"OK",&neighbors);
    r.right();
    CHECK(r.session.focus() == 1);
    r.session.draw(actual);
    neighbors.clear(); neighbors.text_at(6,12,"OK");
    check_choice(actual,6,82,"UNDO TO MONTH",&neighbors);
}

void dice_menu() {
    Run r(Profile::ShortUI);
    r.open();
    Frame actual;
    const char* choices[]{"1","2","3","4","5","6","UNDO","MENU","SHOW"};
    for (int i = 0; i < 9; ++i) {
        CHECK(r.session.screen() == Screen::Dice && r.session.focus() == i);
        r.session.draw(actual);
        check_choice(actual,4,64,choices[i]);
        r.right();
    }
    r.left(2); r.enter();
    const char* menu[]{"BACK","RESTART","CANCEL"};
    for (int i = 0; i < 3; ++i) {
        CHECK(r.session.screen() == Screen::Menu && r.session.focus() == i);
        r.session.draw(actual);
        check_choice(actual,4,64,menu[i]);
        r.right();
    }
}

// A sampled press may debounce after the last frame, and GPIO may change while
// I2C is transmitting it. Exercise the same post-presentation button hook as firmware.
void physical_boundary(bool sliding) {
    Run r(Profile::ShortUI);
    r.open();
    ButtonDriver buttons(25);
    auto poll = [&](uint8_t raw, uint64_t t, uint8_t after_frame) {
        const auto event = buttons.sample(raw,t);
        r.session.step(Navigation::action(event),t);
        if (r.session.rearm_after_draw()) buttons.resume_after_guard(after_frame,t+1);
    };
    auto tick = [&](uint8_t raw, uint64_t t) { poll(raw,t,raw); };
    tick(0,100); tick(0,125);
    const uint8_t trigger = sliding ? 4 : 2;
    tick(trigger,200); tick(trigger,225);
    const uint64_t end = 225 + (sliding ? 180 : 1000);
    tick(0,230); tick(0,255);
    tick(2,end-14); // press began inside the guard
    tick(2,end); tick(2,end+35); tick(2,end+75);
    CHECK(r.session.screen() == Screen::Dice);
    CHECK(r.session.progress().count == (sliding ? 0u : 1u));
    tick(0,end+100); tick(0,end+125);
    tick(2,end+130); tick(2,end+155); // accepted only after stable release
    CHECK(r.session.screen() == Screen::RollDice && r.session.progress().count == (sliding ? 1u : 2u));
    tick(0,end+160); tick(0,end+185);
    poll(0,end+1155,2); // a fresh low first observed during the destination write
    tick(2,end+1200);
    CHECK(r.session.screen() == Screen::Dice && r.session.progress().count == (sliding ? 1u : 2u));
}
void unstable_release() {
    ButtonDriver b(25);
    b.sample(0,0); b.sample(0,25);
    b.sample(2,100); b.sample(0,105);
    b.resume_after_guard(0,106);
    b.sample(2,108);
    CHECK(b.sample(2,140).edge == Edge::None);
    b.sample(0,150); b.sample(0,175);
    b.sample(2,180);
    CHECK(b.sample(2,205).edge == Edge::Press);
}

class CaptureBus final : public DisplayBus {
public:
    void reset() override { ++resets; }
    bool write(uint8_t address, const uint8_t* data, size_t n) override {
        if (address != 0x3c) return false;
        ++writes;
        wire_bytes += 1+n; // device address and bytes supplied to I2C SDK
        if (n == 7 && data[1] == 0x21) {
            first = data[5];
            last = data[6];
        }
        if (n == 7 && data[1] == 0x21) next_page = first;
        if (data[0] == 0x40) {
            if (fail_strip && first != 0) return false;
            CHECK(n == 129 && next_page >= first && next_page <= last && next_page < 8);
            std::memcpy(ram[next_page++],data+1,128);
        }
        if (n == 2 && data[1] == 0xaf) {
            CHECK(first == 0 && last == 7 && next_page == 8);
            for (auto& page : ram)
                for (auto pixel : page) CHECK(pixel == 0);
            ++clears;
        }
        return true;
    }
    void matches(const Frame& frame) const {
        for (int i = 0; i < Frame::pages; ++i)
            CHECK(std::memcmp(ram[i],frame.page(i).data+1,128) == 0);
    }
    unsigned writes{}, wire_bytes{}, resets{}, clears{};
    int first{-1},last{-1},next_page{};
    uint8_t ram[8][128]{};
    bool fail_strip{};
};
void transfer_windows() {
    CaptureBus bus;
    Oled oled(bus);
    Run r(Profile::Timer);
    CHECK(oled.erase());
    auto draw = [&](Action action, uint64_t at, int first, int last) {
        CHECK(r.session.step(action,at));
        bus.writes = bus.wire_bytes = 0;
        refresh_display(r.session,oled);
        CHECK(bus.first == first && bus.last == last);
        const unsigned pages = last-first+1;
        CHECK(bus.writes == 1+pages && bus.wire_bytes == 8+pages*130);
        Frame expected;
        r.session.draw(expected);
        bus.matches(expected); // marker, static header/footer and hints remain on the panel
    };
    draw(Action::Select,10,0,7); // H6 opens on face 1
    draw(Action::Previous,100,3,6);
    draw(Action::None,116,3,4);
    draw(Action::None,280,3,6); // SHOW
    draw(Action::Select,300,0,7); // insufficient, sets row 6 hint
    Frame blank;
    blank.clear();
    CHECK(std::memcmp(blank.page(6).data + 1,bus.ram[6],128) != 0);
    draw(Action::Next,400,3,6); // hint must disappear as movement starts
    CHECK(std::memcmp(blank.page(6).data + 1,bus.ram[6],128) == 0);
    draw(Action::None,490,3,4);
    draw(Action::None,580,3,6); // face 1
    draw(Action::Select,600,0,7);
    CHECK(r.session.screen() == Screen::RollDice);
    draw(Action::None,1600,0,7);
    CHECK(r.session.screen() == Screen::Dice);
}
void failed_strip(unsigned phase) {
    CaptureBus bus;
    Oled oled(bus);
    Run r(Profile::Timer);
    CHECK(oled.erase());
    r.enter();
    refresh_display(r.session,oled);
    for (unsigned frame = 0; frame <= phase; ++frame) {
        constexpr uint64_t at[]{100,116,280};
        bus.fail_strip = frame == phase;
        CHECK(r.session.step(frame == 0 ? Action::Next : Action::None,at[frame]));
        refresh_display(r.session,oled);
    }
    CHECK(r.session.screen() == Screen::Start && r.session.disposal() == Disposal::Fault);
    CHECK(r.session.progress().count == 0 && !r.session.animating());
    CHECK(bus.resets == 2 && bus.clears == 2 && oled.ready() && bus.first == 0 && bus.last == 7);
    bus.matches(oled.frame);
}
}
int main() {
    check_roll_and_erase();
    animation();
    format_wrap();
    long_choices_and_dates();
    dice_menu();
    physical_boundary(true);
    physical_boundary(false);
    unstable_release();
    transfer_windows();
    for (unsigned phase = 0; phase < 3; ++phase) failed_strip(phase);
}
