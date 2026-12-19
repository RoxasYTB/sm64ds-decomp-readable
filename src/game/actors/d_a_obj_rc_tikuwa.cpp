//cpp
/* Production translation unit for ov036/daObjRc_Tikuwa_c.
 * 10 function(s). The RC_TIKUWA donut block:
 * once something has stood on it for fifteen frames it falls, poofs when it
 * lands or drops far enough below the player, and respawns at its home
 * position once the player has moved away.
 *
 * NAME: _ZTS16daObjRc_Tikuwa_c is "16daObjRc_Tikuwa_c";
 * _ZTI reads [__si_class_type_info, that string,
 * _ZTI10dBgActor_c]. The tree previously called the class DonutBlock
 * (coined; vtable address only).
 *
 * The out-of-line destructor is the key function, so this TU emits _ZTV/_ZTI/
 * _ZTS. Under `#pragma defer_codegen off` it comes out D1, D0
 * then a D2 the cartridge has no home for (manifest: deadstrip);
 * the same pragma lays .text down in source order, so this file is ROM-ascending.
 *
 * OnStoodOn and StoodOnCallback are coined names (the ROM records none):
 * the collision callback body and the static entry InitResources installs
 * into dBgW's slot.
 *
 * What stays:
 * - The named local in OnStoodOn is load-bearing -- folded
 *   into the `if`, mwcc emits 0x14 and the cartridge's is 0x20.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjRc_Tikuwa_c_AssetId { ASSET_RC_TIKUWA_BMD = 0x06af, ASSET_RC_TIKUWA_KCL = 0x06b0 };

#pragma defer_codegen off

#include "SpawnInfo.h"
#include "decl_common.h"
#include "daObjRc_Tikuwa_c.h"
#include "SharedFilePtr.h"
#include "dBgW.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_RC_TIKUWA_BEHAVIOR_CLSN_TIMER_FRAMES_LIMIT 15

/* Actor IDs, named after the ROM debug name of their profile. */
enum daObjRc_Tikuwa_c_ActorId {
    ACTOR_PLAYER = 191,
};

extern ModelFile gRcTikuwaModelFile;
extern ClsnFile gRcTikuwaCollisionFile;

/* The donut's floor and wall pair. */
extern CLPS_Block sObjRcTikuwaClps;

daObjRc_Tikuwa_c::~daObjRc_Tikuwa_c() {}

s32 daObjRc_Tikuwa_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    gRcTikuwaModelFile.Release();
    gRcTikuwaCollisionFile.Release();
    return 1;
}

void daObjRc_Tikuwa_c::OnPendingDestroy() {}

/* daObjRc_Tikuwa_c::mState: the log falls once stood on for 15 frames, then
 * waits, gone, until the player is far enough away to see it come back. */
#define TIKUWA_STATE_WAIT 0
#define TIKUWA_STATE_FALL 1
#define TIKUWA_STATE_GONE 2

#define TIKUWA_GRAVITY (-0x199) /* mVertAccel (fx32, about -0.1) */
s32 daObjRc_Tikuwa_c::Render() {
    if (mState != TIKUWA_STATE_GONE)
        mModel.Render(0);
    return 1;
}

s32 daObjRc_Tikuwa_c::Behavior() {
    switch (mState) {
    case TIKUWA_STATE_WAIT:
        if (mHadClsn == 0)
            mClsnTimer = 0;
        else {
            mClsnTimer += 1;
            mHadClsn = 0;
        }
        if (mClsnTimer >= OBJ_RC_TIKUWA_BEHAVIOR_CLSN_TIMER_FRAMES_LIMIT)
            mState = TIKUWA_STATE_FALL;
        break;
    case TIKUWA_STATE_FALL:
        UpdatePos(0);
        dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
        if (mWithMeshClsn.IsOnGround() == 0) {
            if (DistToCPlayer() <= FX32_CONST(2500))
                break;
        }
        TriplePoofDust();
        if (mMeshCollider.IsEnabled() != 0)
            mMeshCollider.Disable();
        mPos.x = mHomePos.x;
        mPos.y = mHomePos.y;
        mPos.z = mHomePos.z;
        mState = TIKUWA_STATE_GONE;
        break;
    case TIKUWA_STATE_GONE: {
        s32 dist = DistToCPlayer();
        if (dist <= FX32_CONST(1000))
            break;
        if (dist < FX32_CONST(2000)) {
            mSpeed.y = 0;
            mClsnTimer = 0;
            mHadClsn = 0;
            mState = TIKUWA_STATE_WAIT;
        }
        break;
    }
    }
    UpdateModelPosAndRotY();
    if (mState != TIKUWA_STATE_GONE) {
        if (IsClsnInRange(FX32_CONST(1500), 0) != 0)
            UpdateClsnPosAndRot();
    }
    return 1;
}

s32 daObjRc_Tikuwa_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gRcTikuwaModelFile), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    KCL_File *kcl = dBgW_Kc::LoadFile(gRcTikuwaCollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.0), mAngle.y, sObjRcTikuwaClps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithVelocity);
    mMeshCollider.SetStoodOnCallback((::StoodOnCallback)&StoodOnCallback);
    mWithMeshClsn.Init(this, FX32_CONST(50), FX32_CONST(100), 0, 0);
    mTerminalVelocity = -FX32_CONST(30);
    mVertAccel = TIKUWA_GRAVITY;
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    return 1;
}

/* -------------------------------------------------------------------------- */
/* dBgW's collision callback body: an actor with actor ID
 * 0xbf (the daPly_c) on the block sets mHadClsn. */
/* -------------------------------------------------------------------------- */
void daObjRc_Tikuwa_c::OnStoodOn(dActor_c *other) {
    /* The named local is load-bearing: folded into the `if`, mwcc drops the
     * store/reload pair and the function comes out 0x14. The cartridge's is
     * 0x20. */
    unsigned char isPlayer = other->actorID == ACTOR_PLAYER;
    if (isPlayer)
        mHadClsn = 1;
}

/* -------------------------------------------------------------------------- */
/* The callback InitResources installs into dBgW's slot. It
 * drops the receiver dBgW passes first and hands the pair to the body above. */
/* -------------------------------------------------------------------------- */
void daObjRc_Tikuwa_c::StoodOnCallback(void *collider, daObjRc_Tikuwa_c *self, dActor_c *other) {
    self->OnStoodOn(other);
}

/* -------------------------------------------------------------------------- */
/* Factory: `return new` calls the inherited fBase_c::operator new -- the
 * 0x4ec allocation the cartridge's own factory makes. */
/* -------------------------------------------------------------------------- */
daObjRc_Tikuwa_c *daObjRc_Tikuwa_c_classInit() {
    return new daObjRc_Tikuwa_c;
}

/* Source order is construction order: model file 0x6af, then the collision
 * file 0x6b0. The compiler registers each destructor beside the object. */
ModelFile gRcTikuwaModelFile(ASSET_RC_TIKUWA_BMD);
ClsnFile gRcTikuwaCollisionFile(ASSET_RC_TIKUWA_KCL);

extern "C" SpawnInfo<daObjRc_Tikuwa_c> g_profile_RC_TIKUWA = {daObjRc_Tikuwa_c_classInit,
                                                              126,
                                                              256,
                                                              0x02000006,
                                                              0x0004b000,
                                                              0x001f4000,
                                                              0x01f40000,
                                                              0x00320000};
