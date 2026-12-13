#include "sf64_ps3/game_io.h"
#include "sf64_ps3/game_dma.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static uint32_t be32(const unsigned char *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}
static uint32_t crc32(const unsigned char *data, size_t length)
{
    uint32_t crc = 0xffffffffU;
    size_t i;
    int bit;
    for (i = 0; i < length; i++) {
        crc ^= data[i];
        for (bit = 0; bit < 8; bit++) crc = (crc >> 1) ^ ((0U - (crc & 1U)) & 0xedb88320U);
    }
    return ~crc;
}
int main(int argc, char **argv)
{
    Sf64GameDmaEntry table[SF64_GAME_DMA_ENTRIES];
    size_t count, index, written;
    unsigned char record[12];
    FILE *reference;
    assert(argc == 3 && sf64_game_rom_mount(argv[1]) == 0);
    assert(sf64_game_dma_read_table(table, SF64_GAME_DMA_ENTRIES - 1, &count) != 0);
    assert(sf64_game_dma_read_table(table, SF64_GAME_DMA_ENTRIES, &count) == 0);
    assert(count == 64 && table[54].virtual_start == 0x00de5d50U && table[54].compressed == 1);
    reference = fopen(argv[2], "rb");
    assert(reference);
    for (index = 0; index < count; index++) {
        unsigned char *data;
        uint32_t size;
        assert(fread(record, 1, sizeof(record), reference) == sizeof(record));
        assert(be32(record) == index);
        size = be32(record + 4);
        data = malloc(size ? size : 1);
        assert(data);
        assert(sf64_game_dma_read_asset(&table[index], data, size, &written) == 0);
        assert(written == size && crc32(data, size) == be32(record + 8));
        if (size) assert(sf64_game_dma_read_asset(&table[index], data, size - 1, &written) != 0);
        free(data);
    }
    assert(fgetc(reference) == EOF && fclose(reference) == 0);
    {
        unsigned char *invalid = malloc(0xe510U);
        assert(invalid);
        table[54].physical_start++;
        assert(sf64_game_dma_read_asset(&table[54], invalid, 0xe510U, &written) != 0);
        free(invalid);
    }
    table[0].compressed = 2;
    assert(sf64_game_dma_read_asset(&table[0], record, sizeof(record), &written) != 0);
    sf64_game_rom_unmount();
    puts("all 64 original ROM DMA assets match independent CRC32 references");
    return 0;
}
