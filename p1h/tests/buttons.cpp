#include "buttons.hpp"
#include "check.hpp"

using namespace p1h;
int main() {
    ButtonDriver b(25);
    auto edge = [&](unsigned mask, uint64_t t) { return b.sample(mask,t).edge; };
    CHECK(edge(2,0) == Edge::None);
    CHECK(edge(2,1000) == Edge::None); // held at boot
    CHECK(edge(0,1001) == Edge::None);
    CHECK(edge(0,1026) == Edge::None);
    CHECK(edge(2,1030) == Edge::None);
    CHECK(edge(0,1032) == Edge::None);
    CHECK(edge(2,1034) == Edge::None);
    CHECK(edge(2,1058) == Edge::None);
    Event enter = b.sample(2,1059);
    CHECK(enter.edge == Edge::Press && enter.key == Key::Enter);
    CHECK(Navigation::action(enter) == Action::Select);
    CHECK(edge(2,9000) == Edge::None);
    CHECK(edge(3,9001) == Edge::None);
    CHECK(edge(1,9050) == Edge::None);
    CHECK(edge(1,9100) == Edge::None); // rollover tail
    CHECK(edge(0,9101) == Edge::None);
    CHECK(edge(2,9105) == Edge::None); // release bounce
    CHECK(edge(0,9110) == Edge::None);
    Event release = b.sample(0,9135);
    CHECK(release.edge == Edge::Release && release.key == Key::Enter);
    CHECK(Navigation::action(release) == Action::None);
    CHECK(edge(3,9136) == Edge::None); // short chord
    CHECK(edge(0,9137) == Edge::None); // short overlap-free gap
    CHECK(edge(2,9138) == Edge::None);
    CHECK(edge(2,9163) == Edge::None);
    CHECK(edge(0,9170) == Edge::None);
    CHECK(edge(0,9195) == Edge::None);
    CHECK(edge(4,9200) == Edge::None);
    CHECK(Navigation::action(b.sample(4,9225)) == Action::Next);
    CHECK(edge(0,9230) == Edge::None);
    CHECK(edge(0,9255) == Edge::Release);
    CHECK(edge(1,9260) == Edge::None);
    CHECK(Navigation::action(b.sample(1,9285)) == Action::Previous);
}
