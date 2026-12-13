#include "sf64_ps3/game_gfx_reloc.h"
#include "sf64_ps3/gfx_address.h"
#include "n64ps3/gfx_f3dex1.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

extern uint32_t D_Gfx_800D94D0[];

static void be32(unsigned char *p, uint32_t v)
{
    p[0] = (unsigned char)(v >> 24); p[1] = (unsigned char)(v >> 16);
    p[2] = (unsigned char)(v >> 8); p[3] = (unsigned char)v;
}

static int check_original_triangle(void *user, const N64ps3GfxF3dex1Vertex *a,
                                   const N64ps3GfxF3dex1Vertex *b,
                                   const N64ps3GfxF3dex1Vertex *c)
{
    unsigned *count = user;
    assert(a->x == 10 && a->y == 5 && b->x == 0 && b->y == 0);
    assert(c->x == 10 && c->y == -5);
    (*count)++;
    return 0;
}

int main(void)
{
    Sf64AddressSpace space = {0};
    uint32_t segments[16] = {0}, address;
    size_t counts[SF64_GAME_GFX_RELOCATION_GROUPS], total = 0, i, j;
    const Sf64GfxRelocation *groups[SF64_GAME_GFX_RELOCATION_GROUPS];
    unsigned group;
    uint32_t base = 0x81000000U;
    for (group = 0; group < SF64_GAME_GFX_RELOCATION_GROUPS; group++) {
        groups[group] = sf64_game_gfx_relocations(group, &counts[group]);
        assert(groups[group] && counts[group] > 0);
        total += counts[group];
    }
    assert(total == 20);
    /* Missing target must leave every command untouched. */
    assert(sf64_game_gfx_relocate_all(&space) != 0);
    assert(sf64_game_gfx_map_static_targets(&space, 0xfffffff0U, &base) != 0);
    assert(space.count == 0);
    assert(sf64_game_gfx_map_static_targets(&space, 0x81000000U, &base) == 0);
    assert(space.count > 1 && base > 0x81000000U);
    {
        Sf64AddressSpace incomplete = space;
        incomplete.count--;
        assert(sf64_game_gfx_relocate_all(&incomplete) != 0);
        for (group = 0; group < SF64_GAME_GFX_RELOCATION_GROUPS; group++) {
            for (i = 0; i < counts[group]; i++) {
                const Sf64GfxRelocation *r = &groups[group][i];
                const uint32_t *words = r->list;
                int found = 0;
                for (j = 0; j < r->command_count; j++)
                    if ((words[j * 2] >> 24) == r->opcode && words[j * 2 + 1] == r->marker) found++;
                assert(found == 1);
            }
        }
    }
    memset(&space, 0, sizeof(space));
    assert(sf64_game_gfx_initialize(&space, segments, 0x81000000U, &base) == 0);
    for (group = 0; group < SF64_GAME_GFX_RELOCATION_GROUPS; group++) {
        for (i = 0; i < counts[group]; i++) {
            const Sf64GfxRelocation *r = &groups[group][i];
            uint32_t *words = r->list;
            int found = 0;
            assert(sf64_address_encode(&space, r->target, r->target_size, &address) == 0);
            assert(sf64_game_gfx_try_address((uintptr_t)r->target, &base) == 0 && base == address);
            assert(sf64_address_resolve(&space, address, r->target_size, NULL) == r->target);
            for (j = 0; j < r->command_count; j++)
                if ((words[j * 2] >> 24) == r->opcode && words[j * 2 + 1] == address) found++;
            assert(found == 1);
        }
    }
    /* Host is little-endian: serialize one real relocated list and its
     * vertices as PPU/N64 big-endian bytes for the real F3DEX1 decoder. */
    {
        const Sf64GfxRelocation *r = NULL;
        unsigned char vertex_bytes[48], command_bytes[24];
        Sf64AddressSpace decoder_space = {0};
        N64ps3GfxTask task = {0};
        N64ps3GfxF3dex1Stats stats;
        unsigned triangles = 0;
        size_t k;
        for (i = 0; i < counts[2]; i++)
            if (groups[2][i].list == (void *)D_Gfx_800D94D0) r = &groups[2][i];
        assert(r && r->target_size == sizeof(vertex_bytes) && r->command_count == 3);
        assert(sf64_address_encode(&space, r->target, r->target_size, &address) == 0);
        memcpy(vertex_bytes, r->target, sizeof(vertex_bytes));
        for (i = 0; i < 3; i++) for (j = 0; j < 6; j++) {
            uint16_t v;
            memcpy(&v, vertex_bytes + i * 16 + j * 2, sizeof(v));
            vertex_bytes[i * 16 + j * 2] = (unsigned char)(v >> 8);
            vertex_bytes[i * 16 + j * 2 + 1] = (unsigned char)v;
        }
        for (k = 0; k < 6; k++) be32(command_bytes + k * 4, D_Gfx_800D94D0[k]);
        assert(sf64_address_map(&decoder_space, address, vertex_bytes, sizeof(vertex_bytes)) == 0);
        task.kind = N64PS3_GFX_TASK_DISPLAY_LIST;
        task.display_list = command_bytes;
        task.display_list_size_bytes = sizeof(command_bytes);
        task.address_resolver = sf64_address_gfx_resolve;
        task.address_resolver_user_data = &decoder_space;
        assert(n64ps3_gfx_decode_f3dex1(&task, check_original_triangle, &triangles, &stats) == N64PS3_GFX_F3DEX1_OK);
        assert(triangles == 1 && stats.unsupported_command_count == 0);
    }
    segments[6] = space.regions[0].base;
    assert(sf64_game_gfx_try_address(0x06000000U, &address) == 0 && address == 0x06000000U);
    assert(sf64_game_gfx_try_address(0x0f000001U, &address) != 0);
    assert(sf64_game_gfx_try_address((uintptr_t)&space, &address) != 0);
    assert(sf64_game_gfx_try_address(0, &address) == 0 && address == 0);
    puts("20 original static GBI relocations and dynamic address validation passed");
    return 0;
}
