#ifndef SF64_PS3_ADDRESS_SPACE_H
#define SF64_PS3_ADDRESS_SPACE_H

#include <stdint.h>

#define SF64_ADDRESS_REGIONS 32U

typedef struct Sf64AddressRegion {
    uint32_t base;
    uint32_t size;
    void *memory;
} Sf64AddressRegion;

typedef struct Sf64AddressSpace {
    Sf64AddressRegion regions[SF64_ADDRESS_REGIONS];
    unsigned count;
} Sf64AddressSpace;

/* Mappings must not overlap or wrap the 32-bit N64 address space. */
int sf64_address_map(Sf64AddressSpace *space, uint32_t base, void *memory, uint32_t size);
const void *sf64_address_resolve(const Sf64AddressSpace *space, uint32_t address,
                                 uint32_t required, uint32_t *available);
const void *sf64_address_gfx_resolve(void *space, uint32_t address,
                                     uint32_t required, uint32_t *available);
int sf64_address_encode(const Sf64AddressSpace *space, const void *pointer,
                        uint32_t required, uint32_t *address);
void *sf64_address_segmented(const Sf64AddressSpace *space, const uint32_t segments[16],
                             uint32_t address, uint32_t required);

#endif
