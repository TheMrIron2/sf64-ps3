#include "sf64_ps3/frame_clock.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    const unsigned rates[] = { 30, 50, 60, 120 };
    unsigned r, i;
    for (r = 0; r < sizeof(rates) / sizeof(rates[0]); r++) {
        Sf64FrameClock clock = { 0 };
        unsigned ticks = 0;
        /* Poll at each presentation opportunity, rounded up to microseconds. */
        for (i = 0; i < rates[r] * 10U; i++) {
            uint64_t now = ((uint64_t)i * 1000000U + rates[r] - 1U) / rates[r];
            ticks += (unsigned)sf64_frame_clock_tick(&clock, now);
        }
        assert(ticks == 300);
        assert(clock.next_tick_us == 10000000U);
    }
    {
        Sf64FrameClock clock = { 0 };
        assert(sf64_frame_clock_tick(&clock, 100));
        assert(!sf64_frame_clock_tick(&clock, 100));
        assert(sf64_frame_clock_tick(&clock, 5000000));
        assert(!sf64_frame_clock_tick(&clock, 5000000));
        assert(clock.next_tick_us > 5000000);
    }
    puts("30 Hz timing, fractional deadlines and stall recovery passed");
    return 0;
}
