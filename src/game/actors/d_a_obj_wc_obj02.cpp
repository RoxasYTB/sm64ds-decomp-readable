//cpp
/* Arrow Lift (ARROW_LIFT 96) -- ov029/daObjWc_Obj02_c.
 *
 * ov029 is WDW. RTTI _ZTI15daObjWc_Obj02_c names daObjWc_Obj02_c; overlay_actors
 * maps profile 96 to ARROW_LIFT. Not daObjWc_Mizu_c (WDW_WATER) and not
 * daObjWc_Obj03_c (WATER_DIAMOND).
 *
 * FUNCTION ORDER IS THE REVERSE OF THE ROM'S. Highest-address first.
 * The destructor is inline in include/daObjWc_Obj02_c.h (D1 then D0, no D2).
 *
 * What stays:
 * - dBgW::SetBeforeClsnCallback / dBgW::SetStoodOnCallback: InitResources stores
 *   dBgW::UpdatePosWithTransform and &StoodOnCallback on mMeshCollider.
 * - PlayBank3SoundAtPosition: Behavior plays 0x17b at mCamSpacePos.
 * - gWcObj02ModelFile / gWcObj02CollisionFile are this TU's BMD/KCL file handles;
 *   sObjWcObj02Clps, the CLPS block, is defined in the stage-map TU
 *   (d_s_map_ov029.c).
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_obj_wc_obj02_AssetId { ASSET_WC_OBJ02_BMD = 0x06ce, ASSET_WC_OBJ02_KCL = 0x06cf };

#include "common.h"
#include "daObjWc_Obj02_c.h"
#include "decl_common.h"
#include "SharedFilePtr.h"
#include "SpawnInfo.h"
#include "sound_data.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_WC_OBJ02_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT 60

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define OBJ_WC_OBJ02_CLSN_SCALE 0x199
#define OBJ_WC_OBJ02_STATE_MOVE_OUT 1 /* travels FX32_CONST(375) one way... */
#define OBJ_WC_OBJ02_STATE_TURN_AT_END 2 /* ...waits, turns 180 degrees and starts the way back... */
#define OBJ_WC_OBJ02_STATE_MOVE_BACK 3
#define OBJ_WC_OBJ02_STATE_TURN_AT_HOME 4 /* ...and turns again before going idle (state 0) */

/* Actor IDs, named after the ROM debug name of their profile. */
enum d_a_obj_wc_obj02_ActorId {
    ACTOR_PLAYER = 191,
};

/* local extern: no shared header declares these. */
void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *p);

extern ModelFile gWcObj02ModelFile;
extern ClsnFile gWcObj02CollisionFile;
extern CLPS_Block sObjWcObj02Clps;

/* -------------------------------------------------------------------------- */
/* Reconstructed source-style name; exact original SM64DS spelling is not
 * preserved. Historical alias: ArrowLift_Spawn. Attribution stays on
 * daObjWc_Obj02_c_classInit. */
daObjWc_Obj02_c *daObjWc_Obj02_c_classInit() {
    return new daObjWc_Obj02_c();
}

/* -------------------------------------------------------------------------- */
/* The mesh collider's stood-on callback gets three arguments; OnStoodOn
 * wants the last two. long_calls emits the pooled `ldr ip,[pc,#8]; bx ip`
 * absolute tail call. */
#pragma long_calls on
void daObjWc_Obj02_c::StoodOnCallback(void *collider, daObjWc_Obj02_c *self, dActor_c *other) {
    self->OnStoodOn(other);
}
#pragma long_calls off

/* -------------------------------------------------------------------------- */
/* Arms mTriggered when the actor standing on the lift is the player (0xbf).
 * The unsigned char temporary is load-bearing. */
void daObjWc_Obj02_c::OnStoodOn(dActor_c *other) {
    unsigned char ok = other->actorID == ACTOR_PLAYER;
    if (ok)
        mTriggered = 1;
}

/* -------------------------------------------------------------------------- */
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

/* -------------------------------------------------------------------------- */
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

/* -------------------------------------------------------------------------- */
int daObjWc_Obj02_c::Render() {
    mModel.Render(0);
    return 1;
}

/* -------------------------------------------------------------------------- */
int daObjWc_Obj02_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    gWcObj02ModelFile.Release();
    gWcObj02CollisionFile.Release();
    return 1;
}
/* daObjWc_Obj02_c's inline class-body destructor is instantiated by the
 * definitions above. mwccarm emits D1 and D0 into this object. */

/* The static-init globals -- mwcc emits __sinit_d_a_obj_wc_obj02.cpp
   from these: one ctor veneer plus destructor registration per handle. */
ModelFile gWcObj02ModelFile(ASSET_WC_OBJ02_BMD);
ClsnFile gWcObj02CollisionFile(ASSET_WC_OBJ02_KCL);

extern "C" SpawnInfo<daObjWc_Obj02_c> g_profile_WC_OBJ02 = {
    daObjWc_Obj02_c_classInit, 96, 272, 0x00000002, 0x00000000, 0x00100000, 0x01000000, 0x01000000};
