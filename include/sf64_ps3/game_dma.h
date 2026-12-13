#ifndef SF64_PS3_GAME_DMA_H
#define SF64_PS3_GAME_DMA_H

#include <stddef.h>
#include <stdint.h>

#define SF64_GAME_DMA_ENTRIES 90U
#define SF64_GAME_DMA_TABLE_US_REV1 0x000de480U

typedef struct Sf64GameDmaEntry {
    uint32_t virtual_start;
    uint32_t physical_start;
    uint32_t physical_end;
    uint32_t compressed;
} Sf64GameDmaEntry;

/* The mounted ROM remains owned by game_io. */
int sf64_game_dma_read_table(Sf64GameDmaEntry *entries, size_t capacity,
                             size_t *entry_count);
int sf64_game_dma_read_asset(const Sf64GameDmaEntry *entry, void *destination,
                             size_t capacity, size_t *written);

#endif
