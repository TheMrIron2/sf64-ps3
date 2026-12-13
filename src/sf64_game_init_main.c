#include "global.h"
#include "sf64_ps3/game_io.h"
#include "sf64_ps3/game_loader.h"
#include "sf64_ps3/game_frame.h"
#include <stdio.h>
#include <sys/process.h>

SYS_PROCESS_PARAM(1001, 0x100000);

int main(int argc, char **argv)
{
    const char *rom = argc > 1 ? argv[1] : "/app_home/baserom.us.rev1.z64";
    static Sf64AddressSpace address_space;
    size_t radio_size;
    const void *radio;
    printf("[sf64-engine] mounting ROM: %s\n", rom);
    if (sf64_game_rom_mount(rom) != 0) {
        printf("[sf64-engine] cannot open big-endian ROM\n");
        return 1;
    }
    Game_Initialize();
    radio = sf64_game_loader_radio(&radio_size);
    printf("[sf64-engine] original Game_Initialize: state=%d scene=%d standby=%u radio=%lu bytes\n",
           (int)gGameState, (int)gSceneId, (unsigned)gGameStandby,
           (unsigned long)radio_size);
    if (!radio || radio_size != 0xe510U || gGameState != GSTATE_BOOT || !gGameStandby) {
        printf("[sf64-engine] initial state validation failed\n");
        sf64_game_loader_shutdown();
        sf64_game_rom_unmount();
        return 1;
    }
    if (sf64_game_frame_initialize(&address_space) != 0 ||
        gGfxPool != &gGfxPools[0] || gMasterDisp != gGfxPool->masterDL) {
        printf("[sf64-engine] graphics pool initialization failed\n");
        sf64_game_loader_shutdown();
        sf64_game_rom_unmount();
        return 1;
    }
    printf("[sf64-engine] original graphics pool and static relocations initialized\n");
    sf64_game_loader_shutdown();
    sf64_game_rom_unmount();
    printf("[sf64-engine] initialization probe passed\n");
    return 0;
}
