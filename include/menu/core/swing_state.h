#ifndef OV007_SWING_H
#define OV007_SWING_H

#include "base_types.h"
#include "menu/doodle/spring.h"
#include "menu/gfx3d/menu_mesh.h"

struct Ov007Swing;

typedef struct Ov007SwingParams {
    int chainLength;
    int chainPointMass;

    s32 chainStiffness;
    s32 chainDamping;
    s32 normalScale;
    int sidePointMass;
    s32 sideStiffness;
    s32 sideDamping;
    char pad_20[8];

    u16 maxRotX;
    u16 maxRotY;
    s16 maxNormalX;
    s16 maxNormalY;
#ifdef __cplusplus
    Ov007Swing *CreateSwing();
#endif
} Ov007SwingParams;

typedef char Ov007SwingParams_size_must_be_0x30[sizeof(Ov007SwingParams) == 0x30 ? 1 : -1];

typedef struct Ov007Swing {
    Ov007Mesh *mesh;
    Ov007SwingParams *params;
    int meshPoint;
    VecFx32 anchor;

    VecFx32 *chainPositions;

    Ov007PointList *chain;
    VecFx32 xPointPos[2];
    VecFx32 yPointPos[2];
    Ov007Follower *xPoints[2];
    Ov007Follower *yPoints[2];
    Ov007Link *xLinks[2];
    Ov007Link *yLinks[2];
#ifdef __cplusplus
    void FreeSwing();
    void PlaceSwing(VecFx32 *pos, int w, int h);
    void BindToMesh(Ov007Mesh *mesh);
    void StepSwing(int shift);
    void GetSpriteOffset(VecFx32 *offset, u16 *rotX, u16 *rotY);
#endif
} Ov007Swing;

typedef char Ov007Swing_size_must_be_0x70[sizeof(Ov007Swing) == 0x70 ? 1 : -1];

#endif
