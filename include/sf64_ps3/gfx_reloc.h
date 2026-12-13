#ifndef SF64_PS3_GFX_RELOC_H
#define SF64_PS3_GFX_RELOC_H

#include "sf64_ps3/address_space.h"
#include <stddef.h>
#include <stdint.h>

/* Each command is two native u32 words; it remains eight bytes on the PPU. */
typedef struct Sf64GfxRelocation {
    void *list;
    size_t command_count;
    uint32_t marker;
    uint8_t opcode;
    const void *target;
    uint32_t target_size;
} Sf64GfxRelocation;

/* Validate all records first; on failure no display-list word is changed. */
int sf64_gfx_relocate(const Sf64AddressSpace *space,
                      const Sf64GfxRelocation *records, size_t count);

#endif
