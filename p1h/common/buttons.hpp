#pragma once
#include <cstdint>

namespace p1h {

enum class Key : uint8_t { None = 0, Left = 1, Enter = 2, Right = 4 };
enum class Edge { None, Press, Release };
struct Event {
    Edge edge{};
    Key key{};
};

// The whole mask must settle. A chord or direct rollover requires a stable
// all-up interval before another press. A button held at boot never arms it.
class ButtonDriver {
public:
    explicit ButtonDriver(unsigned debounce_ms) : delay_(debounce_ms) {}
    Event sample(uint8_t down, uint64_t now_ms);
    // Called after the destination screen is visible, using a fresh GPIO sample.
    void resume_after_guard(uint8_t down, uint64_t now_ms);
private:
    unsigned delay_;
    uint64_t changed_at_{};
    uint8_t candidate_{0xff};
    Key pressed_{};
    bool armed_{};
};

enum class Action { None, Previous, Next, Select };
struct Navigation {
    static Action action(Event event);
    static int move(int position, Action action, int count);
};

} // namespace p1h
