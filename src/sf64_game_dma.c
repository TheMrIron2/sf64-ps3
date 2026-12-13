#include "sf64_ps3/game_dma.h"
#include "PR/os_message.h"
#include "PR/os_pi.h"
#include <stdlib.h>
#include <string.h>

static uint32_t read_be32(const unsigned char *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static int pi_read(uint32_t offset, void *destination, uint32_t size)
{
    OSMesgQueue queue;
    OSMesg slot, result = NULL;
    OSIoMesg message;
    memset(&message, 0, sizeof(message));
    osCreateMesgQueue(&queue, &slot, 1);
    if (osPiStartDma(&message, 0, OS_READ, offset, destination, size, &queue) != 0 ||
        osRecvMesg(&queue, &result, OS_MESG_BLOCK) != 0 || result != &message) return -1;
    return 0;
}

int sf64_game_dma_read_table(Sf64GameDmaEntry *entries, size_t capacity, size_t *entry_count)
{
    unsigned char raw[SF64_GAME_DMA_ENTRIES * 16U];
    unsigned char header[64];
    Sf64GameDmaEntry parsed[SF64_GAME_DMA_ENTRIES];
    size_t i, count = 0;
    if (!entries || !entry_count || capacity < SF64_GAME_DMA_ENTRIES) return -1;
    *entry_count = 0;
    if (pi_read(0, header, sizeof(header)) != 0 ||
        header[0x3e] != 'E' || header[0x3f] != 1 ||
        pi_read(SF64_GAME_DMA_TABLE_US_REV1, raw, sizeof(raw)) != 0) return -1;
    for (i = 0; i < SF64_GAME_DMA_ENTRIES; i++) {
        const unsigned char *p = raw + i * 16U;
        parsed[i].virtual_start = read_be32(p);
        parsed[i].physical_start = read_be32(p + 4);
        parsed[i].physical_end = read_be32(p + 8);
        parsed[i].compressed = read_be32(p + 12);
        if (!parsed[i].virtual_start && !parsed[i].physical_start &&
            !parsed[i].physical_end && !parsed[i].compressed) break;
        if (parsed[i].physical_end <= parsed[i].physical_start ||
            parsed[i].compressed > 1U ||
            (i && parsed[i].virtual_start <= parsed[i - 1].virtual_start)) return -1;
        count++;
    }
    if (i == SF64_GAME_DMA_ENTRIES || count < 3 ||
        parsed[2].virtual_start != SF64_GAME_DMA_TABLE_US_REV1) return -1;
    memset(entries, 0, SF64_GAME_DMA_ENTRIES * sizeof(*entries));
    memcpy(entries, parsed, count * sizeof(*entries));
    *entry_count = count;
    return 0;
}

static int mio0_decode(const unsigned char *source, size_t source_size,
                       unsigned char *destination, size_t capacity, size_t *written)
{
    size_t output, compressed, raw, control_end, compressed_end, control = 16, used = 0;
    unsigned bits = 0, mask = 0;
    if (source_size < 16 || memcmp(source, "MIO0", 4) != 0) return -1;
    output = read_be32(source + 4);
    compressed = read_be32(source + 8);
    raw = read_be32(source + 12);
    if (output > capacity || compressed < 16 || raw < compressed || raw > source_size) return -1;
    control_end = compressed;
    compressed_end = raw;
    while (used < output) {
        if (!bits) {
            if (control >= control_end) return -1;
            mask = source[control++];
            bits = 8;
        }
        if (mask & 0x80U) {
            if (raw >= source_size) return -1;
            destination[used++] = source[raw++];
        } else {
            size_t length, distance, i;
            unsigned first, second;
            if (compressed > compressed_end || compressed_end - compressed < 2) return -1;
            first = source[compressed++]; second = source[compressed++];
            length = (first >> 4) + 3U;
            distance = (((first & 15U) << 8) | second) + 1U;
            if (distance > used) return -1;
            if (length > output - used) length = output - used;
            for (i = 0; i < length; i++) { destination[used] = destination[used - distance]; used++; }
        }
        mask <<= 1;
        bits--;
    }
    *written = output;
    return 0;
}

int sf64_game_dma_read_asset(const Sf64GameDmaEntry *entry, void *destination,
                             size_t capacity, size_t *written)
{
    uint32_t size;
    unsigned char *compressed;
    int result;
    if (!entry || !destination || !written) return -1;
    *written = 0;
    if (entry->physical_end <= entry->physical_start || entry->compressed > 1U) return -1;
    size = entry->physical_end - entry->physical_start;
    if (!entry->compressed) {
        if (size > capacity || pi_read(entry->physical_start, destination, size) != 0) return -1;
        *written = size;
        return 0;
    }
    compressed = malloc(size);
    if (!compressed) return -1;
    result = pi_read(entry->physical_start, compressed, size);
    if (result == 0) result = mio0_decode(compressed, size, destination, capacity, written);
    free(compressed);
    return result;
}
