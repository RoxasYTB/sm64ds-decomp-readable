#ifndef CMGSMARTBALL_PROPELLER_C_H
#define CMGSMARTBALL_PROPELLER_C_H
#include "base_types.h"
#include "minigame/bingo_ball/bingo_ball_object.h"

struct cMgSmartball_propeller_c : cMgSmartball_object_c {
    virtual void SaveSnapshot();
    virtual void Update();
    virtual void RestoreInitial();
    cMgSmartball_propeller_c(dScMgSmartball_c *manager, int index, Vector2 pos);
    ~cMgSmartball_propeller_c() {}

    int HitTest(Vector2 *pos);
    void RebuildVerts();

    s16 mAngle;           
    s16 mSpinSpeedTarget; 

    s16 mSpinSpeed;       

    struct CollisionVertex {
        s32 x, y;
    };
    CollisionVertex mVertices[8];
};

typedef char cMgSmartball_propeller_CollisionVertex_size_must_be_0x8
    [sizeof(cMgSmartball_propeller_c::CollisionVertex) == 0x8 ? 1 : -1];
typedef char cMgSmartball_propeller_c_size_must_be_0x78[sizeof(cMgSmartball_propeller_c) == 0x78 ? 1 : -1];

#endif
