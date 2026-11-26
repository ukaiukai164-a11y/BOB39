#include "board.hpp"

int main() {
    board::init_inputs();
    board::PicoBus bus;
    p1h::Oled display(bus);
    board::start_display(display);
    uint8_t previous = 0xff;
    while (true) {
        const uint8_t mask = board::down();
        if (previous != mask) {
            previous = mask;
            auto& f = display.frame;
            f.clear();
            f.line(0).text("H3 RAW GPIO");
            const char* labels[]{"LEFT  ", "ENTER ", "RIGHT "};
            for (int i = 0; i < 3; ++i)
                f.line(2+i).text(labels[i]).text((mask & (1u << i)) ? "LOW DOWN" : "HIGH UP");
            if (mask && (mask & (mask - 1))) f.line(6).text("MULTIPLE LOW");
            board::show(display);
        }
        board::wait_ms(board::poll_ms);
    }
}
