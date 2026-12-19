enum d_a_obj_wc_obj02_AssetId { ASSET_WC_OBJ02_BMD = 0x06ce, ASSET_WC_OBJ02_KCL = 0x06cf };

#include "game/game_common.h"
#include "game/actors/platform/wet_dry_arrow_lift.h"
#include "game/game_decls.h"
#include "engine/file/shared_file_ref.h"
#include "game/actor/spawn_params.h"
#include "audio/sound_ids.h"

#define OBJ_WC_OBJ02_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT 60

#define OBJ_WC_OBJ02_CLSN_SCALE 0x199
#define OBJ_WC_OBJ02_STATE_MOVE_OUT 1
#define OBJ_WC_OBJ02_STATE_TURN_AT_END 2
#define OBJ_WC_OBJ02_STATE_MOVE_BACK 3
#define OBJ_WC_OBJ02_STATE_TURN_AT_HOME 4

enum d_a_obj_wc_obj02_ActorId {
    ACTOR_PLAYER = 191,
};

void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *p);

extern ModelFile gWcObj02ModelFile;
extern ClsnFile gWcObj02CollisionFile;
extern CLPS_Block sObjWcObj02Clps;

daObjWc_Obj02_c *daObjWc_Obj02_c_classInit() {
    return new daObjWc_Obj02_c();
}

#pragma long_calls on
void daObjWc_Obj02_c::StoodOnCallback(void *collider, daObjWc_Obj02_c *self, dActor_c *other) {
    self->OnStoodOn(other);
}
#pragma long_calls off

void daObjWc_Obj02_c::OnStoodOn(dActor_c *other) {
    unsigned char ok = other->actorID == ACTOR_PLAYER;
    if (ok)
        mTriggered = 1;
}

int daObjWc_Obj02_c::InitResources() {
    {
        BMD_File *bmd = dExtSimpleModel_c::LoadFile(gWcObj02ModelFile);
        mModel.SetFile(bmd, 1, -1);
    }
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    {
        KCL_File *kcl = dBgW_Kc::LoadFile(gWcObj02CollisionFile);
        mMeshCollider.SetFile(kcl, mClsnMat, OBJ_WC_OBJ02_CLSN_SCALE, mAngle.y, sObjWcObj02Clps);
    }
    {
        mPrevAngle.y += DEG(90);
        mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    }
    mMeshCollider.SetStoodOnCallback((::StoodOnCallback)&StoodOnCallback);
    mTravelDist = 0;
    mStateTimer = 0;
    mTriggered = 0;
    mState = 0;
    return 1;
}

int daObjWc_Obj02_c::Behavior() {
    switch (mState) {
    case 0:
        if (mTriggered != 0) {
            PlayBank3SoundAtPosition(NCS_SE_SCT_MMLIFT_START, &mCamSpacePos);
            mState++;
        }
        mHorzSpeed = FX32_CONST(10);
        break;
    case OBJ_WC_OBJ02_STATE_MOVE_OUT:
    case OBJ_WC_OBJ02_STATE_MOVE_BACK:
        UpdatePos(0);
        mTravelDist += mHorzSpeed;
        if (mTravelDist >= FX32_CONST(375)) {
            mTravelDist = 0;
            mState++;
            mStateTimer = 0;
        }
        break;
    case OBJ_WC_OBJ02_STATE_TURN_AT_END:
    case OBJ_WC_OBJ02_STATE_TURN_AT_HOME:
        if (mStateTimer >= OBJ_WC_OBJ02_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT) {
            mPrevAngle.y += DEG(180);
            if (mState == OBJ_WC_OBJ02_STATE_TURN_AT_HOME) {
                mState = 0;
            } else {
                mState++;
                PlayBank3SoundAtPosition(NCS_SE_SCT_MMLIFT_START, &mCamSpacePos);
            }
            mStateTimer = 0;
        } else {
            mStateTimer++;
        }
        break;
    }

    UpdateModelPosAndRotY();
    if (IsClsnInRangeOnScreen(FX32_CONST(256), 0) != 0) {
        UpdateClsnPosAndRot();
    }
    mTriggered = 0;
    return 1;
}

int daObjWc_Obj02_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjWc_Obj02_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    gWcObj02ModelFile.Release();
    gWcObj02CollisionFile.Release();
    return 1;
}

ModelFile gWcObj02ModelFile(ASSET_WC_OBJ02_BMD);
ClsnFile gWcObj02CollisionFile(ASSET_WC_OBJ02_KCL);

extern "C" SpawnInfo<daObjWc_Obj02_c> g_profile_WC_OBJ02 = {
    daObjWc_Obj02_c_classInit, 96, 272, 0x00000002, 0x00000000, 0x00100000, 0x01000000, 0x01000000};
