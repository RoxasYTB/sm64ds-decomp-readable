enum daObjCtMecha03_c_AssetId {
    ASSET_CT_MECHA_OBJ03_BMD = 0x05bc,
    ASSET_CT_MECHA_OBJ03_KCL = 0x05bd
};

#include "game/game_common.h"
#include "game/actors/platform/clockwork_pendulum.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "audio/sound_ids.h"

#define OBJ_CT_MECHA03_SHADOW_ALPHA 15
#define OBJ_CT_MECHA03_FAST_ODDS 3
#define OBJ_CT_MECHA03_ACCEL_NORMAL 0xd
#define OBJ_CT_MECHA03_ACCEL_STRONG 0x2a
#define OBJ_CT_MECHA03_PAUSE_MIN_FRAMES 3
#define OBJ_CT_MECHA03_SOUND_LEAD_FRAMES 15

#define CLOCK_SETTING_SLOW 0
#define CLOCK_SETTING_FAST 1
#define CLOCK_SETTING_RANDOM 2
#define CLOCK_SETTING_STOPPED 3

struct CLPS_Block;

extern u8 gLevelEntryBand;
extern const s16 sTTCPendulumInitialAccels[4] = {
    13,
    22,
    13,
    0,
};
extern ModelFile gCtMechaObj03ModelFile;
extern ClsnFile gCtMechaObj03CollisionFile;
extern CLPS_Block sObjCtMecha03Clps;

daObjCtMecha03_c *daObjCtMecha03_c_classInit() {
    return new daObjCtMecha03_c();
}

int daObjCtMecha03_c::InitResources() {
    void *bmd;
    void *kcl;

    bmd = dExtSimpleModel_c::LoadFile(gCtMechaObj03ModelFile);
    mModel.SetFile((BMD_File *)bmd, 1, -1);
    mShadowModel.InitCuboid();

    mSwingDir = 1;
    mSwingAccel = sTTCPendulumInitialAccels[gLevelEntryBand];
    mSwingAngle = DEG(35.706);
    mAngle.z = mSwingAngle;

    UpdateModelMatrix();
    UpdateClsnPosAndRot();

    kcl = dBgW_Kc::LoadFile(gCtMechaObj03CollisionFile);
    mMeshCollider.SetFile((KCL_File *)kcl, mClsnMat, FX32_CONST(1.0), mAngle.y, sObjCtMecha03Clps);

    mMeshCollider.SetClipRadius(FX32_CONST(768));
    mMeshCollider.SetClipOffsetY(-FX32_CONST(512));

    if (gLevelEntryBand != CLOCK_SETTING_STOPPED) {
        mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    }
    return 1;
}

int daObjCtMecha03_c::Behavior() {
    if (gLevelEntryBand != CLOCK_SETTING_STOPPED) {
        if (mSoundTimer != 0) {
            if (DecIfAbove0_Short(&mSoundTimer) == 0) {
                Sound::PlayBank3(NCS_SE_SCT_FURIKO, mCamSpacePos);
            }
        }
        if (DecIfAbove0_Short(&mPauseTimer) == 0) {
            {
                short vx = mSwingDir;
                short vy = mSwingAngle;
                if (vy * vx > 0) {
                    vx = -vx;
                    mSwingDir = vx;
                }
                mSwingSpeed += mSwingAccel * mSwingDir;
            }
            if (gLevelEntryBand == CLOCK_SETTING_RANDOM && mSwingSpeed == 0) {
                u32 roll = RandomIntInternal(&gActorRng.value);
                if (roll % OBJ_CT_MECHA03_FAST_ODDS != 0)
                    mSwingAccel = OBJ_CT_MECHA03_ACCEL_NORMAL;
                else
                    mSwingAccel = OBJ_CT_MECHA03_ACCEL_STRONG;
                if ((roll & 1) == 0) {
                    mPauseTimer = (roll >> 0x1b) + OBJ_CT_MECHA03_PAUSE_MIN_FRAMES;
                }
            }
            if (mSwingSpeed == 0) {
                mSoundTimer = mPauseTimer + OBJ_CT_MECHA03_SOUND_LEAD_FRAMES;
            }
            mSwingAngle += mSwingSpeed;
        }
        mAngle.z = mSwingAngle;
    }

    UpdateModelMatrix();
    UpdateShadow();
    if (IsClsnInRange(FX32_CONST(768), -FX32_CONST(512)) != 0)
        UpdateClsnPosAndRot();
    return 1;
}

int daObjCtMecha03_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjCtMecha03_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    gCtMechaObj03ModelFile.Release();
    gCtMechaObj03CollisionFile.Release();
    return 1;
}

int daObjCtMecha03_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationZXYExt(&mModel.mat4x3, 0, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    int z = mPos.z >> 3;
    mModel.mat4x3.t.z = z;
    return z;
}

void daObjCtMecha03_c::UpdateShadow() {
    Vector3 armOffset;
    Vector3 bobPos;
    Vector3 pos;
    armOffset.y = 0;
    armOffset.y = -FX32_CONST(800);
    bobPos.x = 0;
    bobPos.y = 0;
    bobPos.z = 0;
    armOffset.x = 0;
    armOffset.z = 0;
    Matrix4x3_FromRotationZXYExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    MTX_MultVec43(&armOffset, &gScratchMtx, &bobPos);
    VEC_Add(&bobPos, &mPos, &bobPos);
    {
        int bobY = bobPos.y;
        pos.x = bobPos.x;
        pos.z = bobPos.z;
        pos.y = bobY;
        pos.y = bobY - FX32_CONST(200);
    }
    dBgCh_Gnd rc;
    rc.SetObjAndPos(pos, 0);
    mGroundY = pos.y;
    if (rc.DetectClsn())
        mGroundY = rc.clsnY;
    Matrix4x3_FromRotationY(&mShadowMat, mAngle.y);
    mShadowMat.t.x = bobPos.x >> 3;
    mShadowMat.t.y = mGroundY >> 3;
    mShadowMat.t.z = bobPos.z >> 3;
    DropShadowScaleXYZ(mShadowModel, mShadowMat, FX32_CONST(300), FX32_CONST(300), FX32_CONST(120), OBJ_CT_MECHA03_SHADOW_ALPHA);
}

ModelFile gCtMechaObj03ModelFile(ASSET_CT_MECHA_OBJ03_BMD);
ClsnFile gCtMechaObj03CollisionFile(ASSET_CT_MECHA_OBJ03_KCL);
