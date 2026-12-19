enum daObjCtMecha11_c_AssetId {
    ASSET_CT_MECHA_OBJ11_BMD = 0x05d0,
    ASSET_CT_MECHA_OBJ11_KCL = 0x05d1
};

#pragma defer_codegen off

#include "game/game_common.h"
#include "game/actors/platform/clockwork_spinning_platform.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_query_ground.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_trigonometry.h"

#define OBJ_CT_MECHA11_SHADOW_ALPHA 15
#define CLOCK_SETTING_RANDOM 2
#define OBJ_CT_MECHA11_CLIP_MAX_DIST FX32_CONST(2000)
#define OBJ_CT_MECHA11_CLIP_BASE FX32_CONST(848)
#define OBJ_CT_MECHA11_RAND_HALF 0x7fff
#define OBJ_CT_MECHA11_PHASE_FRAME_STEP 30
#define OBJ_CT_MECHA11_STOP_FRAMES 5

extern ClsnFile RotatingClockHand_ClsnFile;
extern ModelFile RotatingClockHand_ModelFile;
extern unsigned char gLevelEntryBand;
extern CLPS_Block sObjCtMecha11Clps;

short sTTCSpinnerSpeeds[4] = {
    200,
    600,
    200,
    0,
};

daObjCtMecha11_c::~daObjCtMecha11_c() {}

void daObjCtMecha11_c::UpdateShadow() {
    int d1 = mPos.y - mFloorPosY;
    int ad = d1 < 0 ? -d1 : d1;
    if (ad > OBJ_CT_MECHA11_CLIP_MAX_DIST)
        return;
    int clipD = ad + OBJ_CT_MECHA11_CLIP_BASE;
    int half = ad / 2;
    if (clipD < OBJ_CT_MECHA11_CLIP_BASE)
        clipD = OBJ_CT_MECHA11_CLIP_BASE;
    mClipOffsetY = -half;
    mClipRadius = (int)(clipD + ((unsigned)clipD >> 31)) >> 4;
    Matrix4x3_FromRotationY(&mShadowMat, mAngle.y);
    mShadowMat.t.x = mPos.x >> 3;
    mShadowMat.t.y = mFloorPosY >> 3;
    mShadowMat.t.z = mPos.z >> 3;
    int s = FX_CosIdx((u16)mAngle.x >> 4);
    int sa = s < 0 ? -s : s;
    int scaled = FX_MUL(sa, FX32_CONST(620));
    DropShadowScaleXYZ(mShadowModel, mShadowMat, FX32_CONST(300), FX32_CONST(50), scaled + FX32_CONST(80.0), OBJ_CT_MECHA11_SHADOW_ALPHA);
}

void daObjCtMecha11_c::UpdateModel() {
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

int daObjCtMecha11_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    RotatingClockHand_ModelFile.Release();
    RotatingClockHand_ClsnFile.Release();
    return 1;
}

int daObjCtMecha11_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjCtMecha11_c::Behavior() {
    unsigned char idx = gLevelEntryBand;
    mPrevAngle.x = sTTCSpinnerSpeeds[idx];
    if (idx == CLOCK_SETTING_RANDOM) {
        if (DecIfAbove0_Short(&mRandTimer) == 0) {
            int r = (unsigned short)((unsigned)RandomIntInternal(&gActorRng.value) >> 16);
            if ((unsigned)r >= OBJ_CT_MECHA11_RAND_HALF)
                mRandDirection = 1;
            else
                mRandDirection = -1;
            mRandTimer = ((r % 4 + 1) * OBJ_CT_MECHA11_PHASE_FRAME_STEP);
            mRandFrames = mRandTimer;
        } else {
            if (mRandTimer < mRandFrames - OBJ_CT_MECHA11_STOP_FRAMES) {
                mPrevAngle.x *= mRandDirection;
            } else {
                mPrevAngle.x = 0;
            }
        }
    }
    mMeshCollider.SetClipRadius(FX32_CONST(384));
    mMeshCollider.SetClipOffsetY(FX32_ONE);
    mAngle.x += mPrevAngle.x;
    UpdateModel();
    UpdateShadow();
    if (IsClsnInRange(FX32_CONST(384), FX32_ONE))
        UpdateClsnPosAndRot();
    return 1;
}

int daObjCtMecha11_c::InitResources() {
    BMD_File *mf = dExtSimpleModel_c::LoadFile(RotatingClockHand_ModelFile);
    mModel.SetFile(mf, 1, -1);
    mShadowModel.InitCuboid();
    UpdateModel();
    UpdateClsnPosAndRot();
    KCL_File *kf = dBgW_Kc::LoadFile(RotatingClockHand_ClsnFile);
    mMeshCollider.SetFile(kf, mClsnMat, FX32_CONST(1.0), mAngle.y, sObjCtMecha11Clps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mMeshCollider.SetEdgeToleranceShift(0);
    Vector3 v;
    v.x = mPos.x;
    v.y = mPos.y;
    v.z = mPos.z;
    v.y = v.y - FX32_CONST(10);
    dBgCh_Gnd rg;
    rg.SetObjAndPos(v, 0);
    mFloorPosY = v.y;
    if (rg.DetectClsn() != 0)
        mFloorPosY = rg.clsnY;
    return 1;
}

daObjCtMecha11_c *daObjCtMecha11_c_classInit() {
    return new daObjCtMecha11_c();
}

ModelFile RotatingClockHand_ModelFile(ASSET_CT_MECHA_OBJ11_BMD);
ClsnFile RotatingClockHand_ClsnFile(ASSET_CT_MECHA_OBJ11_KCL);
