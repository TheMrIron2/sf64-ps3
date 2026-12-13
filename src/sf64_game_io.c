#include "sf64_ps3/game_io.h"
#include "PR/os_message.h"
#include "PR/os_pi.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

/* The game uses its own OSMesgQueue layout; do not link n64ps3's queue ABI. */
static pthread_mutex_t s_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t s_changed = PTHREAD_COND_INITIALIZER;
static FILE *s_rom;
static unsigned long s_rom_size;

void osCreateMesgQueue(OSMesgQueue *queue, OSMesg *storage, s32 count)
{
    if (!queue || !storage || count <= 0) abort();
    pthread_mutex_lock(&s_lock);
    queue->mtqueue = NULL;
    queue->fullqueue = NULL;
    queue->validCount = 0;
    queue->first = 0;
    queue->msgCount = count;
    queue->msg = storage;
    pthread_cond_broadcast(&s_changed);
    pthread_mutex_unlock(&s_lock);
}

static int queue_valid(const OSMesgQueue *q)
{
    return q && q->msg && q->msgCount > 0 && q->validCount >= 0 &&
           q->validCount <= q->msgCount && q->first >= 0 && q->first < q->msgCount;
}

static s32 queue_send(OSMesgQueue *q, OSMesg message, s32 flags, int jam)
{
    s32 index;
    if (flags != OS_MESG_BLOCK && flags != OS_MESG_NOBLOCK) return -1;
    pthread_mutex_lock(&s_lock);
    while (queue_valid(q) && q->validCount == q->msgCount) {
        if (flags == OS_MESG_NOBLOCK) { pthread_mutex_unlock(&s_lock); return -1; }
        if (pthread_cond_wait(&s_changed, &s_lock) != 0) { pthread_mutex_unlock(&s_lock); return -1; }
    }
    if (!queue_valid(q)) { pthread_mutex_unlock(&s_lock); return -1; }
    if (jam) {
        q->first = q->first ? q->first - 1 : q->msgCount - 1;
        index = q->first;
    } else {
        index = (s32)(((u32)q->first + (u32)q->validCount) % (u32)q->msgCount);
    }
    q->msg[index] = message;
    q->validCount++;
    pthread_cond_broadcast(&s_changed);
    pthread_mutex_unlock(&s_lock);
    return 0;
}

s32 osSendMesg(OSMesgQueue *q, OSMesg message, s32 flags)
{
    return queue_send(q, message, flags, 0);
}

s32 osJamMesg(OSMesgQueue *q, OSMesg message, s32 flags)
{
    return queue_send(q, message, flags, 1);
}

s32 osRecvMesg(OSMesgQueue *q, OSMesg *message, s32 flags)
{
    if (flags != OS_MESG_BLOCK && flags != OS_MESG_NOBLOCK) return -1;
    pthread_mutex_lock(&s_lock);
    while (queue_valid(q) && q->validCount == 0) {
        if (flags == OS_MESG_NOBLOCK) { pthread_mutex_unlock(&s_lock); return -1; }
        if (pthread_cond_wait(&s_changed, &s_lock) != 0) { pthread_mutex_unlock(&s_lock); return -1; }
    }
    if (!queue_valid(q)) { pthread_mutex_unlock(&s_lock); return -1; }
    if (message) *message = q->msg[q->first];
    q->first = (q->first + 1) % q->msgCount;
    q->validCount--;
    pthread_cond_broadcast(&s_changed);
    pthread_mutex_unlock(&s_lock);
    return 0;
}

int sf64_game_rom_mount(const char *path)
{
    unsigned char magic[4];
    long size;
    FILE *file;
    if (!path || !(file = fopen(path, "rb"))) return -1;
    if (fread(magic, 1, sizeof(magic), file) != sizeof(magic) ||
        magic[0] != 0x80 || magic[1] != 0x37 || magic[2] != 0x12 || magic[3] != 0x40 ||
        fseek(file, 0, SEEK_END) != 0 || (size = ftell(file)) < 4) {
        fclose(file);
        return -1;
    }
    pthread_mutex_lock(&s_lock);
    if (s_rom) fclose(s_rom);
    s_rom = file;
    s_rom_size = (unsigned long)size;
    pthread_mutex_unlock(&s_lock);
    return 0;
}

void sf64_game_rom_unmount(void)
{
    pthread_mutex_lock(&s_lock);
    if (s_rom) fclose(s_rom);
    s_rom = NULL;
    s_rom_size = 0;
    pthread_mutex_unlock(&s_lock);
}

s32 osPiStartDma(OSIoMesg *message, s32 priority, s32 direction, u32 offset,
                 void *destination, u32 size, OSMesgQueue *queue)
{
    size_t read_size;
    if (!message || !destination || !queue || direction != OS_READ || !size) return -1;
    pthread_mutex_lock(&s_lock);
    if (!queue_valid(queue) || queue->validCount == queue->msgCount || !s_rom ||
        offset > s_rom_size || size > s_rom_size - offset ||
        fseek(s_rom, (long)offset, SEEK_SET) != 0) {
        pthread_mutex_unlock(&s_lock);
        return -1;
    }
    read_size = fread(destination, 1, size, s_rom);
    if (read_size != size) { pthread_mutex_unlock(&s_lock); return -1; }
    message->hdr.pri = (u8)priority;
    message->hdr.retQueue = queue;
    message->dramAddr = destination;
    message->devAddr = offset;
    message->size = size;
    queue->msg[((u32)queue->first + (u32)queue->validCount) % (u32)queue->msgCount] = message;
    queue->validCount++;
    pthread_cond_broadcast(&s_changed);
    pthread_mutex_unlock(&s_lock);
    return 0;
}
