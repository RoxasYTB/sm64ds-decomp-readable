#include "Ov007Sprite.h"
#include "math/Matrix.h"
#include "nitro/gx/g3imm_cmd.h"

extern void MTX_Identity33_(Matrix3x3 *m);
extern void Math_RotateXYZ33(Matrix3x3 *out, int ax, int ay, int az);
extern void G3_MultTransMtx33(int *mtx, int *trans);

/* Loads the sprite's transform: translate to pos + posOffset, rotate by
 * rotX/rotY/rotZ, then scale by scaleX/scaleY (z stays 1.0). */
void Sprite_LoadTransform(Ov007Sprite *sprite) {
    int vec[3];
    Matrix3x3 mtx;
    vec[0] = sprite->pos.x + sprite->posOffset.x;
    vec[1] = sprite->pos.y + sprite->posOffset.y;
    vec[2] = sprite->pos.z + sprite->posOffset.z;
    MTX_Identity33_(&mtx);
    Math_RotateXYZ33(&mtx, sprite->rotX, sprite->rotY, sprite->rotZ);
    G3_MultTransMtx33((int *)&mtx, vec);
    G3_Scale(sprite->scaleX, sprite->scaleY, FX32_ONE);
}
