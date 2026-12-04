#include "core/codec.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <type_traits>

namespace {
using namespace bob39;

void check(bool passed, int line) {
    if (!passed) {
        std::fprintf(stderr, "Codec check failed on line %d\n", line);
        std::exit(EXIT_FAILURE);
    }
}
#define CHECK(condition) check((condition), __LINE__)

bool empty(const Phrase& phrase) {
    return phrase.count == 0 && std::all_of(phrase.indices.begin(), phrase.indices.end(),
                                           [](std::uint16_t i) { return i == 0; });
}

void boundaries() {
    static_assert(!std::is_copy_constructible_v<Phrase>);
    static_assert(!std::is_copy_assignable_v<Phrase>);
    constexpr Format invalid = static_cast<Format>(99);
    SampleBytes value{};
    Phrase phrase;

    // BIP-0039 official 256-bit all-zero public vector.
    CHECK(encode(Format::Bip39, value, 0, phrase));
    CHECK(phrase.count == 24);
    for (unsigned i = 0; i < 23; ++i)
        CHECK(std::strcmp(word(Format::Bip39, phrase.indices[i]), "abandon") == 0);
    CHECK(std::strcmp(word(Format::Bip39, phrase.indices[23]), "art") == 0);

    // Reusing the same output object on error must clear all its old indices.
    CHECK(!encode(Format::Legacy, value, 0, phrase));
    CHECK(empty(phrase));
    value[0] = 1;
    CHECK(encode(Format::Legacy, value, 0, phrase));
    CHECK(phrase.count == 25);
    CHECK(phrase.indices[0] == 1 && phrase.indices[1] == 1 && phrase.indices[2] == 1);
    CHECK(!encode(invalid, value, 0, phrase));
    CHECK(empty(phrase));
    value = {
        0xec,0xd3,0xf5,0x5c,0x1a,0x63,0x12,0x58,0xd6,0x9c,0xf7,0xa2,0xde,0xf9,0xde,0x14,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0x10
    };  // l - 1
    CHECK(encode(Format::Legacy, value, 0, phrase));
    ++value[0];  // l
    CHECK(!encode(Format::Legacy, value, 0, phrase));
    CHECK(empty(phrase));
    value.fill(0xff);
    CHECK(!encode(Format::Legacy, value, 0, phrase));

    value.fill(0);
    CHECK(encode(Format::Polyseed, value, 0, phrase) && phrase.count == 16);
    for (unsigned i = 0; i < 16; ++i)
        CHECK(phrase.indices[i] == 0);
    value[18] = 0x3f;
    CHECK(encode(Format::Polyseed, value, 1023, phrase));
    CHECK(!encode(Format::Polyseed, value, 1024, phrase) && empty(phrase));
    value[18] = 0x40;
    CHECK(!encode(Format::Polyseed, value, 60, phrase) && empty(phrase));
    value[18] = 0;
    value[31] = 0x01;
    CHECK(!encode(Format::Polyseed, value, 60, phrase));
    CHECK(encode(Format::Bip39, value, 0, phrase));
    phrase.clear();
    CHECK(empty(phrase));
}

void calendars() {
    // Shared months are expected: Polyseed uses 2629746-second intervals.
    struct Date { unsigned year, month, birthday; };
    constexpr Date examples[] = {
        {2021,11,0}, {2021,12,0}, {2022,1,1}, {2024,2,26}, {2024,3,27},
        {2026,12,60}, {2099,12,936}, {2100,2,939}, {2100,3,939}, {2107,3,1023}
    };
    std::uint16_t birthday{};
    for (const auto& date : examples) {
        CHECK(encode_birthday(date.year, date.month, birthday));
        CHECK(birthday == date.birthday);
    }
    for (const auto& date : {Date{2021,10,0}, Date{2107,4,0}, Date{2026,0,0},
                              Date{2026,13,0}, Date{std::numeric_limits<unsigned>::max(),1,0}}) {
        birthday = 99;
        CHECK(!encode_birthday(date.year, date.month, birthday) && birthday == 0);
    }
}

void dictionaries() {
    for (Format format : {Format::Bip39, Format::Legacy, Format::Polyseed}) {
        const unsigned count = format == Format::Legacy ? 1626 : 2048;
        std::size_t longest = 0;
        for (unsigned i = 0; i < count; ++i) {
            const char* text = word(format, static_cast<std::uint16_t>(i));
            CHECK(text != nullptr);
            longest = std::max(longest, std::strlen(text));
            CHECK(std::strlen(text) >= 3);
            for (const char* p = text; *p; ++p)
                CHECK(*p >= 'a' && *p <= 'z');
        }
        CHECK(longest == (format == Format::Legacy ? 12u : 8u));
        CHECK(word(format, static_cast<std::uint16_t>(count)) == nullptr);
        CHECK(word(format, 65535) == nullptr);
    }
    CHECK(word(static_cast<Format>(99), 0) == nullptr);
}
}  // namespace

int main() {
    boundaries();
    calendars();
    dictionaries();
}
