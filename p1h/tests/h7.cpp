#include "../diagnostics/h7.hpp"
#include "panel.hpp"

using namespace p1h;
using namespace p1h::h7;
using p1h::test::Panel;

namespace {
struct Rig {
    Panel& panel;
    Diagnostic h7;
    uint64_t now{};

    explicit Rig(Panel& panel_bus) : panel(panel_bus), h7(panel_bus, 25) {}
    void sample(Key key, unsigned after_ms) {
        now += after_ms;
        h7.tick(static_cast<uint8_t>(key), now);
    }
    void press(Key key) {
        sample(Key::None, 1);
        sample(Key::None, 25);
        sample(key, 1);
        sample(key, 25);
    }
    void counts(unsigned attempts, unsigned bus_writes, unsigned skips) const {
        const auto& c = h7.counts();
        CHECK(c.attempts == attempts && c.bus_writes == bus_writes);
        CHECK(c.injected_failures == skips);
    }
    void result(const char* label, Key held = Key::None) {
        CHECK(h7.phase() == Phase::Blank && panel.on);
        CHECK(std::all_of(panel.ram.begin(), panel.ram.end(), [](uint8_t v){ return v == 0; }));
        sample(held, 999);
        CHECK(h7.phase() == Phase::Blank);
        sample(held, 1);
        CHECK(h7.phase() == Phase::Ready);
        Frame expected;
        expected.clear();
        expected.line(0).text(label);
        expected.line(1).text("GATE TRIES ").number(h7.counts().attempts);
        expected.line(2).text("BUS ").number(h7.counts().bus_writes)
                         .text(" SKIP ").number(h7.counts().injected_failures);
        for (int row = 0; row < 3; ++row) {
            const auto pixels = panel.ram.begin() + row * Frame::width;
            CHECK(std::equal(pixels, pixels + Frame::width, expected.page(row).data + 1));
        }
    }
    void pattern(Key key) {
        press(key);
        CHECK(h7.phase() == Phase::Pattern);
        CHECK(std::all_of(panel.ram.begin(), panel.ram.end(), [](uint8_t v){ return v == 0xaa; }));
        sample(key, 499);
        CHECK(h7.phase() == Phase::Pattern);
    }
    void locked(Lock reason, unsigned pulses) const {
        CHECK(h7.phase() == Phase::Locked && h7.lock_reason() == reason);
        for (unsigned i = 0; i < 8; ++i) {
            CHECK(h7.led(now+250*i) == (i < pulses));
            CHECK(!h7.led(now+250*i+125));
        }
        CHECK(h7.led(now+2000));
    }
};

void owner_walkthrough() {
    Panel p;
    Rig r(p);
    r.sample(Key::None, 0);
    r.counts(1,13,0); // includes two address probes
    CHECK(p.writes == 13 && p.full_clears == 1);
    r.result("BOOT CLEAR OK");
    CHECK(p.writes == 22); // public status takes nine other writes

    r.pattern(Key::Enter);
    int before = p.writes;
    r.sample(Key::Enter, 1);
    r.counts(1,11,0);
    CHECK(p.writes-before == 11 && p.full_clears == 2);
    r.result("NORMAL CLEAR OK", Key::Enter);

    r.pattern(Key::Left);
    before = p.writes;
    r.sample(Key::Left, 1);
    r.counts(2,17,1);
    CHECK(p.writes-before == 17 && p.full_clears == 3);
    r.result("RETRY CLEAR OK");

    r.pattern(Key::Right);
    before = p.writes;
    r.sample(Key::Right, 1);
    r.counts(3,18,3);
    CHECK(p.writes-before == 18 && p.full_clears == 3);
    r.locked(Lock::Unconfirmed,1);
    CHECK(std::all_of(p.ram.begin()+512,p.ram.end(),[](uint8_t v){ return v == 0xaa; }));

    before = p.writes;
    r.press(Key::Right);
    CHECK(p.writes == before && r.h7.phase() == Phase::Locked);
    for (int i = 0; i < 3; ++i) {
        r.press(Key::Enter); // same persistent injection after every fresh request
        r.locked(Lock::RetryFailed,2);
        r.counts(3,18,3);
        CHECK(p.writes-before == 18 && p.full_clears == 3);
        before = p.writes;
        r.sample(Key::Enter,10000); // held recovery key cannot trigger another retry
        CHECK(p.writes == before && r.h7.phase() == Phase::Locked);
    }
    r.press(Key::Left); // release the injection only
    r.locked(Lock::AwaitingRetry,3);
    r.press(Key::Right);
    CHECK(p.writes == before && r.h7.phase() == Phase::Locked);

    p.fail_page = 7; // real panel rejects the last page even after injection removal
    r.press(Key::Enter);
    r.locked(Lock::RetryFailed,2);
    r.counts(3,30,0);
    CHECK(p.writes-before == 30 && p.full_clears == 3);
    p.fail_page = -1;
    before = p.writes;
    r.sample(Key::None,5000);
    CHECK(r.h7.phase() == Phase::Locked && p.writes == before);

    p.fail_on = true; // all 1024 zero bytes arrived, but final transaction fails
    r.press(Key::Enter);
    r.locked(Lock::RetryFailed,2);
    r.counts(3,33,0);
    CHECK(p.writes-before == 33 && p.full_clears == 3);
    p.fail_on = false;
    before = p.writes;
    r.press(Key::Enter);
    r.counts(1,11,0);
    CHECK(p.writes-before == 11 && p.full_clears == 4);
    r.result("RECOVERY CLEAR OK",Key::Enter);
    before = p.writes;
    r.sample(Key::Enter,1000);
    r.sample(Key::Enter,25);
    CHECK(p.writes == before && r.h7.phase() == Phase::Ready);
    r.press(Key::Enter);
    CHECK(r.h7.phase() == Phase::Pattern);
}

void boot_and_status_faults() {
    Panel p;
    Rig startup(p);
    startup.sample(Key::Left,0);
    startup.locked(Lock::Unconfirmed,1);
    startup.counts(3,20,3);
    CHECK(p.writes == 20 && !p.on && p.full_clears == 0);
    startup.press(Key::Left);
    CHECK(startup.h7.phase() == Phase::Locked && p.writes == 20);

    // Same panel contents and a real bus error across a simulated MCU reset.
    p.fail_page = 7;
    Rig reboot(p);
    reboot.sample(Key::None,0);
    reboot.locked(Lock::Unconfirmed,1);
    reboot.counts(3,32,0); // two probes + three attempts failing on the last page
    CHECK(p.full_clears == 0);
    p.fail_page = -1;
    reboot.press(Key::Enter);
    reboot.result("RECOVERY CLEAR OK");
    CHECK(p.full_clears == 1);

    p.reject_nonzero = true;
    reboot.press(Key::Enter); // pattern write failed, cleanup succeeded
    reboot.locked(Lock::DrawFailed,4);
    CHECK(p.full_clears == 2);
    reboot.press(Key::Enter);
    CHECK(reboot.h7.phase() == Phase::Blank && p.full_clears == 3);
    reboot.sample(Key::None,1000); // public result write also fails
    reboot.locked(Lock::DrawFailed,4);
    CHECK(p.full_clears == 4);
    p.reject_nonzero = false;
    reboot.press(Key::Enter);
    reboot.result("RECOVERY CLEAR OK");
}
}

int main() {
    owner_walkthrough();
    boot_and_status_faults();
}
