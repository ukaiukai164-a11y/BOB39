#include "buttons.hpp"

namespace p1h {
Event ButtonDriver::sample(uint8_t down, uint64_t now_ms) {
    if (down != candidate_) {
        // Sticky suppression also catches a chord shorter than debounce.
        if ((down & (down - 1)) != 0 || (down != 0 && candidate_ != 0))
            armed_ = false;
        candidate_ = down;
        changed_at_ = now_ms;
    }
    if (now_ms - changed_at_ < delay_) return {};
    if (down == 0) {
        armed_ = true;
        if (pressed_ == Key::None) return {};
        const Key released = pressed_;
        pressed_ = Key::None;
        return {Edge::Release, released};
    }
    if (!armed_) return {};
    armed_ = false;
    if (down != 1 && down != 2 && down != 4) return {};
    pressed_ = static_cast<Key>(down);
    return {Edge::Press, pressed_};
}

void ButtonDriver::resume_after_guard(uint8_t down, uint64_t now_ms) {
    if (down == 0 && candidate_ == 0 && armed_ && now_ms - changed_at_ >= delay_) return;
    // Discard any partial debounce and presses acquired during display I/O.
    // Re-arm only after every pin has been stably up.
    *this = ButtonDriver(delay_);
    sample(down, now_ms);
}

Action Navigation::action(Event event) {
    if (event.edge != Edge::Press) return Action::None;
    switch (event.key) {
    case Key::Left: return Action::Previous;
    case Key::Right: return Action::Next;
    case Key::Enter: return Action::Select;
    default: return Action::None;
    }
}

int Navigation::move(int position, Action action, int count) {
    if (action == Action::Previous) return (position + count - 1) % count;
    if (action == Action::Next) return (position + 1) % count;
    return position;
}
} // namespace p1h
