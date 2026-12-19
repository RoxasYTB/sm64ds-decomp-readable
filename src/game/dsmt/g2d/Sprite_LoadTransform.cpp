#include "Ov007Sprite.h"
#include "math/Matrix.h"
#include "nitro/gx/g3imm_cmd.h"
#include "dsmt/math.h"
#include "nitro/fx/fx_mtx33.h"
#include "nitro/gx/g3imm.h"

void Ov007Sprite::LoadTransform() {
    int vec[3];
    Matrix3x3 mtx;
    vec[0] = pos.x + posOffset.x;
    vec[1] = pos.y + posOffset.y;
    vec[2] = pos.z + posOffset.z;
    MTX_Identity33_(&mtx);
    Math_RotateXYZ33(&mtx, rotX, rotY, rotZ);
    G3_MultTransMtx33((int *)&mtx, vec);
    G3_Scale(scaleX, scaleY, FX32_ONE);
}
