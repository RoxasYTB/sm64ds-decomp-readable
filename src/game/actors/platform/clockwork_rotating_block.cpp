enum daObjCtRotateBlock_c_AssetId {
    ASSET_CT_MECHA_OBJ01_BMD = 0x05b6,
    ASSET_CT_MECHA_OBJ01_KCL = 0x05b7,
    ASSET_CT_MECHA_OBJ01A_BMD = 0x05b8,
    ASSET_CT_MECHA_OBJ02_BMD = 0x05b9,
    ASSET_CT_MECHA_OBJ02_KCL = 0x05ba,
    ASSET_CT_MECHA_OBJ02A_BMD = 0x05bb
};

#include "game/game_decls.h"

#define OBJ_CT_ROTATE_BLOCK_BEHAVIOR_WAIT_TIMER_FRAMES 6

#define OBJ_CT_ROTATE_BLOCK_CLSN_SCALE 0x199
u8 sTTCRotatingSolidInitialDelays[4] = {
    120,
    40,
    0,
    0,
};
s16 sCtRotateBlockTurnSteps[2] = {
    0x4000,
    0x5555,
};
#include "game/actors/platform/clockwork_rotating_block.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "audio/sound_player.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define OBJ_CT_ROTATE_BLOCK_SHADOW_ALPHA 15

#define CLOCK_SETTING_SLOW 0
#define CLOCK_SETTING_FAST 1
#define CLOCK_SETTING_RANDOM 2
#define CLOCK_SETTING_STOPPED 3
#define OBJ_CT_ROTATE_BLOCK_ACTOR_A 0x6c
#define OBJ_CT_ROTATE_BLOCK_ACTOR_B 0x6d
#define OBJ_CT_ROTATE_BLOCK_STATE_WAIT_DROP 0
#define OBJ_CT_ROTATE_BLOCK_STATE_FALL 1
#define OBJ_CT_ROTATE_BLOCK_STATE_TURN 2
#define OBJ_CT_ROTATE_BLOCK_MAX_FLOOR_DIST 0x9c4000
#define OBJ_CT_ROTATE_BLOCK_SHADOW_RADIUS FX32_CONST(50)
#define OBJ_CT_ROTATE_BLOCK_SHADOW_RADIUS_UNEVEN 0x17c000
#define OBJ_CT_ROTATE_BLOCK_SHADOW_Y FX32_CONST(1)
#define OBJ_CT_ROTATE_BLOCK_TURN_STEP 0x4b0
#define OBJ_CT_ROTATE_BLOCK_WAIT_STEPS 7
#define OBJ_CT_ROTATE_BLOCK_WAIT_STEP_FRAMES 20
#define OBJ_CT_ROTATE_BLOCK_WAIT_MIN_FRAMES 5

#define MFLAG_OFF_SCREEN 0x8

struct CtRotateBlockFiles {
    ModelFile *model;
    ClsnFile *collision;
    CLPS_Block *clps;
};
extern CtRotateBlockFiles sCtRotateBlockFiles[2];

extern u8 gLevelEntryBand;

#pragma defer_codegen off

daObjCtRotateBlock_c::~daObjCtRotateBlock_c() {}

void daObjCtRotateBlock_c::UpdateShadow() {
    int d, b;
    int bval = mFloorY;
    int aval = mPos.y;
    int diff = aval - bval;
    if (diff < 0)
        diff = -diff;
    if (diff > OBJ_CT_ROTATE_BLOCK_MAX_FLOOR_DIST)
        return;
    b = OBJ_CT_ROTATE_BLOCK_SHADOW_RADIUS;
    d = FX32_CONST(400);
    if (mUnevenGround) {
        b = OBJ_CT_ROTATE_BLOCK_SHADOW_RADIUS_UNEVEN;
        d = b;
    }
    Matrix4x3_FromRotationY(&mShadowMat, mAngle.y);
    mShadowMat.t.x = mPos.x >> 3;
    mShadowMat.t.y = (mFloorY + OBJ_CT_ROTATE_BLOCK_SHADOW_Y) >> 3;
    mShadowMat.t.z = mPos.z >> 3;
    {
        int s = FX_SinIdx((u16)(s16)(mAngle.z << 1) >> 4);
        int sa = s < 0 ? -s : s;
        int depthAdd = FX_MUL(sa, FX32_CONST(100));
        DropShadowScaleXYZ(mShadowModel, mShadowMat, d + depthAdd, b, d, OBJ_CT_ROTATE_BLOCK_SHADOW_ALPHA);
    }
}

