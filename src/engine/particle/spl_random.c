#include "nitro/fx/fx.h"
#include "nitro/fx/fx_cp.h"
#include "nitro/fx/fx_vec.h"
#include "private/spl_particle_views.h"
#include "private/spl_internal.h"
#include "types.h"

extern u32 gSPLRandomState;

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
