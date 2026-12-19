#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_vector.h"
#include "nnsys/spl/spl_particle_layout.h"
#include "nnsys/spl/spl_private.h"
#include "base_types.h"

extern u32 gSPLRandomState;

void spl_random_vec_fx32(VecFx32* out)
{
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

void spl_random_vec_fx32_xy(VecFx32* out)
{
    s32 x = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
    gSPLRandomState = x;
    out->x = x >> 8;
    s32 y = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
    gSPLRandomState = y;
    out->y = y >> 8;
    out->z = 0;
    VEC_Normalize(out, out);
}
