#include "display.hpp"
#include <algorithm>
#include <cstring>

namespace p1h {
void clear_bytes(void* memory, size_t bytes) {
    auto* dest = static_cast<volatile uint8_t*>(memory);
    while (bytes--) *dest++ = 0;
}

void Frame::clear() {
    clear_bytes(pages_, sizeof(pages_));
    for (auto& page : pages_) page.data[0] = 0x40;
}

void Frame::pattern(uint8_t value) {
    for (auto& page : pages_) {
        page.data[0] = 0x40;
        for (int i = 1; i <= width; ++i) page.data[i] = value;
    }
}

namespace {
// Original 5x7 uppercase glyphs, expressed as five-bit scanlines.
using Glyph = uint8_t[8];
constexpr Glyph letters[] = {
    {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30}, {14,17,16,16,16,17,14},
    {30,17,17,17,17,17,30}, {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15}, {17,17,17,31,17,17,17}, {14,4,4,4,4,4,14},
    {7,2,2,2,2,18,12}, {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17}, {17,25,25,21,19,19,17}, {14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16}, {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4}, {17,17,17,17,17,17,14},
    {17,17,17,17,17,10,4}, {17,17,17,21,21,21,10}, {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31}
};
// Lowercase forms keep the spelling and case of the normative dictionaries.
constexpr Glyph lowercase[] = {
    {0,0,14,1,15,17,15},  {16,16,30,17,17,17,30}, {0,0,15,16,16,16,15},
    {1,1,15,17,17,17,15}, {0,0,14,17,31,16,14},   {6,8,8,28,8,8,8},
    {0,0,15,17,17,15,1,14},  {16,16,30,17,17,17,17}, {4,0,12,4,4,4,14},
    {2,0,6,2,2,2,18,12},    {16,16,18,20,24,20,18}, {12,4,4,4,4,4,14},
    {0,0,26,21,21,17,17}, {0,0,30,17,17,17,17},   {0,0,14,17,17,17,14},
    {0,0,30,17,17,30,16,16}, {0,0,15,17,17,15,1,1},     {0,0,22,25,16,16,16},
    {0,0,15,16,14,1,30},  {8,8,28,8,8,8,6},       {0,0,17,17,17,19,13},
    {0,0,17,17,17,10,4},  {0,0,17,17,21,21,10},   {0,0,17,10,4,10,17},
    {0,0,17,17,17,15,1,14},  {0,0,31,2,4,8,31}
};
constexpr Glyph digits[] = {
    {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14}, {14,17,1,2,4,8,31},
    {30,1,1,14,1,1,30}, {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8}, {14,17,17,14,17,17,14},
    {14,17,17,15,1,1,14}
};
constexpr Glyph space{}, dash{0,0,0,14,0,0,0}, slash{1,1,2,4,8,16,16},
    arrow{0,16,8,4,8,16,0}, dot{0,0,0,0,0,0,4}, colon{0,4,4,0,4,4,0}, fallback{14,17,1,2,4,0,4};

const Glyph& glyph(char c) {
    if (c >= 'A' && c <= 'Z') return letters[c - 'A'];
    if (c >= 'a' && c <= 'z') return lowercase[c - 'a'];
    if (c >= '0' && c <= '9') return digits[c - '0'];
    switch (c) {
    case ' ': return space;
    case '-': return dash;
    case '/': return slash;
    case '>': return arrow;
    case ':': return colon;
    case '.': return dot;
    default: return fallback;
    }
}
}

void Frame::horizontal_rule(int y) {
    if (y < 0 || y >= pages * 8) return;
    for (int x = 1; x <= width; ++x)
        pages_[y / 8].data[x] |= static_cast<uint8_t>(1u << (y % 8));
}

void Frame::glyph_at(int y, int x, char c) {
    if (y < 0 || y > (pages - 1) * 8) return;
    const int page = y / 8;
    const unsigned shift = y % 8;
    const auto& rows = glyph(c);
    for (int dx = 0; dx < 5; ++dx) {
        const int col = x + dx;
        if (col < 0 || col >= width) continue;
        uint8_t pixels = 0;
        for (int row = 0; row < 8; ++row)
            if (rows[row] & (16 >> dx)) pixels |= 1u << row;
        auto& top = pages_[page].data[1 + col];
        if (shift == 0) {
            top = pixels;
        } else {
            // Preserve pixels outside this cell on both SSD1306 pages.
            const unsigned low_mask = (1u << shift) - 1;
            top = static_cast<uint8_t>((top & low_mask) | (pixels << shift));
            auto& bottom = pages_[page + 1].data[1 + col];
            bottom = static_cast<uint8_t>((bottom & ~low_mask) | (pixels >> (8 - shift)));
        }
    }
}

void Frame::text_at(int page, int x, const char* text) {
    while (*text && x < width) {
        glyph_at(page * 8, x, *text++);
        x += glyph_pitch;
    }
}

void Frame::selected_label(int page, int center, const char* text) {
    constexpr int padding = 3;
    const size_t length = std::strlen(text);
    if (page <= 0 || page >= pages || !length || length > (width + 1 - 2 * padding) / glyph_pitch)
        return;
    const int ink_width = static_cast<int>(length) * glyph_pitch - 1;
    const int radius = ink_width / 2 + padding;
    // Long outgoing choices can travel beyond the edge before focus changes.
    center = std::clamp(center, radius, width - 1 - radius);
    const int left = center - radius, right = center + radius;
    auto* row = pages_[page].data + 1;
    auto* above = pages_[page-1].data + 1;
    // Cover any passing neighbors and keep a black gap at each visible edge.
    std::fill(row + std::max(0, left - 1), row + std::min(width, right + 2), 0);
    text_at(page, left + padding, text);
    for (int x = left; x <= right; ++x) {
        row[x] = static_cast<uint8_t>(~row[x]);
        above[x] |= 0x80; // white top padding, with bottom padding in the text page
    }
    // Nine pixels across at the top, tapering to one at the bottom.
    constexpr uint8_t triangle[]{1, 3, 7, 15, 31, 15, 7, 3, 1};
    for (int dx = -4; dx <= 4; ++dx) above[center + dx] |= triangle[dx + 4];
}

Frame::Line& Frame::Line::text(const char* string, size_t limit) {
    while (limit && *string && col_ < columns) {
        frame_.glyph_at(y_, col_++ * glyph_pitch, *string++);
        --limit;
    }
    return *this;
}

Frame::Line& Frame::Line::number(unsigned value) {
    char buffer[11]{};
    unsigned i = sizeof(buffer) - 1;
    do {
        buffer[--i] = static_cast<char>('0' + value % 10);
        value /= 10;
    } while (value);
    text(buffer + i);
    clear_bytes(buffer, sizeof(buffer));
    return *this;
}

bool Oled::initialize() {
    // Identify one configured candidate using the documented SSD1306 NOP.
    // Keep the selected address through retries; never switch displays mid-session.
    if (address_ == 0) {
        constexpr uint8_t probe[] = {0, 0xe3};
        bool low = bus_.write(0x3c, probe, sizeof(probe));
        bool high = bus_.write(0x3d, probe, sizeof(probe));
        if (low == high) return false;
        address_ = low ? 0x3c : 0x3d;
    }
    constexpr uint8_t setup[] = {
        0x00, 0xae, 0xd5, 0x80, 0xa8, 63, 0xd3, 0, 0x40, 0x8d, 0x14,
        0x20, 0, 0xa1, 0xc8, 0xda, 0x12, 0x81, 0x7f, 0xd9, 0xf1,
        0xdb, 0x30, 0xa4, 0xa6, 0x2e
    };
    return bus_.write(address_, setup, sizeof(setup));
}

bool Oled::transfer(int first_page, int last_page) {
    const uint8_t window[] = {0, 0x21, 0, 127, 0x22,
                              static_cast<uint8_t>(first_page), static_cast<uint8_t>(last_page)};
    if (!bus_.write(address_, window, sizeof(window))) return false;
    for (int i = first_page; i <= last_page; ++i) {
        const auto& page = frame.page(i);
        if (!bus_.write(address_, page.data, sizeof(page.data))) return false;
    }
    return true;
}

bool Oled::erase() {
    ready_ = false;
    frame.clear();
    attempts_ = 0;
    constexpr uint8_t on[] = {0, 0xaf};
    while (attempts_ < max_attempts) {
        ++attempts_;
        bus_.reset();
        if (initialize() && transfer(0, Frame::pages - 1) && bus_.write(address_, on, sizeof(on))) {
            ready_ = true;
            break;
        }
    }
    return ready_;
}

bool Oled::present(int first_page, int last_page) {
    if (!ready_) return false;
    ready_ = first_page >= 0 && last_page < Frame::pages && first_page <= last_page &&
             transfer(first_page, last_page);
    if (!ready_) frame.clear();
    return ready_;
}
} // namespace p1h
