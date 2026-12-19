//cpp
/* Production translation unit for ov065/daObjCtMecha05_c.
 *
 * What stays, and why:
 * - dBgW::SetBeforeClsnCallback stores dBgW+0x18 (beforeClsnCallback); dBgW::SetClipRadius
 *   stores +0x0c; dBgW::SetClipOffsetY stores +0x10
 * - sTTCMovingBarDelays / sTTCMovingBarRandomDelays; TTC_MovingBar_ModelFile /
 *   TTC_MovingBar_ClsnFile are symbols.txt BSS labels shared with the
 *   neighbouring class
 * - return new emits homeless _ZN10dBgActor_cD2Ev; compiler-only policy
 *   deadstrips it
 *
 * mwccarm emits ordinary functions in reverse source order, so the nine
 * definitions below intentionally run from the highest retail address back
 * toward the compiler-owned destructor group. Keep the factory first.
 *
 * The factory is `return new` in this file.
 *
 * S41: D1 daObjCtMecha05_c::~daObjCtMecha05_c size 0x4c, D0 daObjCtMecha05_c::~daObjCtMecha05_c size 0x60; no separate body,
 * inline virtual destructor + vtable emits D1 then D0, no D2.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjCtMecha05_c_AssetId {
    ASSET_CT_MECHA_OBJ05_BMD = 0x05c2,
    ASSET_CT_MECHA_OBJ05_KCL = 0x05c3
};

#include "common.h"
#include "daObjCtMecha05_c.h"
#include "SpawnInfo.h"
#include "dBgCh_Gnd.h"
#include "SharedFilePtr.h"
#include "dBgW.h"
#include "nitro/fx/fx.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "LevelRng.h"
#include "nitro/fx/fx_trig.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_CT_MECHA05_BEHAVIOR_STATE_TIMER_FRAMES 30

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define OBJ_CT_MECHA05_CLSN_SCALE 0x199

/* Opacity (0..31) of the drop shadow. */
#define OBJ_CT_MECHA05_SHADOW_ALPHA 15
#define OBJ_CT_MECHA05_WAIT_RANGE 100 /* the random wait is 0..99 frames */
#define OBJ_CT_MECHA05_WAIT_MIN_FRAMES 20 /* plus this */
#define OBJ_CT_MECHA05_PULL_BACK_ACCEL 0xbae /* mHorzSpeed gained per frame while it pulls back (fx32, about 0.7) */
#define OBJ_CT_MECHA05_REST_SPEED FX32_CONST(8) /* |mHorzSpeed| below this at the end of the travel counts as stopped */
#define OBJ_CT_MECHA05_RETURN_ACCEL 0x6666 /* mHorzSpeed change per frame toward the midpoint (fx32, about 6.4) */
#define OBJ_CT_MECHA05_DAMP 0x2599 /* factor (fx32, about 2.3) applied to that change while the speed has the opposite sign */
#define OBJ_CT_MECHA05_RESET_ODDS_MASK 3 /* it resets to its home when a random value masked by this is 0 */
#define OBJ_CT_MECHA05_DELAY_MASK 3 /* index mask into sTTCMovingBarRandomDelays */
#define OBJ_CT_MECHA05_SHADOW_Z (-FX32_CONST(325)) /* z of the shadow, relative to the bar */

/* mState. */
#define STATE_WAIT 0
#define STATE_PULL_BACK 1
#define STATE_SWING 2
#define STATE_RETURN 3

/* gLevelEntryBand in TTC: the clock-hand setting the level was entered with. */
#define CLOCK_SETTING_SLOW 0
#define CLOCK_SETTING_FAST 1
#define CLOCK_SETTING_RANDOM 2
#define CLOCK_SETTING_STOPPED 3

/* File-scope objects at the end of this file construct the two resource
 * handles (model file 0x5c2, collision file 0x5c3). mwcc emits
 * __sinit_d_a_obj_ct_mecha05.cpp from those definitions. The definitions
 * carry the TU's TTC_MovingBar_* names the code already uses; the retired
 * shard's data_ov065_* labels for the same addresses are dropped from
 * symbols.txt, and their stale decl_common.h lines with them (S42). */

extern ModelFile TTC_MovingBar_ModelFile;
extern ClsnFile TTC_MovingBar_ClsnFile;

extern u8 gLevelEntryBand;
extern const s16 sTTCMovingBarDelays[4] = {
    55,
    30,
    55,
    0,
};
s8 sTTCMovingBarRandomDelays[4] = {
    1,
    12,
    55,
    100,
};
extern CLPS_Block sObjCtMecha05Clps;

