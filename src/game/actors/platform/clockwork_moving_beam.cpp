enum daObjCtMecha09_c_AssetId {
    ASSET_CT_MECHA_OBJ09_BMD = 0x05cc,
    ASSET_CT_MECHA_OBJ09_KCL = 0x05cd
};

#pragma defer_codegen off

#include "game/actors/platform/clockwork_moving_beam.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"

#define OBJ_CT_MECHA09_DISTANCE_PARAM_MASK 0xff

#define OBJ_CT_MECHA09_SHADOW_ALPHA 15
#define CLOCK_SETTING_RANDOM 2
#define OBJ_CT_MECHA09_SHADOW_Y FX32_CONST(1)
#define OBJ_CT_MECHA09_RAND_HALF 0x7fff
#define OBJ_CT_MECHA09_LEG_STEPS 6
#define OBJ_CT_MECHA09_LEG_STEP_FRAMES 30
#define OBJ_CT_MECHA09_STOP_FRAMES 5
#define OBJ_CT_MECHA09_DISTANCE_UNSET 0xff

extern ClsnFile gCtMechaObj09CollisionFile;
extern ModelFile gCtMechaObj09ModelFile;
extern u8 gLevelEntryBand;
s32 sTTCElevatorSpeeds[4] = {
    0x6000,
    0xa000,
    0x6000,
    0x0,
};

extern CLPS_Block sObjCtMecha09Clps;

daObjCtMecha09_c::~daObjCtMecha09_c() {}

void daObjCtMecha09_c::UpdateShadow() {
    int d = mPos.y - mGroundY;
    if (d < 0)
        d = -d;
    if (d > FX32_CONST(2000))
        return;
    Matrix4x3_FromRotationY(&mShadowMat, mAngle.y);
    mShadowMat.t.x = mPos.x >> 3;
    mShadowMat.t.y = (mGroundY + OBJ_CT_MECHA09_SHADOW_Y) >> 3;
    mShadowMat.t.z = mPos.z >> 3;
    DropShadowScaleXYZ(mShadowModel, mShadowMat, FX32_CONST(480), FX32_CONST(50), FX32_CONST(250), OBJ_CT_MECHA09_SHADOW_ALPHA);
}

int daObjCtMecha09_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    gCtMechaObj09ModelFile.Release();
    gCtMechaObj09CollisionFile.Release();
    return 1;
}

int daObjCtMecha09_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjCtMecha09_c::Behavior() {
    u8 setting = gLevelEntryBand;
    mSpeed.y = mDirection * sTTCElevatorSpeeds[setting];

    if (setting == CLOCK_SETTING_RANDOM) {
        if (DecIfAbove0_Short(&mLegTimer) == 0) {
            u16 rnd = (u32)RandomIntInternal(&gActorRng.value) >> 16;
            if (rnd >= OBJ_CT_MECHA09_RAND_HALF)
                mDirection = 1;
            else
                mDirection = -1;
            mLegTimer = (rnd % OBJ_CT_MECHA09_LEG_STEPS + 1) * OBJ_CT_MECHA09_LEG_STEP_FRAMES;
            mLegLength = mLegTimer;
        } else if (mLegTimer >= mLegLength - OBJ_CT_MECHA09_STOP_FRAMES) {
            mSpeed.y = 0;
        }
    }

    UpdatePos(0);

    {
        int y = mPos.y;
        int lo = mStartPosY;
        int hi = mEndPosY;
        int in = 0;
        if (y >= lo)
            in = (y <= hi);
        if (in == 0) {
            mPos.y = (y < lo) ? lo : ((y > hi) ? hi : y);
            mDirection = -mDirection;
        }
    }

    UpdateModelPosAndRotY();
    UpdateShadow();
    if (IsClsnInRange(0, 0) != 0)
        UpdateClsnPosAndRot();
    return 1;
}

int daObjCtMecha09_c::InitResources() {
    BMD_File *bmd;
    KCL_File *kcl;
    Vector3 pos;

    bmd = dExtSimpleModel_c::LoadFile(gCtMechaObj09ModelFile);
    mModel.SetFile(bmd, 1, -1);
    mShadowModel.InitCuboid();
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    kcl = dBgW_Kc::LoadFile(gCtMechaObj09CollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.0), mAngle.y, sObjCtMecha09Clps);

    mStartPosY = mPos.y;
    {
        int distance = param1 & OBJ_CT_MECHA09_DISTANCE_PARAM_MASK;
        if (distance != OBJ_CT_MECHA09_DISTANCE_UNSET && distance != 0)
            mEndPosY = distance * FX32_CONST(10) + mStartPosY;
        else
            mEndPosY = mStartPosY + FX32_CONST(500);
    }
    mTerminalVelocity = -FX32_CONST(60);
    mSpeed.y = FX32_CONST(6);
    mDirection = 1;

    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    pos.y -= FX32_CONST(10);
    dBgCh_Gnd ray;
    ray.SetObjAndPos(pos, 0);
    mGroundY = pos.y;
    if (ray.DetectClsn())
        mGroundY = ray.clsnY;
    return 1;
}

daObjCtMecha09_c *daObjCtMecha09_c_classInit() {
    return new daObjCtMecha09_c();
}

ModelFile gCtMechaObj09ModelFile(ASSET_CT_MECHA_OBJ09_BMD);
ClsnFile gCtMechaObj09CollisionFile(ASSET_CT_MECHA_OBJ09_KCL);

u8 sCtMecha09BssTail[0xc];
