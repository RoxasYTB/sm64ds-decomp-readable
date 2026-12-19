#ifndef DATRSTRAP_C_H
#define DATRSTRAP_C_H

#define BOOKSHELF_STATE_WAIT_BOOKS 0
#define BOOKSHELF_STATE_OPEN_CHIME 1
#define BOOKSHELF_STATE_SLIDE 2
#define BOOKSHELF_STATE_WAIT_CHIME_END 3

#define BOOKSHELF_BOOKS_MASK 7
#define BOOKSHELF_BOOKS_ALL 7
#define BOOKSHELF_FLAG_PLAYER_NEAR 8
#include "base_types.h"
#include "engine/model/model_simple.h"
#include "engine/collision/terrain_mesh_moving.h"
#include "game/actor/game_actor.h"

struct daTrsTrap_c : dActor_c {
    dExtSimpleModel_c mModel;

    dActor_c *mStandingActor;

    u32 mParentUniqueID;
    Vector3 mHomePos;
    s16 mAngVelX;
    s16 mAngVelY;
    s16 mAngVelZ;
    u8  pad_13e[0x2];

    s32 mIndex;
    s32 mRiseProgress;
    u32 mSoundHandle;
    u16 mStateTimer;
    u16 mSoundTimer;
    u8  mState;

    u8  mStepIndex;
    u8  mInitLatch;

    u8  mOccupiedFlag;
    u8 mUnusedFlag;

    u8  mTriggered;
    u8  mVisible;

    u8  mBookFlags;
    s8  mSavedAreaId;
    u8  pad_159[0x3];
    dBgW_KcMbg mMovingMeshCollider;
    Matrix4x3 mClsnMat;

    virtual ~daTrsTrap_c();
    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();

    void UpdateStaircase();
    void UpdateTiltingTrap();
    void UpdateBookshelf();
    void UpdateMerryGoRound();

    void UpdateModelTransform();
    void UpdateClsnMatrix();
    int SettleStaircase(int);
    void UpdateOccupiedFlag();

    static void OnMeshClsnTouch(dBgW *, dActor_c *, dActor_c *);
    void LatchStandingActor(dActor_c *);
    void OnBookSwitch(int m);
};

typedef char daTrsTrap_c_size_must_be_0x354[sizeof(daTrsTrap_c) == 0x354 ? 1 : -1];

#endif
