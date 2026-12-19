enum daDpLift_c_AssetId { ASSET_DP_LIFT_BMD = 0x05e1, ASSET_DP_LIFT_KCL = 0x05e2 };

#include "engine/collision/surface_params.h"
#include "game/actors/platform/pyramid_lift.h"
#include "engine/file/shared_file_ref.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/matrix_stack.h"

#pragma defer_codegen off

#define ACTOR_PLAYER 191

#define DPLIFT_NUM_MARKERS 10
#define DPLIFT_SHAKE_AMPLITUDE 10
#define DPLIFT_SHAKE_FRAMES 8
#define DPLIFT_KCL_SCALE 0x199

extern ModelFile gDpLiftModelFile;
extern ModelFile gKokutenModelFile;
extern ClsnFile gDpLiftCollisionFile;

extern CLPS_Block sDpLiftClps;

daDpLift_c::~daDpLift_c() {}

s32 daDpLift_c::CleanupResources() {
    gKokutenModelFile.Release();
    gDpLiftModelFile.Release();
    gDpLiftCollisionFile.Release();
    return 1;
}

s32 daDpLift_c::Render() {
    mModel.Render(0);
    for (int i = mNextMarker; i < DPLIFT_NUM_MARKERS; i++) {
        Matrix4x3_FromTranslation(&mModel2.mat4x3, mMarkerPositions[i].x >> 3,
                                  mMarkerPositions[i].y >> 3, mMarkerPositions[i].z >> 3);
        mModel2.Render(0);
    }
    return 1;
}

enum { STATE_IDLE, STATE_SHAKE, STATE_SINK, STATE_SETTLE };

s32 daDpLift_c::Behavior() {
    switch (mState) {
    case STATE_IDLE:
        if (mHadClsn) {
            mState = STATE_SHAKE;
            mShakeTimer = 0;
        }
        break;
    case STATE_SHAKE: {
        s16 ang = mShakeTimer << 12;
        s32 wave = FX_MUL(FX_SinIdx((u16)ang >> 4), DPLIFT_SHAKE_AMPLITUDE);
        mPos.y = mBasePos.y + wave;
        if (mShakeTimer == DPLIFT_SHAKE_FRAMES) {
            mState = STATE_SINK;
            mSpeed.y = -FX32_CONST(10);
        }
        mShakeTimer++;
        break;
    }
    case STATE_SINK: {
        if (mPos.y <= mMarkerPositions[mNextMarker].y + FX32_CONST(20))
            mNextMarker++;
        mPos.y += mSpeed.y;
        if (mPos.y < FX32_CONST(128)) {
            mPos.y = FX32_CONST(128);
            mState = STATE_SETTLE;
            mShakeTimer = 0;
        }
        break;
    }
    case STATE_SETTLE: {
        s16 ang = mShakeTimer << 12;
        s32 wave = FX_MUL(FX_SinIdx((u16)ang >> 4), DPLIFT_SHAKE_AMPLITUDE);
        mPos.y = wave + FX32_CONST(128);
        if (mShakeTimer >= DPLIFT_SHAKE_FRAMES) {
            mSpeed.y = 0;
            mPos.y = FX32_CONST(128);
        }
        mShakeTimer++;
        break;
    }
    }
    UpdateModelPosAndRotY();
    if (IsClsnInRange(0, 0))
        UpdateClsnPosAndRot();
    mHadClsn = 0;
    return 1;
}

s32 daDpLift_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gDpLiftModelFile), 1, -1);
    mModel2.SetFile(dExtSimpleModel_c::LoadFile(gKokutenModelFile), 1, -1);
    UpdateClsnPosAndRot();

    KCL_File *kcl = dBgW_Kc::LoadFile(gDpLiftCollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat, DPLIFT_KCL_SCALE, mAngle.y, sDpLiftClps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mMeshCollider.SetStoodOnCallback(&StoodOnCallback);

    mBasePos.x = mPos.x;
    mBasePos.y = mPos.y;
    mBasePos.z = mPos.z;
    mState = 0;
    mHadClsn = 0;

    long spacing = FX32_CONST(460);
    for (int i = 0; i < DPLIFT_NUM_MARKERS; i++) {
        mMarkerPositions[i] = mPos;
        mMarkerPositions[i].y -= (i + 1) * spacing;
    }
    return 1;
}

ModelFile gDpLiftModelFile(ASSET_DP_LIFT_BMD);
ClsnFile gDpLiftCollisionFile(ASSET_DP_LIFT_KCL);

void daDpLift_c::OnStoodOn(dActor_c *rider) {
    int isPlayer = rider->actorID == ACTOR_PLAYER;
    if (isPlayer)
        mHadClsn = true;
}

void daDpLift_c::StoodOnCallback(dBgW *collider, dActor_c *lift, dActor_c *rider) {
    ((daDpLift_c *)lift)->OnStoodOn(rider);
}

daDpLift_c *daDpLift_c_classInit(void) {
    return new daDpLift_c;
}
