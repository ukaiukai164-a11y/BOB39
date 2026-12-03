#include "h7.hpp"

namespace p1h::h7 {

void GateBus::reset() {
    page_ = 0;
    physical_.reset();
}

bool GateBus::write(uint8_t address, const uint8_t* bytes, size_t size) {
    if (erasing_) {
        if (size == Frame::width + 1 && bytes[0] == 0x40) {
            ++page_;
            if (page_ == 5 && fault != Fault::Off) {
                if (fault == Fault::Once) fault = Fault::Off;
                ++counts.injected_failures;
                return false;
            }
        }
        ++counts.bus_writes;
    }
    return physical_.write(address, bytes, size);
}

bool GateBus::erase(Oled& display) {
    counts = {};
    erasing_ = true;
    const bool success = display.erase();
    erasing_ = false;
    counts.attempts = display.attempts();
    return success;
}

void Diagnostic::set_phase(Phase phase, uint64_t now_ms) {
    phase_ = phase;
    since_ = now_ms;
    // The transfer or timed pattern may span an entire press. Require stable
    // all-up again before accepting the next ready/locked control.
    buttons_ = ButtonDriver(debounce_ms_);
}

void Diagnostic::gate(Result request, uint64_t now_ms) {
    result_ = request;
    if (bus_.erase(display_)) {
        set_phase(Phase::Blank, now_ms);
    } else {
        lock_ = request == Result::Recovery ? Lock::RetryFailed : Lock::Unconfirmed;
        set_phase(Phase::Locked, now_ms);
    }
}

void Diagnostic::draw_failed(uint64_t now_ms) {
    // A failed pattern or status write can leave partial data on the panel.
    // One bounded cleanup, then human-requested recovery even if it succeeded.
    lock_ = bus_.erase(display_) ? Lock::DrawFailed : Lock::Unconfirmed;
    set_phase(Phase::Locked, now_ms);
}

void Diagnostic::show_result(uint64_t now_ms) {
    auto& f = display_.frame; // blank CPU frame from the successful erase
    switch (result_) {
    case Result::Boot:     f.line(0).text("BOOT CLEAR OK"); break;
    case Result::Normal:   f.line(0).text("NORMAL CLEAR OK"); break;
    case Result::Recovery: f.line(0).text("RECOVERY CLEAR OK"); break;
    case Result::Transient: f.line(0).text("RETRY CLEAR OK"); break;
    // Persistent injection cannot pass the gate. Only Recovery can clear it.
    case Result::Persistent: draw_failed(now_ms); return;
    }
    f.line(1).text("GATE TRIES ").number(bus_.counts.attempts);
    f.line(2).text("BUS ").number(bus_.counts.bus_writes)
             .text(" SKIP ").number(bus_.counts.injected_failures);
    f.line(4).text("ENTER NORMAL");
    f.line(5).text("LEFT FAIL ONCE");
    f.line(6).text("RIGHT FAIL ALWAYS");
    if (display_.present()) set_phase(Phase::Ready, now_ms);
    else draw_failed(now_ms);
}

void Diagnostic::tick(uint8_t down, uint64_t now_ms) {
    switch (phase_) {
    case Phase::Boot:
        if (down == static_cast<uint8_t>(Key::Left)) bus_.fault = Fault::Persistent;
        gate(Result::Boot, now_ms);
        return;
    case Phase::Pattern:
        if (now_ms - since_ >= 500) gate(result_, now_ms);
        return;
    case Phase::Blank:
        if (now_ms - since_ >= 1000) show_result(now_ms);
        return;
    default: break;
    }
    const Event event = buttons_.sample(down, now_ms);
    if (event.edge != Edge::Press) return;

    if (phase_ == Phase::Locked) {
        if (event.key == Key::Left && bus_.fault != Fault::Off) {
            bus_.fault = Fault::Off;
            lock_ = Lock::AwaitingRetry;
            set_phase(Phase::Locked, now_ms);
        } else if (event.key == Key::Enter) {
            gate(Result::Recovery, now_ms);
        }
        return;
    }

    display_.frame.pattern(0xaa);
    if (!display_.present()) {
        draw_failed(now_ms);
        return;
    }
    switch (event.key) {
    case Key::Left:  result_ = Result::Transient; bus_.fault = Fault::Once; break;
    case Key::Right: result_ = Result::Persistent; bus_.fault = Fault::Persistent; break;
    default:         result_ = Result::Normal; bus_.fault = Fault::Off; break;
    }
    set_phase(Phase::Pattern, now_ms);
}

bool Diagnostic::led(uint64_t now_ms) const {
    if (phase_ != Phase::Locked) return false;
    // Repeat 1..4 short 125 ms pulses in a two-second period.
    const auto position = (now_ms - since_) % 2000;
    return position < 250 * static_cast<unsigned>(lock_) && position % 250 < 125;
}

} // namespace p1h::h7
