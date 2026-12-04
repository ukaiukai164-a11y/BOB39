#pragma once
#include "session_ui.hpp"

namespace p1h {
enum class Profile { ShortUI, Timer, Full };
const char* dummy_word(int index);
WordPage word_page(Format format, int page_number);
int word_pages(Format format);

// Public stand-in for the input boundary. It retains only the progress and
// the most recent display/undo information; it performs no entropy arithmetic.
struct DemoProgress {
    unsigned count{}, last{}, previous{};
    bool undoable{};
    void append(unsigned face);
    void undo();
};

class SessionController final : public SessionUi {
public:
    explicit SessionController(Profile profile) : profile_(profile) {}
    using SessionUi::display_fault;
    using SessionUi::lock;
    using SessionUi::erase_result;
    unsigned goal() const override;
    unsigned count() const override { return progress_.count; }
    unsigned last() const override { return progress_.last; }
    bool can_undo() const override { return progress_.undoable; }
    const DemoProgress& progress() const { return progress_; }
private:
    void on_start(uint64_t now_ms) override;
    void initialize_input(Format) override {}
    bool append(unsigned face) override { progress_.append(face); return true; }
    bool undo() override { progress_.undo(); return true; }
    void clear_data() override { clear_bytes(&progress_, sizeof(progress_)); }
    Generation generate() override { return Generation::Success; }
    const char* word_at(int index) const override { return dummy_word(index); }
    void start_banner(Frame& frame) const override;
    const char* count_label() const override { return "DUMMY "; }
    const char* words_label() const override { return " DUMMY WORDS"; }
    Profile profile_;
    DemoProgress progress_{};
};
}
