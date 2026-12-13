#include "sf64_ps3/game_gfx_reloc.h"
#include "sf64_ps3/gfx_address.h"

#define MAX_GAME_RELOCATIONS 128U

extern const Sf64GfxRelocation *sf64_fox_edisplay_relocations(size_t *count);
extern const Sf64GfxRelocation *sf64_fox_hud_relocations(size_t *count);
extern const Sf64GfxRelocation *sf64_fox_shapes_relocations(size_t *count);
extern const Sf64GfxRelocation *sf64_fox_wheels_relocations(size_t *count);

const Sf64GfxRelocation *sf64_game_gfx_relocations(unsigned group, size_t *count)
{
    if (!count) return NULL;
    switch (group) {
    case 0: return sf64_fox_edisplay_relocations(count);
    case 1: return sf64_fox_hud_relocations(count);
    case 2: return sf64_fox_shapes_relocations(count);
    case 3: return sf64_fox_wheels_relocations(count);
    default: *count = 0; return NULL;
    }
}

int sf64_game_gfx_map_static_targets(Sf64AddressSpace *space, uint32_t base,
                                     uint32_t *next_base)
{
    Sf64AddressSpace trial;
    uint64_t cursor = base;
    uint32_t address;
    unsigned group;
    size_t count, i;
    if (!space || !next_base) return -1;
    trial = *space;
    for (group = 0; group < SF64_GAME_GFX_RELOCATION_GROUPS; group++) {
        const Sf64GfxRelocation *records = sf64_game_gfx_relocations(group, &count);
        if (!records) return -1;
        for (i = 0; i < count; i++) {
            if (sf64_address_encode(&trial, records[i].target, records[i].target_size, &address) == 0) continue;
            cursor = (cursor + 15U) & ~UINT64_C(15);
            if (cursor + records[i].target_size > UINT32_MAX ||
                sf64_address_map(&trial, (uint32_t)cursor, (void *)records[i].target,
                                 records[i].target_size) != 0) return -1;
            cursor += records[i].target_size;
        }
    }
    *space = trial;
    *next_base = (uint32_t)cursor;
    return 0;
}

int sf64_game_gfx_relocate_all(const Sf64AddressSpace *space)
{
    Sf64GfxRelocation records[MAX_GAME_RELOCATIONS];
    size_t total = 0, count, i;
    unsigned group;
    for (group = 0; group < SF64_GAME_GFX_RELOCATION_GROUPS; group++) {
        const Sf64GfxRelocation *source = sf64_game_gfx_relocations(group, &count);
        if (!source || count > MAX_GAME_RELOCATIONS - total) return -1;
        for (i = 0; i < count; i++) records[total++] = source[i];
    }
    return sf64_gfx_relocate(space, records, total);
}

int sf64_game_gfx_initialize(Sf64AddressSpace *space, const uint32_t segments[16],
                             uint32_t static_base, uint32_t *next_base)
{
    Sf64AddressSpace trial;
    uint32_t end;
    if (!space || !segments || !next_base) return -1;
    trial = *space;
    if (sf64_game_gfx_map_static_targets(&trial, static_base, &end) != 0 ||
        sf64_game_gfx_relocate_all(&trial) != 0) return -1;
    *space = trial;
    *next_base = end;
    sf64_game_gfx_bind(space, segments);
    return 0;
}
