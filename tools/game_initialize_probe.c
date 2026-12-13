#include "global.h"
#include "sf64dma.h"
#include "sf64_ps3/game_io.h"
#include "sf64_ps3/game_loader.h"
#include "sf64_ps3/game_frame.h"
#include "sf64_ps3/gfx_address.h"
#include <assert.h>
#include <stdio.h>

extern void Load_RomFile(void *vrom, void *destination, ptrdiff_t size);
extern void Graphics_InitializeTask(u32 frameCount);

static uint32_t crc32(const unsigned char *data, size_t length)
{
    uint32_t crc = 0xffffffffU;
    size_t i;
    int bit;
    for (i = 0; i < length; i++) {
        crc ^= data[i];
        for (bit = 0; bit < 8; bit++) crc = (crc >> 1) ^ ((0U - (crc & 1U)) & 0xedb88320U);
    }
    return ~crc;
}
int main(int argc, char **argv)
{
    Sf64AddressSpace address_space = {0};
    uint32_t encoded;
    const unsigned char *radio;
    unsigned char expected[12];
    size_t length;
    FILE *file;
    uint32_t crc;
    assert(argc == 3 && sf64_game_rom_mount(argv[1]) == 0);
    Game_Initialize();
    assert(gGameState == GSTATE_BOOT && gGameStandby && gSceneId == SCENE_LOGO);
    assert(gFovY == 45.0f && gProjectNear == 10.0f && gProjectFar == 12800.0f);
    assert((uintptr_t)gDmaTable[54].vRomAddress == 0x00de5d50U);
    assert((uintptr_t)gDmaTable[54].pRom.start == 0x00b47970U && gDmaTable[54].compFlag == 1);
    assert(gDmaTable[64].pRom.end == NULL);
    radio = sf64_game_loader_radio(&length);
    assert(radio && length == 0xe510U);
    file = fopen(argv[2], "rb");
    assert(file && fseek(file, 54 * 12, SEEK_SET) == 0 && fread(expected, 1, 12, file) == 12);
    assert(fclose(file) == 0);
    crc = (uint32_t)expected[8] << 24 | (uint32_t)expected[9] << 16 |
          (uint32_t)expected[10] << 8 | expected[11];
    assert(crc32(radio, length) == crc);
    {
        static unsigned char buffer[0xe510];
        Load_RomFile((void *)(uintptr_t)0x00de5d50U, buffer, sizeof(buffer));
        assert(crc32(buffer, sizeof(buffer)) == crc);
    }
    assert(sf64_game_frame_initialize(&address_space) == 0);
    assert(gGfxPool == &gGfxPools[0] && gMasterDisp == gGfxPool->masterDL);
    assert(gGfxMtx == gGfxPool->mtx && gViewport == gGfxPool->viewports);
    assert(gFrameBuffer == &gFrameBuffers[0] && gGfxMatrix && gCalcMatrix);
    assert(sf64_game_gfx_try_address((uintptr_t)gMasterDisp, &encoded) == 0);
    assert(sf64_address_resolve(&address_space, encoded, sizeof(Gfx), NULL) == gMasterDisp);
    gSPSegment(gUnkDisp1++, 0, 0);
    gSPDisplayList(gMasterDisp++, gGfxPool->unkDL1);
    assert(sf64_address_resolve(&address_space, gGfxPool->masterDL[0].words.w1,
                                sizeof(Gfx), NULL) == gGfxPool->unkDL1);
    Graphics_InitializeTask(1);
    assert(gGfxPool == &gGfxPools[1] && gFrameBuffer == &gFrameBuffers[1]);
    assert(gMasterDisp == gGfxPool->masterDL && gUnkDisp1 == gGfxPool->unkDL1);
    sf64_game_loader_shutdown();
    sf64_game_rom_unmount();
    puts("original Game_Initialize and Graphics_InitializeTask passed with real ROM assets");
    return 0;
}
