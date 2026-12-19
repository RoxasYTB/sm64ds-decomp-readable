//cpp
/* daObjBk_Lift_c -- Whomp's Fortress tower lift (BK_LIFT01).
 *
 * param1 & 0xff picks the behaviour: kind 1 flips yaw every 0x87 frames,
 * kind 2 rides between mMinPosY/mMaxPosY with a looping sound, anything
 * else only refreshes the collider. UpdateShadow re-aims the cuboid shadow
 * every frame.
 *
 * The destructor pair comes off the in-class `~daObjBk_Lift_c() {}` in
 * include/daObjBk_Lift_c.h and lands ahead of everything, D1 then D0
 * Source order is reverse ROM order
 * (2004/b56 emits .text back to front); factory first, Kill() last.
 *
 * Notes:
 * - StoodOnCallback keeps #pragma long_calls -- the ROM veneer is the
 *   pooled ldr ip,[pc,#8]; bx ip absolute tail-call (size 0x14); a near b
 *   to OnStoodOn in this same TU is 0xc.
 * - OnStoodOn takes the rider it ignores: the veneer forwards two
 *   registers after dropping the collider, and a callee taking only
 *   `this` drops mov r1, r2.
 * - gBkLift01CollisionFile / gBkLift01ModelFile are this class's KCL and
 *   BMD handles, defined at the file end so mwcc emits the .init.
 *   symbols.txt used to coin MovingBarSmall_ClsnFile /
 *   MovingBarSmall_ModelFile on those addresses -- a stale spelling of
 *   this class's old coined name -- so this TU keeps the address-true
 *   spelling.
 * - sObjBkLiftClps is the CLPS block this TU does not own;
 *   FX_SinCosTable_ is arm9's sin/cos table; gCurrentStarId / gCurrentSublevel
 *   are arm9 scene state; g_profile_BK_LIFT01 lives outside this TU.
 * - Behavior kind 1 writes the half-turn through s16 *p = &mPrevAngle.y
 *   and a u8 temporary for 0x87: a direct member add if-converts
 *   (ldrsheq / addeq / strheq) and Behavior shrinks from 0x1cc to 0x1c4.
 * - Behavior kind 2 keeps the 0/1 flag, the second compare, and the
 *   equal-arm ternary: direct mPos.y < mMinPosY / mPos.y > mMaxPosY clamps
 *   compile to 0x1a4 against the ROM's 0x1cc.
 * - Vec3_Dist, DecIfAbove0_Byte and IsStarCollectedInCurLevel stay local
 *   externs; Vec3_Dist's header copies take Vector3 * in unrelated leaf
 *   headers.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjBk_Lift_c_AssetId { ASSET_BK_LIFT01_BMD = 0x0599, ASSET_BK_LIFT01_KCL = 0x059a };

#include "common.h"

#include "daObjBk_Lift_c.h"
#include "daPly_c.h"
#include "Sound.h"
#include "SharedFilePtr.h"
#include "dBgW.h"
#include "dBgCh_Gnd.h"
#include "nitro/fx/fx.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "nitro/fx/fx_trig.h"
#include "math/CalcLib.h"
#include "sound_data.h"
#include "Sublevel.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_BK_LIFT_INIT_RESOURCES_MOVE_TIMER_FRAMES 135

/* Fields of the spawn parameters (param1 etc.), named after the member each one fills. */
#define OBJ_BK_LIFT_KIND_PARAM_MASK 0xff
#define OBJ_BK_LIFT_KIND_RISING 2 /* the kind that rises and falls; kind 1 turns around on a timer */
#define OBJ_BK_LIFT_TURN_FRAMES 135 /* mMoveTimer between turns of kind 1 */
#define OBJ_BK_LIFT_PAUSE_FRAMES 90 /* mMoveTimer after kind 2 reaches its top */

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define OBJ_BK_LIFT_CLSN_SCALE 0x199

/* Opacity (0..31) of the drop shadow. */
#define OBJ_BK_LIFT_SHADOW_ALPHA 15

extern ClsnFile gBkLift01CollisionFile;  /* collision KCL */
extern ModelFile gBkLift01ModelFile; /* step BMD */
extern struct CLPS_Block sObjBkLiftClps;

extern s8 gCurrentSublevel;
extern u8 gCurrentStarId;

