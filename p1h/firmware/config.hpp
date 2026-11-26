#pragma once
namespace board {
// Prototype wiring and tuning. All three buttons close to common ground.
constexpr unsigned left = 14, enter = 15, right = 16;
constexpr unsigned sda = 4, scl = 5;
constexpr unsigned i2c_baud = 400000, write_timeout_us = 20000;
constexpr unsigned debounce_ms = 25, poll_ms = 2;
}
