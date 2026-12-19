#ifndef CMGSMARTBALL_WING_C_H
#define CMGSMARTBALL_WING_C_H
#include "base_types.h"
#include "minigame/bingo_ball/bingo_ball_object.h"

struct cMgSmartball_wing_c : cMgSmartball_object_c {
    virtual void SaveSnapshot();
    virtual void Update();
    virtual void RestoreInitial();
    cMgSmartball_wing_c(dScMgSmartball_c *manager, int index, Vector2 pos);
    ~cMgSmartball_wing_c() {}

    int IsSettled();
    void Trigger();
    void RebuildVerts();
    int HitTest(Vector2 *pos);

    s16 mAngle;        
    s32 mTriggerTime;  
    s32 mTriggerPhase;
    u8 mTriggerFlag;
    u8 pad_03d[0x3];   
    s32 mTriggerCount; 

    u8 mAngleSettled;  

    u8 pad_045[3];

    struct CollisionVertex {
        s32 x, y;
    };
    CollisionVertex mVertices[8];
};

typedef char cMgSmartball_wing_CollisionVertex_size_must_be_0x8
    [sizeof(cMgSmartball_wing_c::CollisionVertex) == 0x8 ? 1 : -1];
typedef char cMgSmartball_wing_c_size_must_be_0x88[sizeof(cMgSmartball_wing_c) == 0x88 ? 1 : -1];

#endif
