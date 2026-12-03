#include "board.hpp"

int main() {
    board::init_inputs();
    board::PicoBus bus;
    p1h::Oled display(bus);
    board::start_display(display);
    p1h::ButtonDriver driver(board::debounce_ms);
    unsigned presses = 0, releases = 0;
    bool first = true;
    while (true) {
        const p1h::Event event = driver.sample(board::down(), board::now_ms());
        if (first || event.edge != p1h::Edge::None) {
            first = false;
            auto& f = display.frame;
            f.clear();
            f.line(0).text("H4 DEBOUNCE");
            f.line(1).number(board::debounce_ms).text(" MS");
            if (event.edge != p1h::Edge::None) {
                const char* name = event.key == p1h::Key::Left ? "LEFT" :
                                   event.key == p1h::Key::Right ? "RIGHT" : "ENTER";
                if (event.edge == p1h::Edge::Press) ++presses;
                else ++releases;
                f.line(3).text(name).text(event.edge == p1h::Edge::Press ? " PRESS" : " RELEASE");
            }
            f.line(5).text("PRESSES ").number(presses);
            f.line(6).text("RELEASES ").number(releases);
            board::show(display);
        }
        board::wait_ms(board::poll_ms);
    }
}
