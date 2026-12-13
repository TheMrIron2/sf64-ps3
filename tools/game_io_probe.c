#include "PR/os_message.h"
#include "PR/os_pi.h"
#include "sf64_ps3/game_io.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

static OSMesgQueue queue;
static OSMesg slots[2];
static int values[4];

static void *receiver(void *unused)
{
    OSMesg result = NULL;
    (void)unused;
    assert(osRecvMesg(&queue, &result, OS_MESG_BLOCK) == 0);
    assert(result == &values[3]);
    return NULL;
}

static void *sender(void *unused)
{
    (void)unused;
    assert(osSendMesg(&queue, &values[3], OS_MESG_BLOCK) == 0);
    return NULL;
}

int main(int argc, char **argv)
{
    static const unsigned char rom[] = {0x80,0x37,0x12,0x40, 1,2,3,4, 5,6,7,8};
    const char *fixture = "build/host/game_io_fixture.z64";
    unsigned char output[8];
    OSIoMesg io = {0};
    OSMesg m = NULL;
    pthread_t thread;
    FILE *file;
    assert(argc == 2);
    osCreateMesgQueue(&queue, slots, 2);
    assert(osRecvMesg(&queue, &m, OS_MESG_NOBLOCK) != 0);
    assert(osSendMesg(&queue, &values[0], OS_MESG_NOBLOCK) == 0);
    assert(osJamMesg(&queue, &values[1], OS_MESG_NOBLOCK) == 0);
    assert(osSendMesg(&queue, &values[2], OS_MESG_NOBLOCK) != 0);
    assert(osRecvMesg(&queue, &m, OS_MESG_NOBLOCK) == 0 && m == &values[1]);
    assert(osSendMesg(&queue, &values[2], OS_MESG_NOBLOCK) == 0);
    assert(osRecvMesg(&queue, &m, OS_MESG_NOBLOCK) == 0 && m == &values[0]);
    assert(osRecvMesg(&queue, &m, OS_MESG_NOBLOCK) == 0 && m == &values[2]);
    assert(pthread_create(&thread, NULL, receiver, NULL) == 0);
    assert(osSendMesg(&queue, &values[3], OS_MESG_BLOCK) == 0);
    assert(pthread_join(thread, NULL) == 0);
    assert(osSendMesg(&queue, &values[0], OS_MESG_NOBLOCK) == 0);
    assert(osSendMesg(&queue, &values[1], OS_MESG_NOBLOCK) == 0);
    assert(pthread_create(&thread, NULL, sender, NULL) == 0);
    assert(osRecvMesg(&queue, &m, OS_MESG_BLOCK) == 0 && m == &values[0]);
    assert(pthread_join(thread, NULL) == 0);
    assert(osRecvMesg(&queue, &m, OS_MESG_NOBLOCK) == 0 && m == &values[1]);
    assert(osRecvMesg(&queue, &m, OS_MESG_NOBLOCK) == 0 && m == &values[3]);
    file = fopen(fixture, "wb");
    assert(file && fwrite(rom, 1, sizeof(rom), file) == sizeof(rom));
    assert(fclose(file) == 0);
    assert(sf64_game_rom_mount(fixture) == 0);
    memset(output, 0, sizeof(output));
    assert(osPiStartDma(&io, 0, OS_READ, 0, output, 4, &queue) == 0);
    assert(memcmp(output, rom, 4) == 0);
    assert(osRecvMesg(&queue, &m, OS_MESG_NOBLOCK) == 0 && m == &io);
    assert(io.hdr.retQueue == &queue && io.dramAddr == output && io.devAddr == 0 && io.size == 4);
    memset(output, 0xff, sizeof(output));
    assert(osPiStartDma(&io, 0, OS_READ, 10, output, 4, &queue) != 0);
    assert(output[0] == 0xff && osRecvMesg(&queue, &m, OS_MESG_NOBLOCK) != 0);
    assert(osPiStartDma(&io, 0, OS_WRITE, 4, output, 4, &queue) != 0);
    assert(osSendMesg(&queue, &values[0], OS_MESG_NOBLOCK) == 0);
    assert(osSendMesg(&queue, &values[1], OS_MESG_NOBLOCK) == 0);
    assert(osPiStartDma(&io, 0, OS_READ, 4, output, 4, &queue) != 0 && output[0] == 0xff);
    assert(osRecvMesg(&queue, NULL, OS_MESG_NOBLOCK) == 0);
    assert(osRecvMesg(&queue, NULL, OS_MESG_NOBLOCK) == 0);
    assert(sf64_game_rom_mount(argv[1]) == 0);
    file = fopen(argv[1], "rb");
    assert(file && fseek(file, 0xde480, SEEK_SET) == 0 && fread(output, 1, 8, file) == 8);
    assert(fclose(file) == 0);
    {
        unsigned char actual[8];
        assert(osPiStartDma(&io, 0, OS_READ, 0xde480U, actual, 8, &queue) == 0);
        assert(memcmp(output, actual, 8) == 0);
        assert(osRecvMesg(&queue, &m, OS_MESG_NOBLOCK) == 0 && m == &io);
    }
    sf64_game_rom_unmount();
    assert(osPiStartDma(&io, 0, OS_READ, 0, output, 4, &queue) != 0);
    assert(remove(fixture) == 0);
    puts("game ABI queues, blocking, ROM PI reads and completion passed");
    return 0;
}
