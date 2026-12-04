#include "dice.hpp"

namespace bob39 {
namespace {
using Uint264 = std::array<std::uint8_t, 33>;  // Least significant byte first.

constexpr Uint264 power_of_two(unsigned exponent) {
    Uint264 value{};
    value[exponent / 8] = static_cast<std::uint8_t>(1U << (exponent % 8));
    return value;
}

// Public constants. All products below fit in 264 bits.
constexpr Uint264 times(Uint264 value, unsigned factor) {
    unsigned carry = 0;
    for (auto& byte : value) {
        const unsigned digit = byte * factor + carry;
        byte = static_cast<std::uint8_t>(digit);
        carry = digit >> 8;
    }
    return value;
}

// l - 1 = 2^252 + 27742317777372353535851937790883648492
constexpr Uint264 legacy_modulus{
    0xec, 0xd3, 0xf5, 0x5c, 0x1a, 0x63, 0x12, 0x58,
    0xd6, 0x9c, 0xf7, 0xa2, 0xde, 0xf9, 0xde, 0x14,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x10, 0};
constexpr auto bip39_limit = times(power_of_two(256), 203);
constexpr auto legacy_limit = times(legacy_modulus, 15);
constexpr auto polyseed_limit = times(power_of_two(150), 34);
constexpr Uint264 legacy_divisors[]{
    times(legacy_modulus, 8), times(legacy_modulus, 4),
    times(legacy_modulus, 2), legacy_modulus};

// The final borrow of a - b is 1 exactly when a < b.
unsigned less_than(const Uint264& a, const Uint264& b) noexcept {
    unsigned borrow = 0;
    for (std::size_t i = 0; i < a.size(); ++i)
        borrow = a[i] < b[i] + borrow;
    return borrow;
}

void reduce_legacy(Uint264& value) noexcept {
    // After acceptance X < 15M. The four public multiples remove floor(X/M)*M
    // in fixed rounds without another full-sized secret temporary.
    for (const auto& divisor : legacy_divisors) {
        const unsigned mask = less_than(value, divisor) - 1U;
        unsigned borrow = 0;
        for (std::size_t i = 0; i < value.size(); ++i) {
            const unsigned subtrahend = (divisor[i] & mask) + borrow;
            borrow = value[i] < subtrahend;
            value[i] = static_cast<std::uint8_t>(value[i] - subtrahend);
        }
    }
    unsigned carry = 1;  // Map [0,l-2] to [1,l-1].
    for (auto& byte : value) {
        const unsigned sum = byte + carry;
        byte = static_cast<std::uint8_t>(sum);
        carry = sum >> 8;
    }
}
}  // namespace

unsigned required_rolls(Format format) noexcept {
    switch (format) {
    case Format::Bip39: return 102;
    case Format::Legacy: return 99;
    case Format::Polyseed: return 60;
    }
    return 0;
}

void secure_erase(void* memory, std::size_t bytes) noexcept {
    auto* p = static_cast<volatile unsigned char*>(memory);
    while (bytes != 0) {
        *p++ = 0;
        --bytes;
    }
}

void DiceAccumulator::clear() noexcept {
    secure_erase(&state_, sizeof state_);
}

void DiceAccumulator::reset(Format format) noexcept {
    clear();
    format_ = format;
}

bool DiceAccumulator::append(int face) noexcept {
    if (face < 1 || face > 6 || state_.count >= required_rolls(format_))
        return false;
    unsigned carry = static_cast<unsigned>(face - 1);
    for (auto& byte : state_.value) {
        // 6*255+5 = 1535. For an admitted length k <= 102, X < 6^k < 2^264.
        const unsigned digit = byte * 6U + carry;
        byte = static_cast<std::uint8_t>(digit);
        carry = digit >> 8;
    }
    if (carry != 0) {  // Unreachable for a valid state.
        clear();
        return false;
    }
    ++state_.count;
    state_.last = static_cast<std::uint8_t>(face);
    state_.undoable = true;
    return true;
}

bool DiceAccumulator::undo() noexcept {
    if (!can_undo()) return false;
    unsigned remainder = 0;
    unsigned previous_digit = 0;
    for (std::size_t i = state_.value.size(); i-- != 0;) {
        const unsigned limb = remainder * 256 + state_.value[i];  // at most 1535
        const unsigned quotient = limb / 6;
        remainder = limb % 6;
        state_.value[i] = static_cast<std::uint8_t>(quotient);
        previous_digit = (previous_digit * 256 + quotient) % 6;
    }
    if (remainder + 1 != state_.last) {
        clear();
        return false;
    }
    --state_.count;
    state_.last = state_.count == 0 ? 0 : static_cast<std::uint8_t>(previous_digit + 1);
    state_.undoable = false;
    return true;
}

SampleResult DiceAccumulator::sample(SampleBytes& output) noexcept {
    secure_erase(output.data(), output.size());
    const unsigned target = required_rolls(format_);
    if (target == 0 || state_.count > target) {
        clear();
        return SampleResult::Error;
    }
    if (state_.count != target) return SampleResult::Incomplete;

    const auto& limit = format_ == Format::Bip39 ? bip39_limit :
                        format_ == Format::Legacy ? legacy_limit : polyseed_limit;
    if (!less_than(state_.value, limit)) {
        clear();
        return SampleResult::Rejected;
    }
    if (format_ == Format::Legacy) reduce_legacy(state_.value);
    const std::size_t length = format_ == Format::Polyseed ? 19 : output.size();
    for (std::size_t i = 0; i < length; ++i) output[i] = state_.value[i];
    if (format_ == Format::Polyseed) output[18] &= 0x3f;
    clear();
    return SampleResult::Accepted;
}
}  // namespace bob39
