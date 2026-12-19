#include "game/actors/platform/path_following_lift.h"
#include "game/game_mode.h"
#include "game/stage/area_ids.h"
#include "game/actor/spawn_params.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/file/shared_file_ref.h"
#include "nitro/fx/fx_types.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define OBJ_PATH_LIFT_BLINK_FRAMES 0x5a
#define OBJ_PATH_LIFT_INIT_RESOURCES_TIMER_FRAMES 180

#define OBJ_PATH_LIFT_SHADOW_ALPHA 15

extern CLPS_Block gPathLiftClps;
extern signed char gCurrentSublevel;
extern unsigned char gGameMode;

extern ModelFile gKokutenModelFile;

enum daObjPathLift_c_AssetId {
    ASSET_OBJ_PATHLIFT_BMD = 0x9c0d,
    ASSET_OBJ_PATHLIFT_KCL = 0x9c0e
};

extern ModelFile gObjPathliftModelFile;
extern ClsnFile gObjPathliftCollisionFile;

daObjPathLift_c *daObjPathLift_c_classInit() {
    return new daObjPathLift_c();
}

extern "C" SpawnInfo<daObjPathLift_c> g_profile_PATH_LIFT = {
    daObjPathLift_c_classInit, 0x001f, 0x012b, 0x00000002, 0, 0x00300000, 0x01000000, 0x01000000,
};

int daObjPathLift_c::InitResources() {
    Vector3 pos;
    dExtSimpleModel_c::LoadFile(gKokutenModelFile);
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gObjPathliftModelFile), 1, -1);
    mShadowModel.InitCuboid();
    UpdateModelMatrix();
    UpdateClsnPosAndRot();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(gObjPathliftCollisionFile), mClsnMat, FX32_CONST(1.0), mAngle.y,
                          gPathLiftClps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);
    mPathSpeed = FX32_CONST(10);
    mHorzSpeed = mPathSpeed;
    BaseInitResources();
    mPathDirection = 1;
    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    pos.y -= FX32_CONST(20);
    {
        dBgCh_Gnd rg;
        int b;
        rg.SetObjAndPos(pos, 0);
        mGroundY = pos.y;
        if (rg.DetectClsn() != 0)
            mGroundY = rg.clsnY;
        mRespawnAfterFall = 1;
        b = (gGameMode == GAME_MODE_VS);
        if (b)
            mTimer = OBJ_PATH_LIFT_INIT_RESOURCES_TIMER_FRAMES;
    }
    return 1;
}

static inline int IsVsMode(void) {
    return gGameMode == GAME_MODE_VS;
}

int daObjPathLift_c::Behavior() {
    UpdatePathModels();
    BaseBehavior();
    if (Vec3_Dist(&mPos, &mPrevPos) != 0) {
        if (DecIfAbove0_Byte(&mTimer) == 0) {
            mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_MOVE, mCamSpacePos, 0);
        }
    }
    UpdateModelMatrix();
    UpdateClsnPosAndRot();
    UpdateShadow();
    mMeshCollider.SetClipRadius(FX32_CONST(336));
    mMeshCollider.SetClipOffsetY(FX32_ONE);
    if (IsVsMode()) {
        if (mMeshCollider.IsEnabled() == 0) {
            mMeshCollider.Enable(this);
        }
    } else {
        IsClsnInRange(0, 0);
    }
    return 1;
}

int daObjPathLift_c::Render() {
    unsigned short h = mWaitTimer;
    if (h < OBJ_PATH_LIFT_BLINK_FRAMES) {
        if (h & 1)
            return 1;
    }
    RenderPathModels();
    mModel.Render(0);
    return 1;
}

int daObjPathLift_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    gKokutenModelFile.Release();
    gObjPathliftModelFile.Release();
    gObjPathliftCollisionFile.Release();
    return 1;
}

int daObjPathLift_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, 0);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    int z = mPos.z >> 3;
    mModel.mat4x3.t.z = z;
    return z;
}

void daObjPathLift_c::UpdateShadow() {
    int scaleZ;
    int yOff;
    int groundDepth;
    int sinVal;
    int cosVal;
    int t;

    if (gCurrentSublevel == SUBLEVEL_CAVE)
        return;
    if (mGroundY > mPos.y)
        return;

    groundDepth = (mPos.y - mGroundY) + FX32_CONST(100);

    sinVal = FX_SinIdx((u16)mAngle.x >> 4);
    yOff = FX_MUL(sinVal, FX32_CONST(380));
    if (yOff < 0)
        yOff = -yOff;
    cosVal = FX_CosIdx((u16)mAngle.x >> 4);
    scaleZ = FX_MUL(cosVal, FX32_CONST(380));
    if (scaleZ < 0)
        scaleZ = -scaleZ;

    Matrix4x3_FromRotationY(&mShadowMat, mAngle.y);
    mShadowMat.t.x = mPos.x >> 3;
    mShadowMat.t.y = (mPos.y - yOff) >> 3;
    mShadowMat.t.z = mPos.z >> 3;

    t = gGameMode == GAME_MODE_VS;
    if (t != false) {
        DropShadowScaleXYZ(mShadowModel, mShadowMat, FX32_CONST(280), FX32_CONST(2000), scaleZ, OBJ_PATH_LIFT_SHADOW_ALPHA);
    } else {
        DropShadowScaleXYZ(mShadowModel, mShadowMat, FX32_CONST(280), groundDepth, scaleZ, OBJ_PATH_LIFT_SHADOW_ALPHA);
    }
}

ModelFile gObjPathliftModelFile(ASSET_OBJ_PATHLIFT_BMD);
ClsnFile gObjPathliftCollisionFile(ASSET_OBJ_PATHLIFT_KCL);
