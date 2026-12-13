#include "sf64_ps3/game_loader.h"
#include "sf64_ps3/game_dma.h"
#include "sf64dma.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SF64_RADIO_VROM 0x00de5d50U
#define SF64_RADIO_BYTES 0x0000e510U

DmaEntry gDmaTable[SF64_GAME_DMA_ENTRIES];
static Sf64GameDmaEntry s_entries[SF64_GAME_DMA_ENTRIES];
static size_t s_count;
static unsigned char *s_radio;

void sf64_game_loader_shutdown(void)
{
    free(s_radio);
    s_radio = NULL;
    s_count = 0;
    memset(s_entries, 0, sizeof(s_entries));
    memset(gDmaTable, 0, sizeof(gDmaTable));
}

int sf64_game_loader_read(uint32_t virtual_start, void *destination, size_t capacity,
                          size_t *written)
{
    size_t i;
    if (!destination || !written) return -1;
    *written = 0;
    for (i = 0; i < s_count; i++) {
        if (s_entries[i].virtual_start == virtual_start)
            return sf64_game_dma_read_asset(&s_entries[i], destination, capacity, written);
    }
    return -1;
}

int sf64_game_loader_initialize(void)
{
    Sf64GameDmaEntry entries[SF64_GAME_DMA_ENTRIES];
    unsigned char *radio;
    size_t count, written, i;
    if (sf64_game_dma_read_table(entries, SF64_GAME_DMA_ENTRIES, &count) != 0) return -1;
    for (i = 0; i < count && entries[i].virtual_start != SF64_RADIO_VROM; i++) {}
    if (i == count || !entries[i].compressed) return -1;
    radio = malloc(SF64_RADIO_BYTES);
    if (!radio) return -1;
    if (sf64_game_dma_read_asset(&entries[i], radio, SF64_RADIO_BYTES, &written) != 0 ||
        written != SF64_RADIO_BYTES) { free(radio); return -1; }
    sf64_game_loader_shutdown();
    memcpy(s_entries, entries, sizeof(entries));
    s_count = count;
    s_radio = radio;
    for (i = 0; i < count; i++) {
        gDmaTable[i].vRomAddress = (void *)(uintptr_t)entries[i].virtual_start;
        gDmaTable[i].pRom.start = (void *)(uintptr_t)entries[i].physical_start;
        gDmaTable[i].pRom.end = (void *)(uintptr_t)entries[i].physical_end;
        gDmaTable[i].compFlag = (int)entries[i].compressed;
    }
    return 0;
}

const void *sf64_game_loader_radio(size_t *size)
{
    if (size) *size = s_radio ? SF64_RADIO_BYTES : 0;
    return s_radio;
}

void sf64_game_loader_initialize_or_abort(void)
{
    if (sf64_game_loader_initialize() != 0) {
        fprintf(stderr, "sf64: initial DMA table or radio asset load failed\n");
        abort();
    }
}

void sf64_game_loader_read_or_abort(uintptr_t virtual_start, void *destination, ptrdiff_t size)
{
    size_t written;
    if (virtual_start > UINT32_MAX || size <= 0 ||
        sf64_game_loader_read((uint32_t)virtual_start, destination, (size_t)size, &written) != 0) {
        fprintf(stderr, "sf64: asset load failed for virtual ROM address 0x%llx\n",
                (unsigned long long)virtual_start);
        abort();
    }
}
