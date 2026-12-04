#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace bob39 {
enum class Format { Bip39, Legacy, Polyseed };
enum class SampleResult { Accepted, Rejected, Incomplete, Error };
using SampleBytes = std::array<std::uint8_t, 32>;

unsigned required_rolls(Format format) noexcept;
void secure_erase(void* memory, std::size_t bytes) noexcept;

class DiceAccumulator {
public:
    explicit DiceAccumulator(Format format = Format::Bip39) noexcept : format_(format) {}
    ~DiceAccumulator() { clear(); }
    DiceAccumulator(const DiceAccumulator&) = delete;
    DiceAccumulator& operator=(const DiceAccumulator&) = delete;

    void reset(Format format) noexcept;
    void clear() noexcept;
    bool append(int face) noexcept;
    bool undo() noexcept;
    unsigned count() const noexcept { return state_.count; }
    unsigned last() const noexcept { return state_.last; }  // zero when empty
    bool can_undo() const noexcept { return state_.undoable; }

    // Little-endian integer, including Legacy's +1. Caller owns and erases output.
    // Incomplete preserves input. Every other result consumes and wipes input.
    // All results except Accepted clear the full output buffer.
    SampleResult sample(SampleBytes& output) noexcept;

private:
    Format format_;
    struct {
        std::array<std::uint8_t, 33> value{};
        std::uint8_t count{};
        std::uint8_t last{};
        bool undoable{};
    } state_{};
};
}  // namespace bob39
