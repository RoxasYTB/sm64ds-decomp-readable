#ifndef DAOBJMARIOCAP_C_H
#define DAOBJMARIOCAP_C_H

#include "base_types.h"
#include "game/actor/enemy.h"
#include "menu/hud/cap_status_icon.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daObjMarioCap_c : dEnemyBase_c {
    dCcAc_c  mdCcAc_c;
    dBgCh_Actr        mWithMeshClsn;
    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c         mShadowModel;

    Matrix4x3           mShadowMat;

    s32 mStateEntry;

    daPly_c *mPlayer;

    Vector3 mHomePos;
    dCapIcon_c mCapIcon;

    s32 mBlinkHidden;
    s32 mType;

    s32 mModelIndex;
    u8  pad_3f8[0x4];

    s16 mSlopeAngle;

    u8  mAnimStarted;

    u8  mDormant;

    u8  mIconKind;

    u8  mTakenStep;

    u8  mPopIn;

    u8 mTaken;

    u16 mStartTimer;
    u8  pad_406[0x2];

    s32 mSavedHorzSpeed;

    s32 mPopScale;

    virtual ~daObjMarioCap_c() {}

    virtual s32   OnYoshiTryEat();

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();
    void OnPendingDestroy();
    void OnTurnIntoEgg(daPly_c &player);

    u32 GetParam1() const;

    void UpdateMatrix();

    int EnterState(void *rec);

    void CheckTouch();

    int InitWait();
    int Wait();
    int InitTimedWait();
    int TimedWait();
    int InitTouchWait();
    int TouchWait();
    int InitTimedWait2();
    int TimedWait2();
    int InitSlide();
    int Slide();
    int InitTaken();
    int Taken();
    int InitAnim();
    int Anim();
    int InitFall();
    int Fall();
    int InitDormant();
    int Dormant();

    enum Type {
        TYPE_RESPAWNING = 4,     

        TYPE_VANISH_LUIGI_A = 6, 
        TYPE_VANISH_LUIGI_B = 7, 

        TYPE_METAL_WARIO_A = 8,  
        TYPE_METAL_WARIO_B = 9,  
        TYPE_START_TAKEN = 19
    };
};

typedef char daObjMarioCap_c_size_must_be_0x410[sizeof(daObjMarioCap_c) == 0x410 ? 1 : -1];

#endif
