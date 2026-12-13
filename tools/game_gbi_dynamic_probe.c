#include "gfx.h"
#include "sf64_ps3/gfx_address.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    unsigned char data[128] = {0};
    Sf64AddressSpace space = {0};
    uint32_t segments[16] = {0};
    Gfx list[8];
    Gfx *cursor = list;
    assert(sf64_address_map(&space, 0x81000000U, data, sizeof(data)) == 0);
    segments[6] = 0x81000000U;
    sf64_game_gfx_bind(&space, segments);
    gSPVertex(cursor++, data + 16, 3, 0);
    gSPDisplayList(cursor++, (void *)(uintptr_t)0x06000020U);
    gSPMatrix(cursor++, data + 32, G_MTX_MODELVIEW | G_MTX_LOAD);
    gDPSetTextureImage(cursor++, G_IM_FMT_RGBA, G_IM_SIZ_16b, 1, data + 48);
    gSPSegment(cursor++, 6, data);
    gSPSegment(cursor++, 0, 0);
    assert(cursor - list == 6);
    assert(list[0].words.w1 == 0x81000010U);
    assert(list[1].words.w1 == 0x06000020U);
    assert(list[2].words.w1 == 0x81000020U);
    assert(list[3].words.w1 == 0x81000030U);
    assert(list[4].words.w1 == 0x81000000U);
    assert(list[5].words.w1 == 0);
    assert(K0_TO_PHYS(data + 16) == 0x81000010U);
    assert(SEGMENTED_TO_VIRTUAL((void *)(uintptr_t)0x06000020U) == data + 32);
    assert(SEGMENTED_TO_VIRTUAL(data + 48) == data + 48);
    assert(SEGMENTED_TO_VIRTUAL(NULL) == NULL);
    puts("dynamic original GBI macros encode native and segmented addresses");
    return 0;
}
