#include "sf64_ps3/frame_clock.h"

int sf64_frame_clock_tick(Sf64FrameClock *clock, uint64_t now_us)
{
    if (!clock->initialized) {
        clock->next_tick_us = now_us;
        clock->initialized = 1;
    }
    if (now_us < clock->next_tick_us) {
        return 0;
    }
    if (now_us - clock->next_tick_us >= 33334U) {
        clock->next_tick_us = now_us;
        clock->remainder = 0;
    }
    clock->next_tick_us += 33333U;
    clock->remainder += 10U;
    if (clock->remainder >= 30U) {
        clock->next_tick_us++;
        clock->remainder -= 30U;
    }
    return 1;
}
