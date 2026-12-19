/* libspl spl_random.c: random unit vectors. mwccarm emits reverse source order. */
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_cp.h"
#include "nitro/fx/fx_vec.h"
#include "private/spl_particle_views.h"
#include "private/spl_internal.h"
#include "types.h"

extern u32 gSPLRandomState;

/* A random unit vector: three draws from the SPL LCG, each shifted down 8,
 * for x, y and z, then normalized. The name is pret's SPL's
 * (its spl_random.c, pret-coined). */
void SPLRandom_VecFx32(VecFx32 *out) {
    s32 x = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
    gSPLRandomState = x;
    out->x = x >> 8;
    s32 y = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
    gSPLRandomState = y;
    out->y = y >> 8;
    s32 z = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
    gSPLRandomState = z;
    out->z = z >> 8;
    VEC_Normalize(out, out);
}

/* A random unit vector in the XY plane: two draws from the SPL LCG, each
 * shifted down 8, for x and y, z = 0, then normalized. The name is pret's
 * SPL's (its spl_random.c, pret-coined); pret's file defines
 * SPLRandom_VecFx32 first, and mwccarm emits in reverse source order. */
void SPLRandom_VecFx32_XY(VecFx32 *out) {
    s32 x = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
    gSPLRandomState = x;
    out->x = x >> 8;
    s32 y = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
    gSPLRandomState = y;
    out->y = y >> 8;
    out->z = 0;
    VEC_Normalize(out, out);
}
