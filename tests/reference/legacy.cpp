// Host-only adapter for Monero Core's ElectrumWords. stdin contains public fixtures.
#include "mnemonics/electrum-words.h"
#include "wipeable_string.h"

#include <array>
#include <iomanip>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    if (argc != 2) return 1;
    std::string line;
    if (!std::getline(std::cin, line)) return 1;
    const std::string command(argv[1]);
    if (command == "encode" && line.size() == 64) {
        std::array<std::uint32_t, 8> storage{};
        auto* bytes = reinterpret_cast<unsigned char*>(storage.data());
        for (unsigned i = 0; i < sizeof(storage); ++i) {
            bytes[i] = static_cast<unsigned char>(std::stoul(line.substr(2 * i, 2), nullptr, 16));
        }
        epee::wipeable_string phrase;
        if (!crypto::ElectrumWords::bytes_to_words(reinterpret_cast<const char*>(bytes),
                                                   sizeof(storage), phrase, "English"))
            return 1;
        std::cout.write(phrase.data(), phrase.size()) << '\n';
        return 0;
    }
    if (command == "decode") {
        epee::wipeable_string bytes;
        std::string language;
        if (!crypto::ElectrumWords::words_to_bytes(line, bytes, 32, false, language)) {
            std::cout << "invalid\n";
            return 0;
        }
        if (bytes.size() != 32 || language != "English") return 1;
        for (size_t i = 0; i < bytes.size(); ++i) {
            std::cout << std::hex << std::setfill('0') << std::setw(2)
                      << static_cast<unsigned>(static_cast<unsigned char>(bytes.data()[i]));
        }
        std::cout << '\n';
        return 0;
    }
    return 1;
}
