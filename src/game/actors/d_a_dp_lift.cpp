//cpp
/* daDpLift_c: DP_LIFT (actor 88), a dBgActor_c. It idles until mHadClsn
 * is set, shakes, sinks through ten markers spaced 0x1cc000 apart, and
 * settles at Y 0x80000 with a second short shake. Render draws mModel
 * and one mModel2 copy per marker not yet passed.
 *
 * `#pragma defer_codegen off` is file-level and load-bearing. It emits
 * each function as it is parsed, so the out-of-line destructor comes
 * out D1 then D0.
 *
 * Notes (measured spellings that do not match):
 * - Behavior: the marker test flipped to
 *   `mMarkerPositions[mNextMarker].y + 0x14000 >= mPos.y` stays 0x210
 *   and DIFFs 10 words. Settle `mShakeTimer == 8` instead of `>= 8`
 *   stays 0x210 and DIFFs 3 words.
 * - Render: one Vector3 local then one Matrix4x3_FromTranslation
 *   size-DIFF 0x8c->0xa4.
 * - The two file handles live after InitResources; the compiler's
 *   __sinit_d_a_dp_lift.cpp constructs them at overlay load.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daDpLift_c_AssetId { ASSET_DP_LIFT_BMD = 0x05e1, ASSET_DP_LIFT_KCL = 0x05e2 };

#include "CLPS.h"
#include "daDpLift_c.h"
#include "SharedFilePtr.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "math/MtxStack.h"

#pragma defer_codegen off

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191

#define DPLIFT_NUM_MARKERS 10
#define DPLIFT_SHAKE_AMPLITUDE 10 /* raw fx32 units, so the shake is tiny */
#define DPLIFT_SHAKE_FRAMES 8
#define DPLIFT_KCL_SCALE 0x199 /* SetFile's scale argument */

/* Lift model, collision file (ov025 .bss) and marker model (ov002 .bss).
 * This TU's two handles are defined at the end of this file so the
 * constructors do not enter .text. */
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

/* mState: idle until mHadClsn, shake while mShakeTimer counts to 8,
   sink until Y is below 0x80000, then the settling shake. */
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

    /* Ten markers under the lift, each 460.0 lower than the last. The
       spacing is `long`, NitroSDK's fx32 (this tree's fx32 is an int): with
       an int the compiler turns (i + 1) * spacing into a running sum, where
       the cartridge multiplies it out per marker. */
    long spacing = FX32_CONST(460);
    for (int i = 0; i < DPLIFT_NUM_MARKERS; i++) {
        mMarkerPositions[i] = mPos;
        mMarkerPositions[i].y -= (i + 1) * spacing;
    }
    return 1;
}

/* Source order is construction order: model file 1505, collision file 1506.
 * __sinit_d_a_dp_lift.cpp emits both constructions and registers the
 * destructors; the registration nodes are compiler temporaries. */
ModelFile gDpLiftModelFile(ASSET_DP_LIFT_BMD);
ClsnFile gDpLiftCollisionFile(ASSET_DP_LIFT_KCL);

/* Remembers that the player (actor 0xbf) stood on the lift, for Behavior's
   idle state. */
void daDpLift_c::OnStoodOn(dActor_c *rider) {
    int isPlayer = rider->actorID == ACTOR_PLAYER;
    if (isPlayer)
        mHadClsn = true;
}

/* The mesh-collider callback InitResources installs: drops the collider
   argument and forwards to the lift. */
void daDpLift_c::StoodOnCallback(dBgW *collider, dActor_c *lift, dActor_c *rider) {
    ((daDpLift_c *)lift)->OnStoodOn(rider);
}

/* The inline Vector3 default constructor gives mMarkerPositions the ROM's
 * __cxa_vec_ctor(..., Vector3_EmptyConstructor, _ZN7Vector3D1Ev); the manifest binds
 * the emitted _ZN7Vector3C1Ev to that arm9 body. */
daDpLift_c *daDpLift_c_classInit(void) {
    return new daDpLift_c;
}
