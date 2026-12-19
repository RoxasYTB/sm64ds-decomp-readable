enum d_a_obj_fm_battan_AssetId { ASSET_FM_BATTAN_BMD = 0x0616, ASSET_FM_BATTAN_KCL = 0x0617 };

#include "game/actors/object/squasher.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define OBJ_FM_BATTAN_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT 60
#define BATTAN_STATE_WAIT_PLAYER 0
#define BATTAN_STATE_TIP_DOWN 1
#define BATTAN_STATE_LIE 2
#define BATTAN_STATE_RISE 3
#define BATTAN_STATE_WAIT_RESET 4
#define OBJ_FM_BATTAN_DOWN_ACCEL 0x40
#define OBJ_FM_BATTAN_RISE_SPEED 0x80
#define OBJ_FM_BATTAN_DUST_OFFSET FX32_CONST(400)

#define OBJ_FM_BATTAN_SHADOW_ALPHA 15

extern CLPS_Block sFmBattanClpsBlock;

ModelFile gFmBattanModelFile(ASSET_FM_BATTAN_BMD);
ClsnFile gFmBattanCollisionFile(ASSET_FM_BATTAN_KCL);

daObjFm_Battan_c *daObjFm_Battan_c_classInit() {
    return new daObjFm_Battan_c();
}

extern "C" SpawnInfo<daObjFm_Battan_c> g_profile_FM_BATTAN = {
    daObjFm_Battan_c_classInit, 0x0054, 0x0124, 0x02000000, 0, 0x00500000, 0x01000000, 0x01000000};

int daObjFm_Battan_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gFmBattanModelFile), 1, -1);
    mShadowModel.InitCuboid();
    UpdateModelTransform();
    UpdateClsnPosAndRot();

    KCL_File *file = dBgW_Kc::LoadFile(gFmBattanCollisionFile);
    mMeshCollider.SetFile(file, mClsnMat, FX32_CONST(1.0), mAngle.y, sFmBattanClpsBlock);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mMeshCollider.Enable(this);

    mAngVelX = 0;
    mStateTimer = 0;
    mState = 0;
    return 1;
}

int daObjFm_Battan_c::Behavior() {
    switch (mState) {
    case BATTAN_STATE_WAIT_PLAYER:
        if (DistToCPlayer() < FX32_CONST(1000)) {
            mState++;
            Sound::PlayBank3(NCS_SE_SCT_WALL_DOWN, mCamSpacePos);
        }
        break;

    case BATTAN_STATE_TIP_DOWN:
        mAngVelX -= OBJ_FM_BATTAN_DOWN_ACCEL;
        if (mAngVelX <= -FX32_CONST(1.0))
            mAngVelX = -DEG(22.5);
        mAngle.x += mAngVelX;
        if (mAngle.x <= -DEG(90)) {
            Vector3 offset;
            Vector3 pos;
            Vector3 dustPos;

            mAngle.x = -DEG(90);
            mAngVelX = 0;
            mStateTimer = 0;

            pos = mPos;
            Earthquake(pos, FX32_CONST(16384));
            Sound::PlayBank3(NCS_SE_SCT_WALL_HIT, mCamSpacePos);

            offset.x = FX_MUL(FX_SinIdx((u16)mAngle.y >> 4), -OBJ_FM_BATTAN_DUST_OFFSET);
            offset.z = FX_MUL(FX_CosIdx((u16)mAngle.y >> 4), -OBJ_FM_BATTAN_DUST_OFFSET);
            VEC_Add(&offset, &mPos, &offset);

            dustPos.x = offset.x;
            dustPos.y = offset.y;
            dustPos.z = offset.z;
            SpawnBossLandingDust(&dustPos, 1);
            mState++;
        }
        break;

    case BATTAN_STATE_LIE:
        if (mStateTimer >= OBJ_FM_BATTAN_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT) {
            mAngVelX = OBJ_FM_BATTAN_RISE_SPEED;
            mState++;
            Sound::PlayBank3(NCS_SE_SCT_WALL_UP, mCamSpacePos);
        } else {
            mStateTimer++;
        }
        break;

    case BATTAN_STATE_RISE:
        mAngle.x += mAngVelX;
        if (mAngle.x >= 0) {
            mAngVelX = 0;
            mAngle.x = 0;
            mStateTimer = 0;
            mState++;
        }
        break;

    case BATTAN_STATE_WAIT_RESET:
        if (mStateTimer >= OBJ_FM_BATTAN_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT)
            mState = 0;
        else
            mStateTimer++;
        break;
    }

    UpdateModelTransform();
    UpdateClsnPosAndRot();
    UpdateShadow();
    return 1;
}

int daObjFm_Battan_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjFm_Battan_c::CleanupResources() {
    mMeshCollider.Disable();
    gFmBattanModelFile.Release();
    gFmBattanCollisionFile.Release();
    return 1;
}

void daObjFm_Battan_c::UpdateModelTransform() {
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

void daObjFm_Battan_c::UpdateShadow() {
    int tableIndex = (u16)mAngle.x >> 4;
    int sinX = FX_SinIdx(tableIndex);
    int depth = FX_MUL(sinX, FX32_CONST(1180));

    Matrix4x3_FromRotationY(&mShadowMat, mAngle.y);
    mShadowMat.t.x = mPos.x >> 3;
    mShadowMat.t.y = mPos.y >> 3;
    mShadowMat.t.z = mPos.z >> 3;
    DropShadowScaleXYZ(mShadowModel, mShadowMat, FX32_CONST(600), FX32_CONST(50), -depth, OBJ_FM_BATTAN_SHADOW_ALPHA);
}
