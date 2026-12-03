// Exercise the Monero wallet's actual Polyseed decoding and PBKDF2 callbacks.
#include "mnemonics/electrum-words.h"
#include <iomanip>
#include <iostream>

int main() try {
    std::string phrase;
    if (!std::getline(std::cin, phrase)) return 1;
    polyseed::data seed(POLYSEED_MONERO);
    crypto::secret_key key;
    bool is_polyseed = false;
    std::string language;
    if (!crypto::ElectrumWords::words_to_bytes_ex(phrase, key, language, is_polyseed, seed, "English")) {
        // Recover the precise error behind the wallet's bool result.
        polyseed::data diagnose(POLYSEED_MONERO);
        diagnose.decode(phrase.c_str());
        return 1;
    }
    if (!is_polyseed || language != "English" || seed.encrypted() || seed.has_feature(7)) return 1;
    std::cout << seed.birthday() << ' ';
    for (auto byte : key.data) {
        std::cout << std::hex << std::setfill('0') << std::setw(2) << static_cast<unsigned>(static_cast<unsigned char>(byte));
    }
    std::cout << '\n';
}
catch (const polyseed::error& error) {
    if (error.status() != POLYSEED_ERR_MULT_LANG) return 1;
    std::cout << "ambiguous\n";
}
