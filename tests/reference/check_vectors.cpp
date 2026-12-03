// Replay tracked public dice and compare every intermediate and displayed word.
#include "core/codec.hpp"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <set>
#include <sstream>
#include <string>

namespace {
bool check(const std::string& line, std::string& id, std::string& format_name) {
    std::istringstream fields(line);
    std::string faces, sample_hex;
    unsigned year, month, expected_birthday;
    if (!(fields >> id >> format_name >> year >> month >> expected_birthday >> faces >> sample_hex))
        return false;

    bob39::Format format;
    unsigned count;
    if (format_name == "bip39") {
        format = bob39::Format::Bip39;
        count = 24;
    } else if (format_name == "legacy") {
        format = bob39::Format::Legacy;
        count = 25;
    } else if (format_name == "polyseed") {
        format = bob39::Format::Polyseed;
        count = 16;
    } else return false;

    std::uint16_t birthday = 0;
    if (format == bob39::Format::Polyseed && !bob39::encode_birthday(year, month, birthday))
        return false;
    if (birthday != expected_birthday || faces.size() != bob39::required_rolls(format)) return false;
    bob39::DiceAccumulator dice(format);
    for (char face : faces) {
        if (!dice.append(face - '0')) return false;
    }
    bob39::SampleBytes sample{};
    if (dice.sample(sample) != bob39::SampleResult::Accepted) return false;
    std::ostringstream hex;
    hex << std::hex << std::setfill('0');
    for (auto byte : sample) hex << std::setw(2) << unsigned(byte);
    if (hex.str() != sample_hex) return false;

    bob39::Phrase result;
    if (!bob39::encode(format, sample, birthday, result) || result.count != count) return false;
    for (unsigned i = 0; i < count; ++i) {
        unsigned expected_index;
        if (!(fields >> expected_index) || result.indices[i] != expected_index) return false;
    }
    for (unsigned i = 0; i < count; ++i) {
        std::string expected_word;
        const auto* actual = bob39::word(format, result.indices[i]);
        if (!(fields >> expected_word) || !actual || expected_word != actual) return false;
    }
    std::string trailing;
    return !(fields >> trailing);
}
}

int main(int argc, char** argv) {
    if (argc != 2) return 1;
    std::ifstream file(argv[1]);
    if (!file) return 1;
    std::set<std::string> ids;
    unsigned bip = 0, legacy = 0, poly = 0;
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty() && line[0] == '#') continue;
        std::string id, format;
        if (!check(line, id, format) || !ids.insert(id).second) {
            std::cerr << "Reference mismatch at fixture " << id << '\n';
            return 1;
        }
        if (format == "bip39") ++bip;
        else if (format == "legacy") ++legacy;
        else ++poly;
    }
    if (!file.eof() || bip != 8 || legacy != 5 || poly != 6) return 1;
    std::cout << ids.size() << " public dice-to-word vectors matched\n";
}