void daObjCtRotateBlock_c::UpdateClsn() {
    mClsnMat = mModel.mat4x3;
    mClsnMat.t.x = mPos.x;
    mClsnMat.t.y = mPos.y + mOffsetY;
    mClsnMat.t.z = mPos.z;
    mMeshCollider.Transform(mClsnMat, mAngle.y);
}

void daObjCtRotateBlock_c::UpdateModel() {
    Matrix4x3_FromRotationZXYExt(&mModel.mat4x3, 0, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = (mPos.y + mOffsetY) >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
    Matrix4x3_FromRotationY(&mRotatingModel.mat4x3, mAngle.y);
    mRotatingModel.mat4x3.t.x = mModel.mat4x3.t.x;
    mRotatingModel.mat4x3.t.y = mPos.y >> 3;
    mRotatingModel.mat4x3.t.z = mModel.mat4x3.t.z;
}

int daObjCtRotateBlock_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    sCtRotateBlockModelFiles[mVariant]->Release();
    sCtRotateBlockFiles[mVariant].model->Release();
    sCtRotateBlockFiles[mVariant].collision->Release();
    return 1;
}

int daObjCtRotateBlock_c::Render() {
    int flags;
    int b;
    flags = mFlags;
    b = flags & MFLAG_OFF_SCREEN;
    b = (b != 0);
    if (!b) {
        mModel.Render(0);
        mRotatingModel.Render(0);
    }
    return 1;
}

int daObjCtRotateBlock_c::Behavior() {
    if (gLevelEntryBand != CLOCK_SETTING_STOPPED) {
        switch (mState) {
        case OBJ_CT_ROTATE_BLOCK_STATE_WAIT_DROP:
            if (DecIfAbove0_Short(&mWaitTimer) != 0)
                break;
            Sound::PlayBank3(NCS_SE_SCT_CHAIR_DOWN, mCamSpacePos);
            mState++;
            mSpeed.y = -FX32_CONST(5);
            break;
        case OBJ_CT_ROTATE_BLOCK_STATE_FALL:
            mSpeed.y += FX32_CONST(0.5);
            mOffsetY += mSpeed.y;
            if (mOffsetY < 0)
                break;
            mOffsetY = 0;
            mWaitTimer = OBJ_CT_ROTATE_BLOCK_BEHAVIOR_WAIT_TIMER_FRAMES;
            mState++;
            break;
        case OBJ_CT_ROTATE_BLOCK_STATE_TURN:
            if (DecIfAbove0_Short(&mWaitTimer) != 0)
                break;
            if (ApproachLinear(mAngle.z, mTargetAngleZ, OBJ_CT_ROTATE_BLOCK_TURN_STEP) == 0)
                break;
            Sound::PlayBank3(NCS_SE_SCT_METALBALL_BOUND, mCamSpacePos);
            mState = 0;
            mWaitTimer = sTTCRotatingSolidInitialDelays[gLevelEntryBand];
            if (gLevelEntryBand == CLOCK_SETTING_RANDOM)
                mWaitTimer = (unsigned int)RandomIntInternal(&gActorRng.value) % OBJ_CT_ROTATE_BLOCK_WAIT_STEPS * OBJ_CT_ROTATE_BLOCK_WAIT_STEP_FRAMES + OBJ_CT_ROTATE_BLOCK_WAIT_MIN_FRAMES;
            mTargetAngleZ += sCtRotateBlockTurnSteps[mVariant];
            break;
        }
    }
    UpdateModel();
    UpdateShadow();
    if (IsClsnInRange(0, 0))
        UpdateClsn();
    return 1;
}