/* arm9 C helpers with no shared header. */
int IsStarCollectedInCurLevel(int starID);

/* BK_LIFT01's registry factory. 0x394 is this class's size, and the calls the
   cartridge inlines here -- fBase_c::operator new, dBgActor_c's base
   constructor, the vptr store and dExtShadowModel_c's constructor on the member at
   0x320 -- are exactly what the implicit default constructor of
   `struct daObjBk_Lift_c : dBgActor_c` with a dExtShadowModel_c member generates.
   Same shape as daObjBk_Rotebar_c_classInit in this overlay. */
daObjBk_Lift_c *daObjBk_Lift_c_classInit() {
    return new daObjBk_Lift_c();
}

/* dBgW stood-on callback, armed by dBgW::SetStoodOnCallback in InitResources. Drops the
   collider and forwards (lift, rider) into OnStoodOn. long_calls is the
   ROM's pooled absolute tail-call. */
#pragma long_calls on
void daObjBk_Lift_c::StoodOnCallback(dBgW *collider, dActor_c *lift, dActor_c *rider) {
    static_cast<daObjBk_Lift_c *>(lift)->OnStoodOn(rider);
}
#pragma long_calls off

/* Marks the lift as stood on, which is what restarts a kind-2 ride in
   Behavior. The rider is the veneer's extra forwarded register -- a
   callee taking only `this` drops `mov r1, r2`. */
void daObjBk_Lift_c::OnStoodOn(dActor_c *rider) {
    mJustSteppedOn = 1;
    mMove = 1;
}

int daObjBk_Lift_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gBkLift01ModelFile), 1, -1);
    mShadowModel.InitCuboid();
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    mMeshCollider.SetFile(dBgW_Kc::LoadFile(gBkLift01CollisionFile), mClsnMat, OBJ_BK_LIFT_CLSN_SCALE, mAngle.y,
                          sObjBkLiftClps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithVelocity);
    mMeshCollider.SetStoodOnCallback(&StoodOnCallback);

    Vector3 probePos;
    probePos.x = mPos.x;
    probePos.y = mPos.y;
    probePos.z = mPos.z;
    probePos.y -= FX32_CONST(20);

    dBgCh_Gnd ground;
    ground.SetObjAndPos(probePos, 0);
    mFloorPosY = probePos.y;
    if (ground.DetectClsn())
        mFloorPosY = ground.clsnY;

    u16 angle = mAngle.y;
    int sine = FX_SinIdx(angle >> 4);
    mShadowOffsetX = FX_MUL(sine, FX32_CONST(200));
    angle = mAngle.y;
    int cosine = FX_CosIdx(angle >> 4);
    mShadowOffsetY = FX_MUL(cosine, FX32_CONST(200));

    UpdateShadow();

    mPrevAngle.y = mAngle.y + DEG(180);
    mMoveTimer = OBJ_BK_LIFT_INIT_RESOURCES_MOVE_TIMER_FRAMES;

    int kind = param1 & OBJ_BK_LIFT_KIND_PARAM_MASK;
    if (kind != OBJ_BK_LIFT_KIND_RISING) {
        mHorzSpeed = FX32_CONST(3);
    } else {
        mMinPosY = mPos.y;
        mMaxPosY = mMinPosY + FX32_CONST(500);
        mTerminalVelocity = -FX32_CONST(60);
        mSpeed.y = FX32_CONST(10);
    }

    if (gCurrentSublevel == SUBLEVEL_BATTAN_KING_MAP && (gCurrentStarId == 1 || IsStarCollectedInCurLevel(1) == 0) &&
        mPos.y >= FX32_CONST(3500))
        return 0;

    return 1;
}

