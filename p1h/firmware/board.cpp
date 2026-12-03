#include "board.hpp"
#include "hardware/i2c.h"
#include "pico/stdlib.h"

namespace board {
void init_inputs() {
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);
    led(false);
    constexpr unsigned pins[]{left, enter, right};
    for (const unsigned pin : pins) {
        gpio_init(pin);
        gpio_set_dir(pin, GPIO_IN);
        gpio_pull_up(pin);
    }
    wait_ms(100); // Allow the OLED module reset and button pull-ups to settle.
}
uint8_t down() {
    const uint32_t high = gpio_get_all();
    return ((high & (1u << left)) ? 0 : 1)
         | ((high & (1u << enter)) ? 0 : 2)
         | ((high & (1u << right)) ? 0 : 4);
}
void led(bool on) { gpio_put(PICO_DEFAULT_LED_PIN, on); }
uint64_t now_ms() { return time_us_64() / 1000; }
void wait_ms(unsigned ms) { sleep_ms(ms); }
[[noreturn]] void locked() {
    led(true);
    while (true) tight_loop_contents();
}
void start_display(p1h::Oled& display) {
    if (!display.erase()) locked();
}
void show(p1h::Oled& display) {
    if (!display.present()) {
        display.erase();
        locked();
    }
}
void PicoBus::reset() {
    // SDK i2c_init resets the peripheral and reconfigures the baud rate.
    i2c_init(i2c0, i2c_baud);
    gpio_set_function(sda, GPIO_FUNC_I2C);
    gpio_set_function(scl, GPIO_FUNC_I2C);
    gpio_pull_up(sda);
    gpio_pull_up(scl);
}
bool PicoBus::write(uint8_t address, const uint8_t* data, size_t size) {
    return i2c_write_timeout_us(i2c0, address, data, size, false, write_timeout_us)
           == static_cast<int>(size);
}
}
