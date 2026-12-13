#ifndef SF64_PS3_GAME_MACROS_H
#define SF64_PS3_GAME_MACROS_H

#include "libultra/ultra64.h"
#include "macros.h"
#include "sf64_ps3/gfx_address.h"

/* Native PPU addresses are translated through the bound game address space. */
#undef K0_TO_PHYS
#define K0_TO_PHYS(pointer) sf64_game_gfx_address((uintptr_t)(pointer))
#undef SEGMENTED_TO_VIRTUAL
#define SEGMENTED_TO_VIRTUAL(address) sf64_game_virtual_address((uintptr_t)(address))
#undef SEGMENTED_TO_VIRTUAL_JP
#define SEGMENTED_TO_VIRTUAL_JP(address) sf64_game_virtual_address((uintptr_t)(address))

#endif
