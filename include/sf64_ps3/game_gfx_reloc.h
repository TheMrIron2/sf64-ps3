#ifndef SF64_PS3_GAME_GFX_RELOC_H
#define SF64_PS3_GAME_GFX_RELOC_H

#include "sf64_ps3/gfx_reloc.h"

/* Enumerate every target so the platform can register its backing memory. */
const Sf64GfxRelocation *sf64_game_gfx_relocations(unsigned group, size_t *count);
#define SF64_GAME_GFX_RELOCATION_GROUPS 4U

/* Reserve virtual addresses for targets not already covered by a mapping. */
int sf64_game_gfx_map_static_targets(Sf64AddressSpace *space, uint32_t base,
                                     uint32_t *next_base);

/* Call once after the address space has been mapped and before game drawing. */
int sf64_game_gfx_relocate_all(const Sf64AddressSpace *space);

/* Register static data, relocate and bind the live segment table once at boot. */
int sf64_game_gfx_initialize(Sf64AddressSpace *space, const uint32_t segments[16],
                             uint32_t static_base, uint32_t *next_base);

#endif
