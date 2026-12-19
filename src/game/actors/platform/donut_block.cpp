enum daObjRc_Tikuwa_c_AssetId { ASSET_RC_TIKUWA_BMD = 0x06af, ASSET_RC_TIKUWA_KCL = 0x06b0 };

#pragma defer_codegen off

#include "game/actor/spawn_params.h"
#include "game/game_decls.h"
#include "game/actors/platform/donut_block.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"

#define OBJ_RC_TIKUWA_BEHAVIOR_CLSN_TIMER_FRAMES_LIMIT 15

enum daObjRc_Tikuwa_c_ActorId {
    ACTOR_PLAYER = 191,
};

extern ModelFile gRcTikuwaModelFile;
extern ClsnFile gRcTikuwaCollisionFile;

extern CLPS_Block sObjRcTikuwaClps;

daObjRc_Tikuwa_c::~daObjRc_Tikuwa_c() {}

s32 daObjRc_Tikuwa_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    gRcTikuwaModelFile.Release();
    gRcTikuwaCollisionFile.Release();
    return 1;
}

void daObjRc_Tikuwa_c::OnPendingDestroy() {}

#define TIKUWA_STATE_WAIT 0
#define TIKUWA_STATE_FALL 1
#define TIKUWA_STATE_GONE 2

#define TIKUWA_GRAVITY (-0x199)
s32 daObjRc_Tikuwa_c::Render() {
    if (mState != TIKUWA_STATE_GONE)
        mModel.Render(0);
    return 1;
}

s32 daObjRc_Tikuwa_c::Behavior() {
    switch (mState) {
    case TIKUWA_STATE_WAIT:
        if (mHadClsn == 0)
            mClsnTimer = 0;
        else {
            mClsnTimer += 1;
            mHadClsn = 0;
        }
        if (mClsnTimer >= OBJ_RC_TIKUWA_BEHAVIOR_CLSN_TIMER_FRAMES_LIMIT)
            mState = TIKUWA_STATE_FALL;
        break;
    case TIKUWA_STATE_FALL:
        UpdatePos(0);
        dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
        if (mWithMeshClsn.IsOnGround() == 0) {
            if (DistToCPlayer() <= FX32_CONST(2500))
                break;
        }
        TriplePoofDust();
        if (mMeshCollider.IsEnabled() != 0)
            mMeshCollider.Disable();
        mPos.x = mHomePos.x;
        mPos.y = mHomePos.y;
        mPos.z = mHomePos.z;
        mState = TIKUWA_STATE_GONE;
        break;
    case TIKUWA_STATE_GONE: {
        s32 dist = DistToCPlayer();
        if (dist <= FX32_CONST(1000))
            break;
        if (dist < FX32_CONST(2000)) {
            mSpeed.y = 0;
            mClsnTimer = 0;
            mHadClsn = 0;
            mState = TIKUWA_STATE_WAIT;
        }
        break;
    }
    }
    UpdateModelPosAndRotY();
    if (mState != TIKUWA_STATE_GONE) {
        if (IsClsnInRange(FX32_CONST(1500), 0) != 0)
            UpdateClsnPosAndRot();
    }
    return 1;
}

s32 daObjRc_Tikuwa_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gRcTikuwaModelFile), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    KCL_File *kcl = dBgW_Kc::LoadFile(gRcTikuwaCollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.0), mAngle.y, sObjRcTikuwaClps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithVelocity);
    mMeshCollider.SetStoodOnCallback((::StoodOnCallback)&StoodOnCallback);
    mWithMeshClsn.Init(this, FX32_CONST(50), FX32_CONST(100), 0, 0);
    mTerminalVelocity = -FX32_CONST(30);
    mVertAccel = TIKUWA_GRAVITY;
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    return 1;
}

void daObjRc_Tikuwa_c::OnStoodOn(dActor_c *other) {
    unsigned char isPlayer = other->actorID == ACTOR_PLAYER;
    if (isPlayer)
        mHadClsn = 1;
}

void daObjRc_Tikuwa_c::StoodOnCallback(void *collider, daObjRc_Tikuwa_c *self, dActor_c *other) {
    self->OnStoodOn(other);
}

daObjRc_Tikuwa_c *daObjRc_Tikuwa_c_classInit() {
    return new daObjRc_Tikuwa_c;
}

ModelFile gRcTikuwaModelFile(ASSET_RC_TIKUWA_BMD);
ClsnFile gRcTikuwaCollisionFile(ASSET_RC_TIKUWA_KCL);

extern "C" SpawnInfo<daObjRc_Tikuwa_c> g_profile_RC_TIKUWA = {daObjRc_Tikuwa_c_classInit,
                                                              126,
                                                              256,
                                                              0x02000006,
                                                              0x0004b000,
                                                              0x001f4000,
                                                              0x01f40000,
                                                              0x00320000};
