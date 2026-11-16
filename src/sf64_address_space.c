#include "sf64_ps3/address_space.h"

#include <stddef.h>
#include <stdint.h>

int sf64_address_map(Sf64AddressSpace *space, uint32_t base, void *memory, uint32_t size)
{
    uint64_t end = (uint64_t)base + size;
    uintptr_t native = (uintptr_t)memory;
    unsigned i;
    if (!space || !memory || !size || end > UINT64_C(0x100000000) ||
        size > UINTPTR_MAX - native || space->count >= SF64_ADDRESS_REGIONS) return -1;
    for (i = 0; i < space->count; i++) {
        const Sf64AddressRegion *r = &space->regions[i];
        uintptr_t other = (uintptr_t)r->memory;
        if ((uint64_t)base < (uint64_t)r->base + r->size && r->base < end) return -1;
        if (native < other + r->size && other < native + size) return -1;
    }
    space->regions[space->count++] = (Sf64AddressRegion){ base, size, memory };
    return 0;
}

const void *sf64_address_resolve(const Sf64AddressSpace *space, uint32_t address,
                                 uint32_t required, uint32_t *available)
{
    unsigned i;
    if (available) *available = 0;
    if (!space) return NULL;
    for (i = 0; i < space->count; i++) {
        const Sf64AddressRegion *r = &space->regions[i];
        uint32_t offset;
        if (address < r->base) continue;
        offset = address - r->base;
        if (offset >= r->size || required > r->size - offset) continue;
        if (available) *available = r->size - offset;
        return (const uint8_t *)r->memory + offset;
    }
    return NULL;
}

const void *sf64_address_gfx_resolve(void *space, uint32_t address,
                                     uint32_t required, uint32_t *available)
{
    return sf64_address_resolve(space, address, required, available);
}

int sf64_address_encode(const Sf64AddressSpace *space, const void *pointer,
                        uint32_t required, uint32_t *address)
{
    uintptr_t p = (uintptr_t)pointer;
    unsigned i;
    if (!space || !pointer || !address) return -1;
    for (i = 0; i < space->count; i++) {
        const Sf64AddressRegion *r = &space->regions[i];
        uintptr_t base = (uintptr_t)r->memory;
        uintptr_t offset;
        if (p < base) continue;
        offset = p - base;
        if (offset >= r->size || required > r->size - offset) continue;
        *address = r->base + (uint32_t)offset;
        return 0;
    }
    return -1;
}

void *sf64_address_segmented(const Sf64AddressSpace *space, const uint32_t segments[16],
                             uint32_t address, uint32_t required)
{
    uint32_t segment = address >> 24;
    uint64_t physical;
    if (!segments || segment >= 16U) return NULL;
    physical = (uint64_t)segments[segment] + (address & 0xffffffU);
    if (physical > UINT32_MAX) return NULL;
    return (void *)sf64_address_resolve(space, (uint32_t)physical, required, NULL);
}
