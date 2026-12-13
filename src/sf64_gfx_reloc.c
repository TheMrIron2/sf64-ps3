#include "sf64_ps3/gfx_reloc.h"
#include <stdlib.h>
#include <string.h>

static uint8_t *find_word(const Sf64GfxRelocation *record)
{
    uint8_t *words = (uint8_t *)record->list;
    uint8_t *found = 0;
    size_t i;
    if (!words || !record->target || !record->target_size || !record->command_count) return 0;
    for (i = 0; i < record->command_count; i++) {
        uint32_t command, value;
        memcpy(&command, words + i * 8, sizeof(command));
        memcpy(&value, words + i * 8 + 4, sizeof(value));
        if ((command >> 24) == record->opcode && value == record->marker) {
            if (found) return 0;
            found = words + i * 8 + 4;
        }
    }
    return found;
}

int sf64_gfx_relocate(const Sf64AddressSpace *space,
                      const Sf64GfxRelocation *records, size_t count)
{
    struct Patch { uint8_t *word; uint32_t address; } *patches;
    size_t i, j;
    if (!space || (!records && count) || count > SIZE_MAX / sizeof(*patches)) return -1;
    if (!count) return 0;
    patches = malloc(count * sizeof(*patches));
    if (!patches) return -1;
    for (i = 0; i < count; i++) {
        patches[i].word = find_word(&records[i]);
        if (!patches[i].word || sf64_address_encode(space, records[i].target,
                records[i].target_size, &patches[i].address) != 0) goto fail;
        for (j = 0; j < i; j++) if (patches[j].word == patches[i].word) goto fail;
    }
    for (i = 0; i < count; i++) memcpy(patches[i].word, &patches[i].address, sizeof(patches[i].address));
    free(patches);
    return 0;
fail:
    free(patches);
    return -1;
}
