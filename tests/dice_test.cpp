#include "core/dice.hpp"

#include <algorithm>
#include <array>
#include <iostream>
#include <sstream>
#include <string>
#include <type_traits>

using namespace bob39;
static_assert(!std::is_copy_constructible_v<DiceAccumulator>);
static_assert(!std::is_move_constructible_v<DiceAccumulator>);

namespace {
bool empty(const DiceAccumulator& dice) {
    return dice.count() == 0 && dice.last() == 0 && !dice.can_undo();
}

bool cleared(const SampleBytes& bytes) {
    return std::all_of(bytes.begin(), bytes.end(), [](auto x) { return x == 0; });
}

bool lifecycle() {
    std::array<std::uint8_t, 35> guard;
    guard.fill(0xa5);
    secure_erase(guard.data() + 1, 33);
    if (guard.front() != 0xa5 || guard.back() != 0xa5 ||
        !std::all_of(guard.begin() + 1, guard.end() - 1, [](auto x) { return x == 0; }))
        return false;

    DiceAccumulator dice;
    SampleBytes output{};
    for (auto format : {Format::Bip39, Format::Legacy, Format::Polyseed}) {
        dice.reset(format);
        if (!empty(dice) || dice.undo()) return false;
        if (!dice.append(6) || !dice.undo() || !empty(dice) || dice.undo()) return false;
        for (unsigned i = 0; i < required_rolls(format) / 2; ++i)
            if (!dice.append(6)) return false;
        output.fill(0xa5);
        if (dice.sample(output) != SampleResult::Incomplete || !cleared(output) ||
            dice.count() != required_rolls(format) / 2 || !dice.can_undo())
            return false;
        dice.clear();
        if (!empty(dice)) return false;
        for (unsigned i = 0; i < required_rolls(format); ++i)
            if (!dice.append(1)) return false;
        if (dice.sample(output) != SampleResult::Accepted || !empty(dice)) return false;
        SampleBytes expected{};
        if (format == Format::Legacy) expected[0] = 1;
        if (expected != output) return false;
    }

    dice.reset(static_cast<Format>(99));
    output.fill(0xa5);
    return !dice.append(1) && dice.sample(output) == SampleResult::Error &&
           empty(dice) && cleared(output);
}

bool match(const SampleBytes& bytes, const std::string& hex) {
    constexpr char digits[] = "0123456789abcdef";
    if (hex.size() != 2 * bytes.size()) return false;
    for (std::size_t i = 0; i < bytes.size(); ++i)
        if (hex[2*i] != digits[bytes[i] >> 4] || hex[2*i+1] != digits[bytes[i] & 15])
            return false;
    return true;
}

bool vector(const std::string& line) {
    int id;
    std::string faces, expected, extra;
    std::istringstream fields(line);
    if (!(fields >> id >> faces >> expected) || (fields >> extra) || id < 0 || id > 2)
        return false;
    const auto format = static_cast<Format>(id);
    DiceAccumulator dice(format);
    if (faces.size() != required_rolls(format)) return false;
    SampleBytes output{};
    for (std::size_t i = 0; i < faces.size(); ++i) {
        const int face = faces[i] - '0';
        const unsigned previous = i == 0 ? 0 : unsigned(faces[i-1] - '0');
        // Incorrect entry, one-step UNDO, repeated UNDO, then correct entry.
        if (!dice.append(1 + face % 6) || !dice.can_undo() || !dice.undo() ||
            dice.count() != i || dice.last() != previous || dice.can_undo() || dice.undo())
            return false;
        if (dice.append(-1) || dice.append(0) || dice.append(7) ||
            dice.count() != i || dice.last() != previous || dice.can_undo())
            return false;
        if (!dice.append(face) || !dice.can_undo() || dice.count() != i + 1 ||
            dice.last() != static_cast<unsigned>(face)) return false;
    }
    if (dice.append(6) || dice.count() != faces.size() || !dice.can_undo()) return false;
    output.fill(0xa5);
    const auto result = dice.sample(output);
    if (!empty(dice)) return false;
    if (expected == "R")
        return result == SampleResult::Rejected && cleared(output);
    return result == SampleResult::Accepted && match(output, expected);
}
}  // namespace

int main() {
    if (!lifecycle()) return 1;
    std::string line;
    std::size_t count = 0;
    while (std::getline(std::cin, line)) {
        if (!vector(line)) {
            std::cerr << "Public arithmetic vector " << count + 1 << " failed\n";
            return 1;
        }
        ++count;
    }
    if (!std::cin.eof() || count == 0) return 1;
    std::cout << count << " public arithmetic vectors passed\n";
}
