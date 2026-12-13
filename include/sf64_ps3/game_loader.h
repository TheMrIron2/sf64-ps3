#ifndef SF64_PS3_GAME_LOADER_H
#define SF64_PS3_GAME_LOADER_H

#include <stddef.h>
#include <stdint.h>

/* ROM must be mounted before the original Game_Initialize calls the loader. */
int sf64_game_loader_initialize(void);
int sf64_game_loader_read(uint32_t virtual_start, void *destination, size_t capacity,
                          size_t *written);
const void *sf64_game_loader_radio(size_t *size);
void sf64_game_loader_shutdown(void);
void sf64_game_loader_initialize_or_abort(void);
void sf64_game_loader_read_or_abort(uintptr_t virtual_start, void *destination, ptrdiff_t size);

#endif
