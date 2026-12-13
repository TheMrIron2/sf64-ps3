#include "sf64_ps3/gfx_address.h"
#include <stdio.h>
#include <stdlib.h>

static const Sf64AddressSpace *s_space;
static const uint32_t *s_segments;

void sf64_game_gfx_bind(const Sf64AddressSpace *space, const uint32_t segments[16])
{
    s_space = space;
    s_segments = segments;
}

int sf64_game_gfx_try_address(uintptr_t value, uint32_t *address)
{
    uint32_t v;
    if (!address) return -1;
    if (value == 0) { *address = 0; return 0; }
    if (!s_space) return -1;
    if (sf64_address_encode(s_space, (const void *)value, 1, address) == 0) return 0;
    if (value > UINT32_MAX) return -1;
    v = (uint32_t)value;
    if (sf64_address_resolve(s_space, v, 1, NULL) ||
        ((v >> 24) < 16U && s_segments &&
         sf64_address_segmented(s_space, s_segments, v, 1))) {
        *address = v;
        return 0;
    }
    return -1;
}

uint32_t sf64_game_gfx_address(uintptr_t value)
{
    uint32_t address;
    if (sf64_game_gfx_try_address(value, &address) != 0) {
        fprintf(stderr, "sf64: unmapped graphics address 0x%llx\n", (unsigned long long)value);
        abort();
    }
    return address;
}

void *sf64_game_virtual_address(uintptr_t value)
{
    uint32_t encoded;
    const void *resolved = NULL;
    if (value == 0) return NULL;
    if (s_space && sf64_address_encode(s_space, (const void *)value, 1, &encoded) == 0)
        return (void *)value;
    if (value <= UINT32_MAX && s_space) {
        uint32_t v = (uint32_t)value;
        if ((v >> 24) < 16U && s_segments)
            resolved = sf64_address_segmented(s_space, s_segments, v, 1);
        if (!resolved) resolved = sf64_address_resolve(s_space, v, 1, NULL);
    }
    if (!resolved) {
        fprintf(stderr, "sf64: unmapped game address 0x%llx\n", (unsigned long long)value);
        abort();
    }
    return (void *)resolved;
}
