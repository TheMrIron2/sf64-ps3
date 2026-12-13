#ifndef SF64_PS3_GAME_IO_H
#define SF64_PS3_GAME_IO_H

/* Mounts a big-endian N64 ROM for synchronous PI reads. */
int sf64_game_rom_mount(const char *path);
void sf64_game_rom_unmount(void);

#endif
