#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "Ov007Camera.h"
#include "nitro/fx/fx_cp.h"
#include "math/MtxStack.h"
#include "dsmt/g3d.h"

void Camera_Project(Ov007Camera *camera, void *worldPos, int *outX, int *outY) {
    Vector3 viewPos;
    MTX_MultVec43((Vector3 *)worldPos, &camera->viewMatrix, &viewPos);
    int depth = viewPos.z;
    if (depth < 0)
        depth = -depth;
    int angleIndex = camera->fovy >> 4;
    int sine = FX_SinIdx(angleIndex);
    int cosine = FX_CosIdx(angleIndex);
    int scaledDepth = FX_MUL(sine, depth);
    int perspective = FX_Div(cosine, scaledDepth);
    int viewY = FX_MUL(perspective, viewPos.y);
    int viewX = FX_MUL(perspective, viewPos.x);
    outX[0] = ((viewX * SCREEN_CENTER_Y) >> FX32_SHIFT) + SCREEN_CENTER_X;
    outY[0] = ((-viewY * SCREEN_CENTER_Y) >> FX32_SHIFT) + SCREEN_CENTER_Y;
}
