#include "benchmark/ActiveClock.hpp"
#include "test_main.hpp"

using selene::benchmark::ActiveClock;
using selene_test::expect;

int main() {
    ActiveClock clock;
    clock.tick(10000, false);
    expect(clock.activeMs() == 0, "first tick only sets the reference");

    for (uint64_t t = 10250; t <= 20000; t += 250)
        clock.tick(t, false);
    expect(clock.activeMs() == 10000, "10 s of unpaused ticks count 10 s");

    for (uint64_t t = 20250; t <= 30000; t += 250)
        clock.tick(t, true);
    expect(clock.activeMs() == 10000, "paused time (overlay open, HOME menu) does not count");

    clock.tick(30250, false);
    expect(clock.activeMs() <= 10250, "resuming counts at most one tick");

    clock.tick(90250, false);
    expect(clock.activeMs() <= 10750, "a long gap (console asleep) counts at most 500 ms");

    clock.reset();
    clock.tick(5, false);
    clock.tick(255, false);
    expect(clock.activeMs() == 250, "reset starts over");
    return selene_test::finish();
}