/* CT_MECHA05 is the literal ROM registry ID. The g_profile spelling is a
 * lineage-supported reconstruction. */
daObjCtMecha05_c *daObjCtMecha05_c_classInit();
extern "C" SpawnInfo<daObjCtMecha05_c> g_profile_CT_MECHA05 = {
    daObjCtMecha05_c_classInit, 0x0071, 0x00ec, 0x00000002, 0, 0x00600000, 0x01000000, 0x02000000};

/* -------------------------------------------------------------------------- */
daObjCtMecha05_c *daObjCtMecha05_c_classInit() {
    return new daObjCtMecha05_c();
}

/* -------------------------------------------------------------------------- */
int daObjCtMecha05_c::InitResources() {
    BMD_File *modelFile = dExtSimpleModel_c::LoadFile(TTC_MovingBar_ModelFile);
    mModel.SetFile(modelFile, 1, -1);
    mShadowModel.InitCuboid();
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    KCL_File *collisionFile = dBgW_Kc::LoadFile(TTC_MovingBar_ClsnFile);
    mMeshCollider.SetFile(collisionFile, mClsnMat, OBJ_CT_MECHA05_CLSN_SCALE, mAngle.y, sObjCtMecha05Clps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mMeshCollider.SetClipRadius(FX32_CONST(448));
    mMeshCollider.SetClipOffsetY(FX32_ONE);
    mPrevAngle.y = mAngle.y;
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mStateTimer = sTTCMovingBarDelays[gLevelEntryBand];

    Vector3 position;
    position.x = mPos.x;
    position.y = mPos.y;
    position.z = mPos.z;
    position.y = position.y - FX32_CONST(10);
    dBgCh_Gnd ground;
    ground.SetObjAndPos(position, 0);
    mGroundY = position.y;
    if (ground.DetectClsn())
        mGroundY = ground.clsnY;
    return 1;
}

/* -------------------------------------------------------------------------- */
/* mHorzSpeed is reused here as a fix12 travel accumulator rather than a
 * physical speed. */
int daObjCtMecha05_c::Behavior() {
    if (gLevelEntryBand == CLOCK_SETTING_STOPPED) {
        int ang;
        /* ldrh, not the ldrsh a plain s16 mPrevAngle.y read would emit. */
        ang = (u16)mPrevAngle.y;
        mPos.x = mHomePos.x + FX_MUL(FX_SinIdx(ang >> 4), FX32_CONST(250));
        ang = (u16)mPrevAngle.y;
        mPos.z = mHomePos.z + FX_MUL(FX_CosIdx(ang >> 4), FX32_CONST(250));
        UpdateModelPosAndRotY();
        UpdateShadow();
        if (IsClsnInRange(0, 0) != 0)
            UpdateClsnPosAndRot();
        return 1;
    }

    mPrevTravel = mTravel;
    mTravel += mHorzSpeed;

    switch (mState) {
    case STATE_WAIT:
        if (DecIfAbove0_Short(&mStateTimer) != 0)
            break;
        if (gLevelEntryBand == CLOCK_SETTING_RANDOM) {
            int v = (u16)((unsigned)RandomIntInternal(&gActorRng.value) >> 16);
            if (v % 2 == 0) {
                mStateTimer = v % OBJ_CT_MECHA05_WAIT_RANGE + OBJ_CT_MECHA05_WAIT_MIN_FRAMES;
            }
        }
        mState++;
        mHorzSpeed = -FX32_CONST(8);
        break;

    case STATE_PULL_BACK:
        mHorzSpeed += OBJ_CT_MECHA05_PULL_BACK_ACCEL;
        if (mHorzSpeed > 0) {
            if (DecIfAbove0_Short(&mStateTimer) != 0) {
                mHorzSpeed = 0;
                break;
            }
            mState++;
            mHorzSpeed = FX32_CONST(29);
        }
        break;

    case STATE_SWING: {
        int d = mTravel;
        if (d == FX32_CONST(250) || FX_MUL((FX32_CONST(250) - d), (FX32_CONST(250) - mPrevTravel)) < 0) {
            int sp = mHorzSpeed;
            if (sp > -OBJ_CT_MECHA05_REST_SPEED && sp < OBJ_CT_MECHA05_REST_SPEED) {
                mState++;
                mHorzSpeed = 0;
                mStateTimer = OBJ_CT_MECHA05_BEHAVIOR_STATE_TIMER_FRAMES;
                break;
            }
        }
        int m = (mTravel < FX32_CONST(250)) ? OBJ_CT_MECHA05_RETURN_ACCEL : -OBJ_CT_MECHA05_RETURN_ACCEL;
        int sp = mHorzSpeed;
        int delta;
        if (FX_MUL(sp, m) >= 0)
            delta = m;
        else
            delta = FX_MUL(m, OBJ_CT_MECHA05_DAMP);
        mHorzSpeed += delta;
        if (gLevelEntryBand != CLOCK_SETTING_RANDOM)
            break;
        if (FX_MUL(mTravel, mPrevTravel) >= 0)
            break;
        if ((RandomIntInternal(&gActorRng.value) & OBJ_CT_MECHA05_RESET_ODDS_MASK) != 0)
            break;
        ResetToHome();
        break;
    }

    case STATE_RETURN:
        if (DecIfAbove0_Short(&mStateTimer) != 0)
            break;
        mHorzSpeed = -FX32_CONST(5);
        if (mTravel < 0)
            ResetToHome();
        break;
    }

    UpdatePos(0);
    UpdateModelPosAndRotY();
    UpdateShadow();
    if (IsClsnInRange(FX32_CONST(448), FX32_ONE) != 0)
        UpdateClsnPosAndRot();
    return 1;
}

/* -------------------------------------------------------------------------- */
void daObjCtMecha05_c::ResetToHome() {
    mState = STATE_WAIT;
    mTravel = 0;
    mHorzSpeed = 0;
    mPos.x = mHomePos.x;
    mPos.y = mHomePos.y;
    mPos.z = mHomePos.z;

    u8 setting = gLevelEntryBand;
    mStateTimer = sTTCMovingBarDelays[setting];
    if (setting != CLOCK_SETTING_RANDOM)
        return;

    mStateTimer =
        sTTCMovingBarRandomDelays[(u16)((u32)RandomIntInternal(&gActorRng.value) >> 16) & OBJ_CT_MECHA05_DELAY_MASK];
}

/* -------------------------------------------------------------------------- */
int daObjCtMecha05_c::Render() {
    mModel.Render(0);
    return 1;
}

/* -------------------------------------------------------------------------- */
int daObjCtMecha05_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    TTC_MovingBar_ModelFile.Release();
    TTC_MovingBar_ClsnFile.Release();
    return 1;
}

