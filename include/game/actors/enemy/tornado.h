#ifndef DATOR_C_H
#define DATOR_C_H
#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/model/model_texture_srt.h"

struct daTor_c : dActor_c {
    dCcAc_c mdCcAc_c;

    dBgCh_Actr mWithMeshClsn;

    dExtAnmModel_c mAnmModel;

    dExtAnmTexSRT_c mTextureTransformer;

    dActor_c *mCaughtActor;

    Vector3 mHomePos;
    s32 mChaseRange;             

    u16 mStateTimer;             

    u16 mUnusedTimer;                 
    u16 mChaseTimer;             

    s16 mAngleToHome;            

    s16 mAngleToPlayer;          
    s16 mSpinPhase;              

    s32 mState;                  
    u8  mTriggerCount;           

    u8  pad_361[0x3];
    s32 mParticleHandle0;        

    s32 mParticleHandle1;
    s32 mSoundHandle;            

    virtual ~daTor_c();

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

    void UpdateSpin(s32 scale);
    void State2();
    void State1();
    void State0();
};

typedef char daTor_c_size_must_be_0x370[sizeof(daTor_c) == 0x370 ? 1 : -1];

#endif
