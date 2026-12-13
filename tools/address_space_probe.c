#include "sf64_ps3/address_space.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Sf64AddressSpace space = {0};
    unsigned char first[128], second[64];
    uint32_t segments[16] = {0}, address = 0, available = 0;
    assert(sf64_address_map(&space, 0x1000, first, sizeof(first)) == 0);
    assert(sf64_address_map(&space, 0x2000, second, sizeof(second)) == 0);
    assert(sf64_address_map(&space, 0x107f, second, 1) != 0);
    assert(sf64_address_map(&space, 0x3000, first + 1, 8) != 0);
    assert(sf64_address_map(&space, 0xfffffff0U, second, 32) != 0);
    assert(sf64_address_gfx_resolve(&space, 0x1020, 16, &available) == first + 32);
    assert(available == 96);
    assert(!sf64_address_resolve(&space, 0x107f, 2, &available) && available == 0);
    assert(sf64_address_encode(&space, first + 127, 1, &address) == 0 && address == 0x107f);
    assert(sf64_address_encode(&space, first + 127, 2, &address) != 0);
    segments[6] = 0x1000;
    assert(sf64_address_segmented(&space, segments, 0x06000020, 1) == first + 32);
    assert(!sf64_address_segmented(&space, segments, 0x06000080, 1));
    segments[6] = 0xfffffff0U;
    assert(!sf64_address_segmented(&space, segments, 0x06000020, 1));
    assert(!sf64_address_segmented(&space, segments, 0x10000000, 1));
    puts("N64 address mapping, segmentation and bounds passed");
    return 0;
}
