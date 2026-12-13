#include "global.h"

typedef char check_u32[sizeof(u32) == 4 ? 1 : -1];
typedef char check_s32[sizeof(s32) == 4 ? 1 : -1];
typedef char check_gfx[sizeof(Gfx) == 8 ? 1 : -1];
typedef char check_mtx[sizeof(Mtx) == 64 ? 1 : -1];
typedef char check_vtx[sizeof(Vtx) == 16 ? 1 : -1];
typedef char check_pointer[sizeof(uintptr_t) == sizeof(void *) ? 1 : -1];

typedef char check_viewport[sizeof(Vp) == 16 ? 1 : -1];
typedef char check_light[sizeof(Light) == 16 ? 1 : -1];
typedef char check_ambient[sizeof(Ambient) == 8 ? 1 : -1];
typedef char check_hilite[sizeof(Hilite) == 16 ? 1 : -1];
typedef char check_texrect[sizeof(TexRect) == 16 ? 1 : -1];
