#pragma once
#include "buttons.hpp"
#include "display.hpp"

namespace p1h::h7 {

// Compiled only into the H7 diagnostic image and its host test.
enum class Fault { Off, Once, Persistent };
enum class Phase { Boot, Pattern, Blank, Ready, Locked };
enum class Result { Boot, Normal, Transient, Persistent, Recovery };
enum class Lock { Unconfirmed = 1, RetryFailed, AwaitingRetry, DrawFailed };

struct Counts {
    unsigned attempts{}, bus_writes{}, injected_failures{};
};

// Injection and counting apply only during Oled::erase(). The physical
// adapter still decides whether every forwarded transaction really completed.
class GateBus final : public DisplayBus {
public:
    explicit GateBus(DisplayBus& physical) : physical_(physical) {}
    void reset() override;
    bool write(uint8_t address, const uint8_t* bytes, size_t size) override;
    bool erase(Oled& display);

    Fault fault{Fault::Off};
    Counts counts{};
private:
    DisplayBus& physical_;
    bool erasing_{};
    unsigned page_{};
};

class Diagnostic {
public:
    Diagnostic(DisplayBus& bus, unsigned debounce_ms)
        : bus_(bus), display_(bus_), debounce_ms_(debounce_ms), buttons_(debounce_ms) {}

    // On the first sample only, holding LEFT requests the boot gate fault.
    void tick(uint8_t down, uint64_t now_ms);
    bool led(uint64_t now_ms) const;
    Phase phase() const { return phase_; }
    Lock lock_reason() const { return lock_; }
    const Counts& counts() const { return bus_.counts; }

private:
    void gate(Result request, uint64_t now_ms);
    void draw_failed(uint64_t now_ms);
    void set_phase(Phase phase, uint64_t now_ms);
    void show_result(uint64_t now_ms);

    GateBus bus_;
    Oled display_;
    const unsigned debounce_ms_;
    ButtonDriver buttons_;
    Phase phase_{Phase::Boot};
    Result result_{Result::Boot};
    Lock lock_{Lock::Unconfirmed};
    uint64_t since_{};
};

} // namespace p1h::h7
