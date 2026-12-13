#include "PR/os_time.h"
#if defined(SF64_PS3_TARGET)
#include <lv2/systime.h>
#else
#include <time.h>
#endif

OSTime osGetTime(void)
{
    u64 microseconds;
#if defined(SF64_PS3_TARGET)
    microseconds = (u64)sysGetSystemTime();
#else
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) return 0;
    microseconds = (u64)now.tv_sec * 1000000U + (u64)now.tv_nsec / 1000U;
#endif
    /* N64 OS counter runs at 46.875 MHz. */
    return (microseconds / 8U) * 375U + ((microseconds % 8U) * 375U) / 8U;
}
