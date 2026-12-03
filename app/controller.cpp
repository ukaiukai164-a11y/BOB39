#include "controller.hpp"

namespace bob39::app {
namespace {
Format core_format(p1h::Format format) {
    // The navigation choices and the Core format identifiers describe the
    // same three formats. Check their correspondence at compile time.
    static_assert(static_cast<int>(p1h::Format::Bip39) == static_cast<int>(Format::Bip39));
    static_assert(static_cast<int>(p1h::Format::Legacy) == static_cast<int>(Format::Legacy));
    static_assert(static_cast<int>(p1h::Format::Polyseed) == static_cast<int>(Format::Polyseed));
    return static_cast<Format>(format);
}
}
unsigned Controller::goal() const { return required_rolls(core_format(format())); }
void Controller::initialize_input(p1h::Format selected) { dice_.reset(core_format(selected)); }
void Controller::clear_data() {
    dice_.clear();
    phrase_.clear();
}
p1h::Generation Controller::generate() {
    const Format target = core_format(format());
    std::uint16_t birthday = 0;
    if (target == Format::Polyseed && !encode_birthday(year(), month(), birthday))
        return p1h::Generation::Error;

    // sample consumes the full accumulator. Wipe its 32-byte destination
    // immediately after encoding, before presenting any word or failure.
    SampleBytes value{};
    const auto result = dice_.sample(value);
    const bool encoded = result == SampleResult::Accepted && encode(target, value, birthday, phrase_);
    secure_erase(value.data(), value.size());
    secure_erase(&birthday, sizeof(birthday));
    if (result == SampleResult::Rejected) return p1h::Generation::Reject;
    if (!encoded || phrase_.count != p1h::words_total(format())) return p1h::Generation::Error;
    return p1h::Generation::Success;
}
const char* Controller::word_at(int index) const {
    return word(core_format(format()), phrase_.indices[index]);
}
void Controller::emergency_stop(p1h::Oled& display) {
    lock();
    display.erase();
}
void Controller::start_banner(p1h::Frame& frame) const {
    frame.line(0).text("BOB39");
    frame.line(2).text("PHYSICAL DICE");
    frame.line(6).text("ENTER TO START");
}
} // namespace bob39::app
