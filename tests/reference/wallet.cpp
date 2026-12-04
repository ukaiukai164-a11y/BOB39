// Exercise the Monero wallet's actual Polyseed decoding and PBKDF2 callbacks.
#include "mnemonics/electrum-words.h"
#include <array>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <iostream>

extern "C" {
#include <polyseed/src/dependency.h>
}

namespace {
std::array<std::array<uint8_t, 19>, 2> draws;
size_t draw_index = 0;
uint64_t public_time;

void next_public_draw(void* out, size_t size) {
    if (draw_index >= draws.size() || size != draws[0].size()) std::abort();
    std::memcpy(out, draws[draw_index++].data(), size);
}

bool store_english(const std::string& phrase, const polyseed::language& english, polyseed_storage storage) {
    polyseed_data* decoded = nullptr;
    if (polyseed_decode_explicit(phrase.c_str(), POLYSEED_MONERO, english.m_lang, &decoded)
            != POLYSEED_OK) return false;
    polyseed_store(decoded, storage);
    polyseed_free(decoded);
    return true;
}

// Drive the pinned wallet generation overload with two preexisting fixtures,
// first ambiguous and then unique, at their common birthday.
int check_generation_retry() {
    const auto& english = polyseed::get_lang_by_name("English");
    std::string phrase;
    for (size_t i = 0; i < draws.size(); ++i) {
        if (!std::getline(std::cin, phrase)) return 1;
        polyseed_storage storage;
        if (!store_english(phrase, english, storage)) return 1;
        polyseed::data seed(POLYSEED_MONERO);
        seed.load(storage);
        if (seed.is_ambiguous(english) != (i == 0)) return 1;
        if (i == 0) public_time = seed.birthday();
        else if (public_time != seed.birthday()) return 1;
        std::memcpy(draws[i].data(), storage + 10, draws[i].size());
    }
    // Preserve Monero's actual normalization and crypto callbacks.
    polyseed_dependency dependencies = polyseed_deps;
    dependencies.randbytes = next_public_draw;
    dependencies.time = [] { return public_time; };
    polyseed_inject(&dependencies);
    polyseed::data generated(POLYSEED_MONERO);
    generated.create(0, english);
    std::string actual;
    generated.encode(english, actual);
    return draw_index == 2 && actual == phrase ? 0 : 1;
}
}

int main(int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "--check-retry") return check_generation_retry();
    if (argc != 1) return 1;
    std::string phrase;
    if (!std::getline(std::cin, phrase)) return 1;
    const auto& english = polyseed::get_lang_by_name("English");
    polyseed_storage storage;
    if (!store_english(phrase, english, storage)) return 1;
    polyseed::data explicit_seed(POLYSEED_MONERO);
    explicit_seed.load(storage);
    bool ambiguous = explicit_seed.is_ambiguous(english);
    polyseed::data seed(POLYSEED_MONERO);
    crypto::secret_key key;
    bool is_polyseed = false;
    std::string language;
    if (!crypto::ElectrumWords::words_to_bytes_ex(phrase, key, language, is_polyseed, seed, "English")) {
        // Recover the precise error behind the wallet's bool result.
        polyseed::data diagnose(POLYSEED_MONERO);
        try {
            diagnose.decode(phrase.c_str());
        } catch (const polyseed::error& error) {
            if (!ambiguous || error.status() != POLYSEED_ERR_MULT_LANG) return 1;
            std::cout << "ambiguous\n";
            return 0;
        }
        return 1;
    }
    if (ambiguous || !is_polyseed || language != "English" || seed.encrypted() || seed.has_feature(7)) return 1;
    std::cout << seed.birthday() << ' ';
    for (auto byte : key.data) {
        std::cout << std::hex << std::setfill('0') << std::setw(2) << static_cast<unsigned>(static_cast<unsigned char>(byte));
    }
    std::cout << '\n';
}
