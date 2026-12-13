#ifndef SF64_PS3_GAME_FRAME_H
#define SF64_PS3_GAME_FRAME_H

#include "sf64_ps3/address_space.h"

/* Register original game graphics buffers and initialize the first pool. */
int sf64_game_frame_initialize(Sf64AddressSpace *space);

#endif
