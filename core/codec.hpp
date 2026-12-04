#pragma once

#include "dice.hpp"

namespace bob39 {

struct Phrase {
    std::array<std::uint16_t, 25> indices{};
    std::uint8_t count{};

    Phrase() = default;
    ~Phrase() { clear(); }
    Phrase(const Phrase&) = delete;
    Phrase& operator=(const Phrase&) = delete;
    void clear() noexcept;
};

// The input belongs to the caller. Failure clears the complete phrase.
bool encode(Format format, const SampleBytes& little_endian, std::uint16_t birthday,
            Phrase& out) noexcept;

// Convert the selected Gregorian month to Polyseed's approximate wallet birthday.
bool encode_birthday(unsigned year, unsigned month, std::uint16_t& out) noexcept;

// Return an immutable dictionary entry, or nullptr for an invalid format/index.
const char* word(Format format, std::uint16_t index) noexcept;

}  // namespace bob39
