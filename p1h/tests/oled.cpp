#include "display_session.hpp"
#include "panel.hpp"
#include <algorithm>
#include <cstring>

using namespace p1h;
using p1h::test::Panel;
namespace {
void check_cpu_blank(const Frame& frame) {
    for (int page = 0; page < Frame::pages; ++page) {
        const auto& data = frame.page(page).data;
        CHECK(data[0] == 0x40);
        for (int i = 1; i <= Frame::width; ++i) CHECK(data[i] == 0);
    }
}
void gate_failures() {
    for (int fault = 0; fault < 13; ++fault) {
        Panel p;
        p.low = fault != 0;
        p.high = fault == 1; // both candidates respond
        p.fail_init = fault == 2;
        p.fail_window = fault == 3;
        p.fail_on = fault == 4;
        if (fault >= 5) p.fail_page = fault-5; // every boundary, including final page
        Oled d(p);
        d.frame.pattern(0xff);
        CHECK(!d.present() && p.writes == 0);
        CHECK(!d.erase());
        CHECK(!d.ready() && !d.present() && d.attempts() == 3 && p.resets == 3);
        CHECK(p.writes <= 39 && p.full_clears == 0);
        check_cpu_blank(d.frame);
        p.low = true; p.high = false; p.fail_init = p.fail_window = p.fail_on = false;
        p.fail_page = -1;
        CHECK(d.erase() && d.ready() && p.on && p.full_clears == 1);
        check_cpu_blank(d.frame);
    }
}
void runtime_gate() {
    for (bool repeated : {false,true}) {
        Panel p;
        Oled d(p);
        SessionController s(Profile::Timer);
        CHECK(refresh_display(s,d));
        CHECK(s.screen() == Screen::Start && p.full_clears == 1);
        s.step(Action::Select,1);
        CHECK(s.progress().count == 1);
        const int before = p.resets;
        p.reject_nonzero = repeated;
        p.fail_drawing_once = !repeated;
        CHECK(refresh_display(s,d));
        CHECK(s.progress().count == 0 && !s.progress().undoable && s.progress().last == 0);
        CHECK(s.disposal() == Disposal::Fault);
        if (repeated) {
            CHECK(s.screen() == Screen::Locked && p.resets == before+2);
            check_cpu_blank(d.frame);
            s.step(Action::Select,2);
            const int writes = p.writes;
            CHECK(refresh_display(s,d) && p.writes == writes && s.screen() == Screen::Locked);
        } else CHECK(s.screen() == Screen::Start && p.resets == before+1);
    }
    Panel p;
    p.low = false;
    Oled d(p);
    SessionController s(Profile::ShortUI);
    s.step(Action::Select,0);
    CHECK(refresh_display(s,d) && s.screen() == Screen::Locked);
    s.step(Action::Select,300000);
    CHECK(s.screen() == Screen::Locked);
    // A fresh controller and bus driver must gate again, even after reboot.
    Oled reboot(p);
    SessionController next(Profile::ShortUI);
    CHECK(refresh_display(next,reboot) && next.screen() == Screen::Locked && p.resets == 6);
    p.low = true;
    Oled reconnected(p);
    SessionController clean(Profile::ShortUI);
    CHECK(refresh_display(clean,reconnected) && clean.screen() == Screen::Start);
    CHECK(p.full_clears == 1);
}
void disconnect_active_session() {
    Panel p;
    Oled d(p);
    SessionController s(Profile::Timer);
    CHECK(refresh_display(s,d));
    s.step(Action::Select,50);
    CHECK(!refresh_display(s,d) && s.progress().count == 1);
    p.fail_page = 4; // partial draw followed by three incomplete wipe attempts
    const int before = p.resets;
    s.step(Action::Select,100); // render a full cooldown screen with the bus fault active
    CHECK(refresh_display(s,d));
    CHECK(p.resets == before+3 && d.attempts() == 3 && !d.ready());
    CHECK(s.screen() == Screen::Locked && s.disposal() == Disposal::Fault);
    CHECK(!s.progress().undoable && s.progress().count == 0 && s.progress().last == 0);
    check_cpu_blank(d.frame);
    const auto writes = p.writes;
    s.step(Action::Select,200);
    CHECK(refresh_display(s,d) && s.screen() == Screen::Locked && p.writes == writes);
}
}
int main() {
    gate_failures();
    runtime_gate();
    disconnect_active_session();
    Panel p;
    p.low = false; p.high = true;
    Oled d(p);
    CHECK(d.erase() && d.address() == 0x3d && d.attempts() == 1);
    d.frame.pattern(0xaa);
    CHECK(d.present());
    CHECK(std::all_of(p.ram.begin(),p.ram.end(),[](uint8_t b){ return b == 0xaa; }));
    p.fail_page = 4; p.once = true;
    CHECK(d.erase() && d.attempts() == 2 && p.full_clears == 2);
    d.frame.pattern(0xff);
    p.fail_page = 7;
    CHECK(!d.present() && !d.ready());
    check_cpu_blank(d.frame);
    // If the selected display vanishes, another address cannot satisfy its wipe.
    p.high = false; p.low = true; p.fail_page = -1;
    CHECK(!d.erase() && d.address() == 0x3d);
}
