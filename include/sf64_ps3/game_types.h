#ifndef SF64_PS3_GAME_TYPES_H
#define SF64_PS3_GAME_TYPES_H

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

/* N64 scalar widths are independent of the PPU's native pointer/long width. */
#define _ULTRATYPES_H_
#define LIBC_STDINT_H
#define LIBC_STDLIB_H
#define LIBC_STDDEF_H

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;
typedef volatile u8 vu8;
typedef volatile u16 vu16;
typedef volatile u32 vu32;
typedef volatile u64 vu64;
typedef volatile s8 vs8;
typedef volatile s16 vs16;
typedef volatile s32 vs32;
typedef volatile s64 vs64;
typedef float f32;
typedef double f64;

#endif
