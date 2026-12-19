//cpp
/* Cage Lift (CAGE_LIFT 99) -- ov029/daObjWc_Obj05_c.
 *
 * ov029 is WDW. RTTI _ZTI15daObjWc_Obj05_c names daObjWc_Obj05_c; overlay_actors
 * maps profile 99 to CAGE_LIFT. Not daObjWc_Obj02_c (ARROW_LIFT), not
 * daObjWc_Obj03_c (WATER_DIAMOND), not daObjWc_Obj04_c
 * (SWITCH_ACTIVATED_PLANK), and not daObjWc_Mizu_c (WDW_WATER).
 *
 * FUNCTION ORDER IS THE REVERSE OF THE ROM'S. Highest-address first.
 * The destructor is inline in include/daObjWc_Obj05_c.h (D1 then D0, no D2).
 *
 * What stays:
 * - dBgW::SetBeforeClsnCallback / dBgW::SetStoodOnCallback / dBgW::SetClipRadius: InitResources stores
 *   dBgW::UpdatePosWithTransform and &StoodOnCallback on mMeshCollider;
 *   Behavior clips at 0x250000 through the dBgW property member.
 * - gWcObj05ModelFile / gWcObj05CollisionFile are this TU's BMD/KCL file
 *   handles; sObjWcObj05Clps, the CLPS block, is defined in the
 *   stage-map TU (d_s_map_ov029.c).
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_obj_wc_obj05_AssetId { ASSET_WC_OBJ05_BMD = 0x06d3, ASSET_WC_OBJ05_KCL = 0x06d4 };

#include "common.h"
#include "daObjWc_Obj05_c.h"
#include "decl_common.h"
#include "SharedFilePtr.h"
#include "Sound.h"
#include "SpawnInfo.h"
#include "sound_data.h"

/* mState. */
#define STATE_WAIT_PLAYER 0
#define STATE_DESCEND 1
#define STATE_DWELL_THEN_RISE 2
#define STATE_PARKED 3   /* param1 bit 0: never moves */

/* param1 bit 0: the lift stays parked. */
#define CAGE_LIFT_PARAM_PARKED 1

/* Frames at the bottom before rising back. */
#define CAGE_LIFT_DWELL_FRAMES 110

/* Actor IDs, named after the ROM debug name of their profile. */
enum d_a_obj_wc_obj05_ActorId {
    ACTOR_PLAYER = 191,
};

extern ModelFile gWcObj05ModelFile;
extern ClsnFile gWcObj05CollisionFile;
extern CLPS_Block sObjWcObj05Clps;

/* -------------------------------------------------------------------------- */
/* Reconstructed source-style name; exact original SM64DS spelling is not
 * preserved. Historical alias: CageLift_Spawn. Attribution stays on
 * daObjWc_Obj05_c_classInit. */
daObjWc_Obj05_c *daObjWc_Obj05_c_classInit() {
    return new daObjWc_Obj05_c();
}

/* -------------------------------------------------------------------------- */
/* The mesh collider's stood-on callback gets three arguments; OnStoodOn
 * wants the last two. long_calls emits the pooled `ldr ip,[pc,#8]; bx ip`
 * absolute tail call. */
#pragma long_calls on
void daObjWc_Obj05_c::StoodOnCallback(void *collider, daObjWc_Obj05_c *self, dActor_c *other) {
    self->OnStoodOn(other);
}
#pragma long_calls off

/* -------------------------------------------------------------------------- */
/* Arms mPlayerOnTop when the actor standing on the cage is the player (0xbf).
 * The unsigned char temporary is load-bearing. */
void daObjWc_Obj05_c::OnStoodOn(dActor_c *other) {
    unsigned char ok = other->actorID == ACTOR_PLAYER;
    if (ok)
        mPlayerOnTop = 1;
}

/* -------------------------------------------------------------------------- */
s32 daObjWc_Obj05_c::InitResources() {
    BMD_File *f = dExtSimpleModel_c::LoadFile(gWcObj05ModelFile);
    mModel.SetFile(f, 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    KCL_File *mc = dBgW_Kc::LoadFile(gWcObj05CollisionFile);
    mMeshCollider.SetFile(mc, mClsnMat, FX32_CONST(1.0), mAngle.y, sObjWcObj05Clps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mMeshCollider.SetStoodOnCallback((::StoodOnCallback)&StoodOnCallback);
    mPrevPlayerOnTop = 0;
    mPlayerOnTop = mPrevPlayerOnTop;
    mDwellTimer = 0;
    if (param1 & CAGE_LIFT_PARAM_PARKED)
        mState = STATE_PARKED;
    else
        mState = STATE_WAIT_PLAYER;
    mRestPosY = mPos.y;
    return 1;
}

/* -------------------------------------------------------------------------- */
s32 daObjWc_Obj05_c::Behavior() {
    mMeshCollider.SetClipRadius(FX32_CONST(592));

    switch (mState) {
    case STATE_WAIT_PLAYER:
        if (mPlayerOnTop != 0) {
            if (mPrevPlayerOnTop == 0) {
                mState++;
            }
        }
        mPrevPlayerOnTop = mPlayerOnTop;
        break;
    case STATE_DESCEND: {
        mPos.y -= FX32_CONST(20);
        mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_WOODLIFT, mCamSpacePos, 0);
        {
            int v = mRestPosY - FX32_CONST(2600);
            if (mPos.y <= v) {
                mPos.y = v;
                mState++;
                mDwellTimer = 0;
            }
        }
        break;
    }
    case STATE_DWELL_THEN_RISE: {
        if (mDwellTimer >= CAGE_LIFT_DWELL_FRAMES) {
            int snd = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_WOODLIFT, mCamSpacePos, 0);
            mSoundHandle = snd;
            mPos.y += FX32_CONST(10);
            if (mPos.y >= mRestPosY) {
                mPos.y = mRestPosY;
                mState = STATE_WAIT_PLAYER;
                mDwellTimer = 0;
            }
        } else {
            mDwellTimer++;
        }
        break;
    }
    case STATE_PARKED:
        break;
    }

    UpdateModelPosAndRotY();
    if (IsClsnInRange(0, 0)) {
        UpdateClsnPosAndRot();
    }
    mMeshCollider.Transform(mClsnMat, mAngle.y);
    mPlayerOnTop = 0;
    return 1;
}

/* -------------------------------------------------------------------------- */
s32 daObjWc_Obj05_c::Render() {
    mModel.Render(0);
    return 1;
}

/* -------------------------------------------------------------------------- */
s32 daObjWc_Obj05_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    gWcObj05ModelFile.Release();
    gWcObj05CollisionFile.Release();
    return 1;
}
/* daObjWc_Obj05_c's inline class-body destructor is instantiated by the
 * definitions above. mwccarm emits D1 and D0 into this object. */

/* The static-init globals -- mwcc emits __sinit_d_a_obj_wc_obj05.cpp
   from these: one ctor veneer plus destructor registration per handle. */
ModelFile gWcObj05ModelFile(ASSET_WC_OBJ05_BMD);
ClsnFile gWcObj05CollisionFile(ASSET_WC_OBJ05_KCL);

extern "C" SpawnInfo<daObjWc_Obj05_c> g_profile_WC_OBJ05 = {
    daObjWc_Obj05_c_classInit, 99, 275, 0x00000002, 0x00000000, 0x00250000, 0x02000000, 0x02000000};
