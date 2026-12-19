#include "nitro/fx/fx_types.h"
#include "engine/math/vector3.h"
void vec3_mul_scalar(FxVec3* output, const FxVec3* input, int scale)
{
    int rz = FX_MUL(input->z, scale);
    int ry = FX_MUL(input->y, scale);
    int rx = FX_MUL(input->x, scale);
    output->x = rx;
    output->y = ry;
    output->z = rz;
}