int daObjBk_Lift_c::Behavior() {
    int kind = param1 & OBJ_BK_LIFT_KIND_PARAM_MASK;

    if (kind == 1) {
        if (DecIfAbove0_Byte(&mMoveTimer) == 0) {
            mPrevAngle.y += DEG(180);
            mMoveTimer = OBJ_BK_LIFT_TURN_FRAMES;
        }
        UpdatePos(0);
        UpdateModelPosAndRotY();
        if (IsClsnInRange(FX32_CONST(336), FX32_ONE) != 0)
            UpdateClsnPosAndRot();
    } else if (kind == OBJ_BK_LIFT_KIND_RISING) {
        if (DecIfAbove0_Byte(&mMoveTimer) == 0) {
            if (mMove != 0) {
                int flag;
                int bound;
                int y;

                UpdatePos(0);
                bound = mMinPosY;
                y = mPos.y;
                flag = (y >= bound);
                if (flag == 0) {
                    mPos.y = (y < bound) ? bound : y;
                    mSpeed.y = FX32_CONST(10);
                    if (mJustSteppedOn == 0)
                        mMove = 0;
                } else {
                    bound = mMaxPosY;
                    flag = (y <= bound);
                    if (flag == 0) {
                        mPos.y = (y > bound) ? bound : y;
                        mSpeed.y = -FX32_CONST(10);
                        mMoveTimer = OBJ_BK_LIFT_PAUSE_FRAMES;
                    }
                }
            }
        }
        UpdateModelPosAndRotY();
        if (IsClsnInRange(FX32_CONST(336), FX32_ONE) != 0)
            UpdateClsnPosAndRot();
        if (Vec3_Dist(&mPos, &mPrevPos) != 0) {
            mSoundID = Sound::PlayLong(mSoundID, NCS_SEQARC_SCENE, NCS_SE_SCL_MOVE, mCamSpacePos, 0);
        }
        mJustSteppedOn = 0;
    } else {
        IsClsnInRange(FX32_CONST(336), FX32_ONE);
    }

    mMeshCollider.SetClipRadius(FX32_CONST(336));
    mMeshCollider.SetClipOffsetY(FX32_ONE);
    UpdateShadow();
    return 1;
}

int daObjBk_Lift_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjBk_Lift_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();

    gBkLift01ModelFile.Release();
    gBkLift01CollisionFile.Release();
    return 1;
}

/* Re-aims the cuboid shadow: the model's matrix, then the step's own position
   biased by mShadowOffsetX / mShadowOffsetY and flattened onto mFloorPosY. */
void daObjBk_Lift_c::UpdateShadow() {
    mShadowMat = mModel.mat4x3;
    mShadowMat.t.x = (mPos.x - mShadowOffsetX) >> 3;
    mShadowMat.t.y = mFloorPosY >> 3;
    mShadowMat.t.z = (mPos.z - mShadowOffsetY) >> 3;
    DropShadowScaleXYZ(mShadowModel, mShadowMat, FX32_CONST(400), FX32_CONST(40), FX32_CONST(600), OBJ_BK_LIFT_SHADOW_ALPHA);
}

/* Slot 27. daPly_c::IncMegaKillCount is a real method, and the trailing
   unqualified Kill() reaches this class's own slot-31 override. */
void daObjBk_Lift_c::OnHitByMegaChar(daPly_c &player) {
    player.IncMegaKillCount();
    Kill();
}

/* Slot 31, attributed by the vtable: _ZTV14daObjBk_Lift_c
   carries daObjBk_Lift_c::Kill at slot 31 -- config/arm9/overlays/ov015/relocs.txt has
   `from: kind:load to:daObjBk_Lift_c::Kill` -- while _ZTV10dBgActor_c's word at
   the same slot relocates to,
   _ZN10dBgActor_c4KillEv.

   Particle 0x48 at the step's own position, no vertical offset, then the poof
   at that same position built from the fields a SECOND time: the ROM reloads
   mPos rather than reusing the words it just passed. */
void daObjBk_Lift_c::Kill() {
    Vector3 dustPos;
    Particle::System::NewSimple(kPtclStoneBlockBreak, mPos.x, mPos.y, mPos.z);
    dustPos.x = mPos.x;
    dustPos.y = mPos.y;
    dustPos.z = mPos.z;
    PoofDustAt(dustPos);
    Sound::PlayBank3(NCS_SE_SCT_BLOCK_BURST, mCamSpacePos);
    MarkForDestruction();
}

/* The ROM's initializer constructs the model handle with file ID 1433 and
 * the collision handle with file ID 1434, registering a destructor node for
 * each. mwcc emits __sinit_d_a_obj_bk_lift.cpp from these definitions. */
ModelFile gBkLift01ModelFile(ASSET_BK_LIFT01_BMD);
ClsnFile gBkLift01CollisionFile(ASSET_BK_LIFT01_KCL);
