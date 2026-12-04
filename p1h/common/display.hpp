#pragma once
#include <cstddef>
#include <cstdint>

namespace p1h {

void clear_bytes(void* memory, size_t bytes);

class Frame {
public:
    static constexpr int width = 128, pages = 8, columns = 21;
    // Each physical page owns its I2C data control byte. No pixel staging copy.
    static constexpr int glyph_pitch = 6;
    struct Page { uint8_t data[1 + width]{}; };
    const Page& page(int index) const { return pages_[index]; }
    void clear();
    void pattern(uint8_t value);
    // Positions use pixels; glyphs crossing either edge are clipped.
    void text_at(int page, int x, const char* text);
    // One-line choice with a filled pointer on the page above (1..20 glyphs).
    void selected_label(int page, int center, const char* text);
    void horizontal_rule(int y);
    class Line {
    public:
        Line(Frame& frame, int y) : frame_(frame), y_(y) {}
        Line& text(const char* string, size_t limit = columns);
        Line& number(unsigned value);
    private:
        Frame& frame_;
        int y_, col_{};
    };
    Line line_at_y(int y) { return Line(*this, y); }
    Line line(int page) { return line_at_y(page * 8); }
private:
    void glyph_at(int y, int x, char c);
    Page pages_[pages]{};
};

// Each call performs one complete write terminated by STOP. Short writes and
// timeouts are failures. Hardware implements a deadline for each transaction.
class DisplayBus {
public:
    virtual void reset() = 0;
    virtual bool write(uint8_t address, const uint8_t* data, size_t size) = 0;
protected:
    ~DisplayBus() = default;
};

class Oled {
public:
    explicit Oled(DisplayBus& bus) : bus_(bus) {}
    // Boot, disposal and recovery share the exact same gate.
    bool erase();
    bool present(int first_page = 0, int last_page = Frame::pages - 1);
    bool ready() const { return ready_; }
    uint8_t address() const { return address_; }
    unsigned attempts() const { return attempts_; }
    Frame frame;
    static constexpr unsigned max_attempts = 3;
private:
    bool initialize();
    bool transfer(int first_page, int last_page);
    DisplayBus& bus_;
    uint8_t address_{};
    unsigned attempts_{};
    bool ready_{};
};
} // namespace p1h
