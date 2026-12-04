#include "codec.hpp"

#include <algorithm>

namespace bob39 {
namespace {
// FIPS 180-4, sections 4.2.2 and 5.3.3.
constexpr std::uint32_t sha_constants[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};
constexpr std::array<std::uint32_t, 8> sha_initial{
    0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
    0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
};

constexpr std::uint32_t rotate_right(std::uint32_t x, unsigned count) {
    return (x >> count) | (x << (32 - count));
}

std::uint32_t load_le32(const std::uint8_t* bytes) noexcept {
    return std::uint32_t(bytes[0]) | (std::uint32_t(bytes[1]) << 8)
        | (std::uint32_t(bytes[2]) << 16) | (std::uint32_t(bytes[3]) << 24);
}

// The BIP-39 input is always 32 bytes; padding and length fit in the same block.
// Read the sampled integer most significant byte first into the SHA message.
std::uint8_t bip39_checksum(const SampleBytes& value) noexcept {
    std::uint32_t w[64]{};
    for (unsigned i = 0; i < 8; ++i)
        w[i] = load_le32(&value[28 - 4 * i]);
    w[8] = 0x80000000;
    w[15] = 256;
    for (unsigned i = 16; i < 64; ++i) {
        const auto x = w[i - 15], y = w[i - 2];
        const auto s0 = rotate_right(x, 7) ^ rotate_right(x, 18) ^ (x >> 3);
        const auto s1 = rotate_right(y, 17) ^ rotate_right(y, 19) ^ (y >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }

    auto state = sha_initial;
    auto& [a, b, c, d, e, f, g, h] = state;
    for (unsigned i = 0; i < 64; ++i) {
        const auto sigma1 = rotate_right(e, 6) ^ rotate_right(e, 11) ^ rotate_right(e, 25);
        const auto choose = (e & f) ^ (~e & g);
        const auto t1 = h + sigma1 + choose + sha_constants[i] + w[i];
        const auto sigma0 = rotate_right(a, 2) ^ rotate_right(a, 13) ^ rotate_right(a, 22);
        const auto majority = (a & b) ^ (a & c) ^ (b & c);
        const auto t2 = sigma0 + majority;
        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }
    const auto checksum = static_cast<std::uint8_t>((a + sha_initial[0]) >> 24);
    secure_erase(w, sizeof w);
    secure_erase(state.data(), sizeof state);
    return checksum;
}

void encode_bip39(const SampleBytes& value, Phrase& out) noexcept {
    const auto checksum = bip39_checksum(value);
    for (unsigned pos = 0; pos < 264; ++pos) {
        const unsigned byte = pos < 256 ? value[31 - pos / 8] : checksum;
        const unsigned bit = (byte >> (7 - pos % 8)) & 1;
        auto& index = out.indices[pos / 11];
        index = static_cast<std::uint16_t>((static_cast<unsigned>(index) << 1) | bit);
    }
    out.count = 24;
}

bool valid_scalar(const SampleBytes& value) noexcept {
    // ed25519 order l = 2^252 + 27742317777372353535851937790883648493.
    constexpr SampleBytes order{
        0xed,0xd3,0xf5,0x5c,0x1a,0x63,0x12,0x58,0xd6,0x9c,0xf7,0xa2,0xde,0xf9,0xde,0x14,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0x10
    };
    return std::any_of(value.begin(), value.end(), [](std::uint8_t b) { return b != 0; })
        && std::lexicographical_compare(value.rbegin(), value.rend(), order.rbegin(), order.rend());
}

std::uint32_t crc32_byte(std::uint32_t crc, std::uint8_t byte) noexcept {
    crc ^= byte;
    for (unsigned i = 0; i < 8; ++i)
        crc = (crc >> 1) ^ ((0u - (crc & 1u)) & 0xedb88320u);
    return crc;
}

bool encode_legacy(const SampleBytes& scalar, Phrase& out) noexcept {
    if (!valid_scalar(scalar))
        return false;
    constexpr unsigned words = 1626;
    for (unsigned i = 0; i < 8; ++i) {
        const auto x = load_le32(&scalar[4 * i]);
        auto* triple = &out.indices[3 * i];
        triple[0] = static_cast<std::uint16_t>(x % words);
        triple[1] = static_cast<std::uint16_t>((x / words + triple[0]) % words);
        triple[2] = static_cast<std::uint16_t>((x / (words * words) + triple[1]) % words);
    }
    std::uint32_t crc = 0xffffffffu;
    for (unsigned i = 0; i < 24; ++i) {
        const char* text = word(Format::Legacy, out.indices[i]);
        for (unsigned j = 0; j < 3; ++j)
            crc = crc32_byte(crc, static_cast<std::uint8_t>(text[j]));
    }
    out.indices[24] = out.indices[(~crc) % 24];
    out.count = 25;
    return true;
}

bool encode_polyseed(const SampleBytes& value, std::uint16_t birthday, Phrase& out) noexcept {
    if (birthday > 1023 || value[18] > 0x3f ||
        std::any_of(value.begin() + 19, value.end(), [](std::uint8_t b) { return b != 0; }))
        return false;
    // Read secret[0..17] MSB first, then the six low bits of secret[18].
    // Each ten-bit share is followed by one of the 15 feature/birthday bits.
    for (unsigned share = 0; share < 15; ++share) {
        unsigned coefficient = 0;
        for (unsigned i = 0; i < 10; ++i) {
            const unsigned pos = share * 10 + i;
            const unsigned shift = pos < 144 ? 7 - pos % 8 : 149 - pos;
            coefficient = (coefficient << 1) | ((value[pos / 8] >> shift) & 1);
        }
        const unsigned feature_or_date = (birthday >> (14 - share)) & 1;
        out.indices[share + 1] = static_cast<std::uint16_t>((coefficient << 1) | feature_or_date);
    }

    // Horner evaluation at x=2, GF(2^11) modulus x^11 + x^2 + 1.
    // Coefficient 0 is initially zero and receives the check symbol.
    unsigned checksum = 0;
    for (unsigned i = 15; i != 0; --i) {
        checksum ^= out.indices[i];
        const unsigned reduction = (checksum & 0x400u) ? 0x805u : 0u;
        checksum = (checksum << 1) ^ reduction;
    }
    out.indices[0] = static_cast<std::uint16_t>(checksum);
    // The upstream coin XOR on coefficient 1 has mask POLYSEED_MONERO = 0.
    out.count = 16;
    return true;
}

constexpr unsigned leap_years_before(unsigned year) {
    const unsigned previous = year - 1;
    return previous / 4 - previous / 100 + previous / 400;
}
}  // namespace

void Phrase::clear() noexcept {
    secure_erase(indices.data(), sizeof indices);
    count = 0;
}

bool encode(Format format, const SampleBytes& little_endian, std::uint16_t birthday,
            Phrase& out) noexcept {
    out.clear();
    switch (format) {
    case Format::Bip39:
        encode_bip39(little_endian, out);
        return true;
    case Format::Legacy:
        return encode_legacy(little_endian, out);
    case Format::Polyseed:
        return encode_polyseed(little_endian, birthday, out);
    }
    return false;
}

bool encode_birthday(unsigned year, unsigned month, std::uint16_t& out) noexcept {
    out = 0;
    if (year < 2021 || year > 2107 || month == 0 || month > 12 || (year == 2021 && month < 11))
        return false;
    if (year == 2021 && month == 11)
        return true;  // Use the epoch itself for the first representable month.

    constexpr unsigned month_start[] = {0,31,59,90,120,151,181,212,243,273,304,334};
    const unsigned days = 365 * (year - 1970) + leap_years_before(year) - leap_years_before(1970)
        + month_start[month - 1] + (month > 2 ? leap_years_before(year + 1) - leap_years_before(year) : 0);
    constexpr std::uint64_t epoch = 1635768000;
    const auto birthday = (std::uint64_t(days) * 86400 - epoch) / 2629746;
    if (birthday > 1023)
        return false;
    out = static_cast<std::uint16_t>(birthday);
    return true;
}
}  // namespace bob39