int daObjCtRotateBlock_c::InitResources() {
    u16 id = actorID;

    if (id != OBJ_CT_ROTATE_BLOCK_ACTOR_A) {
        if (id == OBJ_CT_ROTATE_BLOCK_ACTOR_B) {
            mVariant = 1;
        }
    } else {
        mVariant = 0;
    }

    u8 idx = mVariant;
    {
        BMD_File *bmd = dExtSimpleModel_c::LoadFile(*sCtRotateBlockFiles[idx].model);
        mModel.SetFile(bmd, 1, -1);
    }

    {
        BMD_File *bmd = dExtSimpleModel_c::LoadFile(*sCtRotateBlockModelFiles[mVariant]);
        mRotatingModel.SetFile(bmd, 1, -1);
    }

    mShadowModel.InitCuboid();

    mTargetAngleZ = sCtRotateBlockTurnSteps[mVariant];

    UpdateModel();
    UpdateClsn();

    idx = mVariant;
    if (idx == 0) {
        KCL_File *kcl = dBgW_Kc::LoadFile(*sCtRotateBlockFiles[idx].collision);
        mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.0), mAngle.y, *sCtRotateBlockFiles[idx].clps);
    } else {
        KCL_File *kcl = dBgW_Kc::LoadFile(*sCtRotateBlockFiles[idx].collision);
        mMeshCollider.SetFile(kcl, mClsnMat, OBJ_CT_ROTATE_BLOCK_CLSN_SCALE, mAngle.y, *sCtRotateBlockFiles[idx].clps);
    }

    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);

    {
        Vector3 va;
        Vector3 vb;
        mWaitTimer = sTTCRotatingSolidInitialDelays[gLevelEntryBand];
        va.x = 0;
        va.z = 0;
        vb.x = 0;
        vb.y = 0;
        vb.z = 0;
        va.y = 0;
        va.x = FX32_CONST(100);
        va.z = FX32_CONST(100);

        Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
        MTX_MultVec43(&va, &gScratchMtx, &vb);
        VEC_Add(&vb, &mPos, &vb);
        vb.y -= FX32_CONST(210);

        dBgCh_Gnd ground;
        ground.SetObjAndPos(vb, 0);
        mFloorY = vb.y;
        if (ground.DetectClsn() != 0) {
            mFloorY = ground.clsnY;
        }

        vb.x = mPos.x;
        vb.y = mPos.y;
        vb.z = mPos.z;
        vb.y -= FX32_CONST(210);

        ground.SetObjAndPos(vb, 0);
        s32 probeFloor = vb.y;
        if (ground.DetectClsn() != 0) {
            probeFloor = ground.clsnY;
        }
        if (probeFloor != mFloorY) {
            mUnevenGround = 1;
        }
    }

    return 1;
}

daObjCtRotateBlock_c *daObjCtRotateBlock_c_classInit_CT_MECHA02() {
    return new daObjCtRotateBlock_c();
}

daObjCtRotateBlock_c *daObjCtRotateBlock_c_classInit_CT_MECHA01() {
    return new daObjCtRotateBlock_c();
}

ModelFile gCtMechaObj01ModelFile(ASSET_CT_MECHA_OBJ01_BMD);
ModelFile gCtMechaObj02ModelFile(ASSET_CT_MECHA_OBJ02_BMD);
ModelFile gCtMechaObj01aModelFile(ASSET_CT_MECHA_OBJ01A_BMD);
ModelFile gCtMechaObj02aModelFile(ASSET_CT_MECHA_OBJ02A_BMD);
ClsnFile gCtMechaObj01CollisionFile(ASSET_CT_MECHA_OBJ01_KCL);
ClsnFile gCtMechaObj02CollisionFile(ASSET_CT_MECHA_OBJ02_KCL);
extern ModelFile *const sCtRotateBlockModelFiles[2] = {
    &gCtMechaObj01aModelFile,
    &gCtMechaObj02aModelFile,
};
