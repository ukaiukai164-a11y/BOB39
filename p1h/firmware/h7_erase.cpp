#include "board.hpp"
#include "../diagnostics/h7.hpp"

int main() {
    board::init_inputs();
    board::PicoBus bus;
    p1h::h7::Diagnostic diagnostic(bus, board::debounce_ms);
    while (true) {
        diagnostic.tick(board::down(), board::now_ms());
        board::led(diagnostic.led(board::now_ms()));
        board::wait_ms(board::poll_ms);
    }
}
