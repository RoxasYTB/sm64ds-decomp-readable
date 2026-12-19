#ifndef DAOBJFL_AMILIFT_C_H
#define DAOBJFL_AMILIFT_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"
#include "engine/path/path_cursor.h"

struct daObjFl_Amilift_c : dBgActor_c {
    s32 mSinkOffset;
    s32 mBobOffset;
    s16 mBobPhase;
    u8 pad_32a[2];
    Vector3 mHome;
    u16 mStateFrames;
    u8 mRiderOn;
    u8 mState;
    u8 mAutoRun;
    u8 pad_33d[3];
    s32 mNodeCount;
    s32 mNodeIndex;
    Vector3 mFrom;
    Vector3 mTo;
    PathPtr mPathPtr;

    virtual ~daObjFl_Amilift_c();

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void FaceToward(Vector3 *, Vector3 *);
    int MoveAlongPath();
    void StateBackward();
    int StateForward();
    void StateWait();
    void OnStoodOn(dActor_c *);
    static void StoodOnCallback(dBgW *, daObjFl_Amilift_c *, dActor_c *);

    enum {
        STATE_WAIT = 0,
        STATE_FORWARD = 1,
        STATE_BACKWARD = 2
    };
};

typedef char daObjFl_Amilift_c_size_must_be_0x368[sizeof(daObjFl_Amilift_c) == 0x368 ? 1 : -1];

#endif
