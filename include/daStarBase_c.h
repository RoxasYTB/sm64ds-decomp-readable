#ifndef DASTARBASE_C_H
#define DASTARBASE_C_H
#include "dActor_c.h"
#include "dExtSimpleModel_c.h"
#include "dExtShadowModel_c.h"
#include "dCcAcPos_c.h"
#include "math/Matrix.h"

struct daStar_c;

struct daStarBase_c : dActor_c {
    dCcAcPos_c mdCcAcPos_c;

    dExtSimpleModel_c mModel;

    dExtShadowModel_c mShadowModel;
    Matrix4x3 mShadowMtx;
    Vector3 mSpawnPos;           

    s32 mGroundY;                

    u32 mLinkedStarID;           

    dActor_c *mHitActor;         

    u16 mAppearTimer;            

    s16 mLinkedStarDeathTableID; 

    u8  mState;
    u8  mStarID;
    u8  mLinkedStarState;   

    struct FlagBits {
        u8 hold : 1;        
        u8 visible : 1;     
        u8 spawned : 1;     
        u8 refresh : 1;     
        u8 pad_4 : 4;
    };
    union {
        u8  mFlags;
        FlagBits mBits;
    };
    virtual ~daStarBase_c() {}
    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();

    void SpawnRedCoinStarIfNecessary();

    void Collect();

    void LinkSilverStarAndStarMarker(daStar_c *star);
};

typedef char StarMarker_size_must_be_0x1dc[sizeof(struct daStarBase_c) == 0x1dc ? 1 : -1];

#endif
