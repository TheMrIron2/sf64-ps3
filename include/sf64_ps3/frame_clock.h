#ifndef SF64_PS3_FRAME_CLOCK_H
#define SF64_PS3_FRAME_CLOCK_H

#include <stdint.h>

typedef struct Sf64FrameClock {
    uint64_t next_tick_us;
    unsigned remainder;
    int initialized;
} Sf64FrameClock;

/* One 30 Hz tick per call; late frames resynchronize instead of replaying input. */
int sf64_frame_clock_tick(Sf64FrameClock *clock, uint64_t now_us);

#endif
