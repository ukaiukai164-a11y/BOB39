#include <cstdint>

#include "../../firmware/config.hpp"
#include "hardware/structs/watchdog.h"
#include "hardware/watchdog.h"
#include "pico/stdlib.h"

namespace {
constexpr std::uint32_t marker = 0xb039a55a;
volatile std::uint32_t public_bss_probe;

void pulse(unsigned count) {
    for (unsigned i = 0; i < count; ++i) {
        gpio_put(PICO_DEFAULT_LED_PIN, true);
        sleep_ms(150);
        gpio_put(PICO_DEFAULT_LED_PIN, false);
        sleep_ms(150);
    }
    sleep_ms(800);
}
}

int main() {
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);
    gpio_init(board::enter);
    gpio_pull_up(board::enter);

    const bool bss_cleared = public_bss_probe == 0;
    const bool armed_by_probe = watchdog_hw->scratch[0] == marker;
    const bool timer_reset = watchdog_hw->reason == WATCHDOG_REASON_TIMER_BITS &&
                             watchdog_enable_caused_reboot();
    watchdog_hw->scratch[0] = 0;

    if (!bss_cleared || (armed_by_probe && !timer_reset)) {
        while (true) pulse(3);
    }
    if (armed_by_probe && timer_reset) {
        while (true) pulse(2);
    }

    public_bss_probe = marker;
    // Single flashes indicate a live nonzero control before either reset.
    do {
        pulse(1);
    } while (gpio_get(board::enter));
    gpio_put(PICO_DEFAULT_LED_PIN, true);
    watchdog_hw->scratch[0] = marker;
    watchdog_enable(2000, false);
    while (true) tight_loop_contents();
}
