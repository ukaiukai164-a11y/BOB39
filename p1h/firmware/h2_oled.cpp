#include "board.hpp"

int main() {
    board::init_inputs();
    board::PicoBus bus;
    p1h::Oled display(bus);
    board::start_display(display);
    while (true) {
        auto& f = display.frame;
        f.line(0).text("BOB39 P1-H");
        f.line(2).text("H2 OLED 128X64");
        f.line(4).text("0123456789");
        f.line(6).text("I2C 0X").text(display.address() == 0x3c ? "3C" : "3D");
        board::show(display);
        board::wait_ms(2500);
        f.pattern(0xff);
        board::show(display);
        board::wait_ms(500);
        board::start_display(display);
        board::wait_ms(1000);
    }
}
