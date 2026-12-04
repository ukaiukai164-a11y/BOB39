#pragma once

#include "core/codec.hpp"
#include "core/dice.hpp"
#include "session_ui.hpp"

namespace bob39::app {
// Only this provider is linked into the generator. The controller exclusively
// owns the accumulator during input and the word indices while viewing.
class Controller final : public p1h::SessionUi {
public:
    unsigned count() const override { return dice_.count(); }
    unsigned last() const override { return dice_.last(); }
    bool can_undo() const override { return dice_.can_undo(); }
    unsigned goal() const override;
    // A fatal platform error may interrupt an active session. Clear local
    // state before any attempt to touch the bus and permanently block input.
    void emergency_stop(p1h::Oled& display);
private:
    void initialize_input(p1h::Format format) override;
    bool append(unsigned face) override { return dice_.append(static_cast<int>(face)); }
    bool undo() override { return dice_.undo(); }
    void clear_data() override;
    p1h::Generation generate() override;
    const char* word_at(int index) const override;
    void start_banner(p1h::Frame& frame) const override;
    const char* count_label() const override { return "ROLLS "; }
    const char* words_label() const override { return " WORDS"; }
    DiceAccumulator dice_;
    Phrase phrase_;
};
} // namespace bob39::app
