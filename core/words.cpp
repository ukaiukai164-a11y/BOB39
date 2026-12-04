#include "codec.hpp"

#include <iterator>

namespace bob39 {
namespace {
// Fixed rows store the terminating NUL and need no runtime pointer table.
constexpr char bip39_english[][9] = {
#include "third_party/bip39_english.inc"
};
constexpr char legacy_english[][13] = {
#include "third_party/legacy_english.inc"
};
static_assert(std::size(bip39_english) == 2048);
static_assert(std::size(legacy_english) == 1626);
}  // namespace

const char* word(Format format, std::uint16_t index) noexcept {
    switch (format) {
    case Format::Bip39:
    case Format::Polyseed:  // The two pinned English lists are byte-for-byte identical.
        return index < std::size(bip39_english) ? bip39_english[index] : nullptr;
    case Format::Legacy:
        return index < std::size(legacy_english) ? legacy_english[index] : nullptr;
    }
    return nullptr;
}
}  // namespace bob39
