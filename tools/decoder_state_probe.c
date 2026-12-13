#include "n64ps3/gfx_f3dex1.h"
#include "sf64_ps3/address_space.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static u8 memory[256];
static u8 commands[256];
static unsigned count;
static unsigned triangles;

static void word(u8 *p, u32 value)
{
    p[0] = (u8)(value >> 24); p[1] = (u8)(value >> 16);
    p[2] = (u8)(value >> 8); p[3] = (u8)value;
}
static void command(u32 a, u32 b)
{
    word(commands + count, a); word(commands + count + 4, b); count += 8;
}
static int check(void *ctx, const N64ps3GfxF3dex1Vertex *a,
                 const N64ps3GfxF3dex1Vertex *b, const N64ps3GfxF3dex1Vertex *c)
{
    const unsigned *expected = ctx;
    (void)b; (void)c;
    assert(a->texture_enabled && a->texture_data == memory + 128);
    assert(a->texture_width == 1 && a->texture_height == 1);
    assert(a->texture_point_filter);
    assert(a->depth_compare == (expected[triangles] & 1U));
    assert(a->depth_write == ((expected[triangles] >> 1) & 1U));
    assert(!!(a->geometry_mode & N64PS3_GFX_F3DEX1_GEOMETRY_ZBUFFER) == (triangles < 4));
    triangles++;
    return 0;
}
int main(void)
{
    unsigned alias;
    const unsigned expected[] = { 3, 1, 2, 0, 2 };
    for (alias = 0; alias < 2; alias++) {
        N64ps3GfxTask task;
        Sf64AddressSpace space = {0};
        N64ps3GfxF3dex1Stats stats;
        unsigned i;
        count = triangles = 0;
        memset(memory, 0, sizeof(memory));
        memory[128] = memory[129] = 255;
        /* Original F3DEX1 MOVEWORD segment and VTX encodings */
        command(0xbc001806U, 0x80000080U);
        command(0x04000c2fU, 0x80000000U);
        command(0xb7000000U, 1U);
        command(alias ? 0xd7000001U : 0xbb000001U, 0xffffffffU);
        command(alias ? 0xe3000c02U : 0xba000c02U, 0U);
        command(0xfd100000U, 0x06000000U);
        command(0xf5100000U, 0U);
        command(0xf3000000U, 0U);
        command(0xf2000000U, 0U);
        for (i = 0; i < 4; i++) {
            command(0xb900031dU, ((expected[i] & 1U) ? 0x10U : 0U) |
                                      ((expected[i] & 2U) ? 0x20U : 0U));
            command(0xbf000000U, 0x00000204U);
        }
        command(0xb6000000U, 1U);
        command(0xb900031dU, 0x30U);
        command(0xbf000000U, 0x00000204U);
        command(0xb8000000U, 0U);
        memset(&task, 0, sizeof(task));
        task.kind = N64PS3_GFX_TASK_DISPLAY_LIST;
        assert(sf64_address_map(&space, 0x80000000U, memory, sizeof(memory)) == 0);
        task.address_resolver = sf64_address_gfx_resolve;
        task.address_resolver_user_data = &space;
        task.display_list = commands; task.display_list_size_bytes = count;
        assert(n64ps3_gfx_decode_f3dex1(&task, check, (void *)expected, &stats) == N64PS3_GFX_F3DEX1_OK);
        assert(triangles == 5 && stats.unsupported_command_count == 0);
        space.regions[0].size = 32;
        assert(n64ps3_gfx_decode_f3dex1(&task, check, (void *)expected, &stats) == N64PS3_GFX_F3DEX1_ADDRESS_UNMAPPED);
    }
    puts("F3DEX1 original/harness state commands and independent Z flags passed");
    return 0;
}