/* -------------------------------------------------------------------------- */
void daObjCtMecha05_c::UpdateShadow() {
    int distance = mPos.y - mGroundY;
    if (distance < 0)
        distance = -distance;
    if (distance > FX32_CONST(2500) || distance < FX32_CONST(10))
        return;

    Vector3 offset;
    Vector3 shadowPos;
    offset.z = 0;
    offset.z = OBJ_CT_MECHA05_SHADOW_Z;
    shadowPos.x = 0;
    shadowPos.y = 0;
    shadowPos.z = 0;
    offset.x = 0;
    offset.y = 0;

    Matrix4x3_FromRotationY(&mShadowMatrix, mAngle.y);
    MTX_MultVec43(&offset, &mShadowMatrix, &shadowPos);
    VEC_Add(&shadowPos, &mPos, &shadowPos);

    mShadowMatrix.t.x = shadowPos.x >> 3;
    mShadowMatrix.t.y = mGroundY >> 3;
    mShadowMatrix.t.z = shadowPos.z >> 3;

    DropShadowScaleXYZ(mShadowModel, mShadowMatrix, FX32_CONST(220), FX32_CONST(50), FX32_CONST(650), OBJ_CT_MECHA05_SHADOW_ALPHA);
}
/* -------------------------------------------------------------------------- */
/* No separate body lives here. The inline virtual destructor in the class
 * declaration and this TU's vtable instantiation make mwccarm emit retail's
 * D1 then D0 order, without the extra D2 produced by an out-of-line body. */

/* Static-init globals (was the handwritten __sinit_ov065_0211c890 shard).
 * Definition order is the retail initializer construction order. These
 * carry the TU's TTC_MovingBar_* names the code already uses; the retired
 * shard's data_ov065_* labels for the same addresses are dropped. */
ModelFile TTC_MovingBar_ModelFile(ASSET_CT_MECHA_OBJ05_BMD);
ClsnFile TTC_MovingBar_ClsnFile(ASSET_CT_MECHA_OBJ05_KCL);
