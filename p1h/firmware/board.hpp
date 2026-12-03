#pragma once
#include "buttons.hpp"
#include "config.hpp"
#include "display.hpp"

namespace board {
void init_inputs();
uint8_t down();
void led(bool on);
uint64_t now_ms();
void wait_ms(unsigned ms);
[[noreturn]] void locked();
void start_display(p1h::Oled& display);
void show(p1h::Oled& display);

class PicoBus final : public p1h::DisplayBus {
public:
    void reset() override;
    bool write(uint8_t address, const uint8_t* data, size_t size) override;
};
}
