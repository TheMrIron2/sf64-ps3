#ifndef SF64_PS3_GFX_ADDRESS_H
#define SF64_PS3_GFX_ADDRESS_H

#include "sf64_ps3/address_space.h"
#include <stdint.h>

/* Bind the address space and the engine's live 16-entry segment table. */
void sf64_game_gfx_bind(const Sf64AddressSpace *space, const uint32_t segments[16]);
int sf64_game_gfx_try_address(uintptr_t value, uint32_t *address);
/* For command macros: terminate immediately on an unmapped non-null address. */
uint32_t sf64_game_gfx_address(uintptr_t value);
/* Resolve a registered native, direct N64, or segmented address. */
void *sf64_game_virtual_address(uintptr_t value);

#endif
