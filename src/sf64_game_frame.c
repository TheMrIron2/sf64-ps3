#include "global.h"
#include "sf64_ps3/game_frame.h"
#include "sf64_ps3/game_gfx_reloc.h"
#include "sf64_ps3/gfx_address.h"

extern void Graphics_InitializeTask(u32 frameCount);

int sf64_game_frame_initialize(Sf64AddressSpace *space)
{
    Sf64AddressSpace trial;
    uint32_t next;
    if (!space) return -1;
    trial = *space;
    if (sf64_address_map(&trial, 0x80000000U, gGfxPools, sizeof(gGfxPools)) != 0 ||
        sf64_address_map(&trial, 0x80200000U, gFrameBuffers, sizeof(gFrameBuffers[0]) * 3U) != 0 ||
        sf64_address_map(&trial, 0x80400000U, &gZBuffer, sizeof(gZBuffer)) != 0 ||
        sf64_address_map(&trial, 0x80600000U, gTextureRenderBuffer, 0x3c40U * sizeof(u16)) != 0 ||
        sf64_game_gfx_initialize(&trial, gSegments, 0x80800000U, &next) != 0) return -1;
    *space = trial;
    sf64_game_gfx_bind(space, gSegments);
    Graphics_InitializeTask(0);
    return 0;
}
