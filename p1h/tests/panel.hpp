#pragma once
#include "check.hpp"
#include "display.hpp"
#include <algorithm>
#include <array>
#include <cstring>

namespace p1h::test {
class Panel final : public DisplayBus {
public:
    Panel() { ram.fill(0xa5); }
    void reset() override { ++resets; } // peripheral reset does not clear the display
    bool write(uint8_t address, const uint8_t* data, size_t len) override {
        ++writes;
        if (address == 0x3c && !low) return false;
        if (address == 0x3d && !high) return false;
        CHECK(address == 0x3c || address == 0x3d);
        CHECK(len >= 2);
        if (data[0] == 0x40) {
            CHECK(len == 129 && offset <= 896 && window);
            const bool nonzero = !std::all_of(data+1,data+len,[](uint8_t b){ return b == 0; });
            if (nonzero && reject_nonzero) return false;
            if (nonzero && fail_drawing_once) {
                fail_drawing_once = false;
                return false;
            }
            if (static_cast<int>(offset/128) == fail_page) {
                if (once) fail_page = -1;
                return false;
            }
            std::copy(data+1,data+len,ram.begin()+offset);
            offset += 128;
            if (offset == ram.size()) window = false;
            return true;
        }
        CHECK(data[0] == 0);
        switch (data[1]) {
        case 0xe3: return true; // NOP address probe
        case 0xae: { // init, including horizontal addressing for the continuous window
            on = false;
            const uint8_t horizontal[]{0x20,0};
            CHECK(std::search(data+2,data+len,horizontal,horizontal+2) != data+len);
            return !fail_init;
        }
        case 0x21: {
            const uint8_t expected[]{0,0x21,0,127,0x22,0,7};
            CHECK(len == sizeof(expected) && std::memcmp(data,expected,len) == 0);
            offset = 0;
            window = true;
            return !fail_window;
        }
        case 0xaf:
            CHECK(offset == 1024 && !window);
            CHECK(std::all_of(ram.begin(),ram.end(),[](uint8_t b){ return b == 0; }));
            if (fail_on) return false;
            on = true;
            ++full_clears;
            return true;
        default: CHECK(false);
        }
        return false;
    }
    std::array<uint8_t,1024> ram;
    size_t offset{};
    int resets{}, writes{}, full_clears{}, fail_page{-1};
    bool on{true}, low{true}, high{}, window{}, once{};
    bool fail_init{}, fail_window{}, fail_on{}, reject_nonzero{}, fail_drawing_once{};
};
} // namespace p1h::test
