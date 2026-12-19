//cpp
/* Bob-omb (BOB_OMB 206 / BOMBHEI) -- ov102/daBmb_c.
 *
 * Leftovers, remeasured in this file:
 * - Behavior skips 4 bytes past GetFloorResult's dBgPi to the SurfaceInfo
 *   and tests CLPS bit 0x20 (water).
 * - States 0, 1 and 3 advance the dExtFrameCtrl_c base of mAnmModel
 *   explicitly. The qualified base call preserves the ROM entry point
 *   without a byte-offset pointer or a dExtAnmModel_c forwarding call.
 * - dActor_c::mCarryMatrix (0xc8) is the matrix daBmb_c::UpdateAttachedPose copies into the
 *   model while mVariant is 2; on the carrier it is only tested nonzero.
 * - Behavior's helpers and the state arms are methods: every caller passes
 *   this Bob-omb as the first argument. The cartridge names none of them;
 *   the names are read off their bodies and callers. Their C callees
 *   come from extern "C" file-scope declarations (this block, Sound.h,
 *   CalcLib.h): a block-scope extern inside a member gets C++ linkage and the
 *   module stops linking.
 * - ChaseClosestPlayer, Explode and LightFuse are called from other overlays
 *   too, as members on a Bob-omb the caller holds or spawned.
 * - The two animation handles are AnimFiles; the loaded BCA is their filePtr.
 * - mWithMeshClsn.SetRadius / SetHeight are out of line. Storing mRadius /
 *   mHeight directly drops the call.
 * - UpdateAttachedPose reads the eating
 *   player (mEatingPlayer, not the carrier): mPos, mAngle.x/.y/.z, mHeadMatrix
 *   and mHeadBoneRot, which d_a_ply_methods.cpp fills from bone 15's
 *   rotX/rotY/rotZ.
 * - ov078/daBombking_c writes mHurtDamage and mDetonate by those names.
 */

#include "common.h"
#include "GameMode.h"
#include "daBmb_c.h"
#include "SpawnInfo.h"
#include "daPly_c.h"
#include "Sound.h"
#include "SharedFilePtr.h"
#include "dBgCh_Gnd.h"
#include "dBgCh_Actr.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "math/MtxStack.h"
#include "nitro/fx/fx_trig.h"

/* The three shared files this actor claims: ov002's model handle here and the
   two animation handles below.  InitResources loads them and
   CleanupResources releases them, so both C++-named members need one agreed
   spelling; the members below that read the loaded handle out of the same bytes
   take their own view with a cast rather than a second declaration. */
extern ModelFile gBombheiModelFile;

/* Runtime asset handles, distinct from the NitroFS file IDs. */
enum daBmb_c_AssetId { ASSET_BOMBHEI_CARRY_BCA = 0x02b7, ASSET_BOMBHEI_WALK_BCA = 0x02b8 };

/* This TU's own handles, in the order the retail initializer
   builds them. */
AnimFile gBmbWalkAnimFile(ASSET_BOMBHEI_WALK_BCA);
AnimFile gBmbCarryAnimFile(ASSET_BOMBHEI_CARRY_BCA);

/* Carry offsets, indexed by the carrier's pose (bit 0: front-sliding or
   just lost the grab; bit 1: carrier param1 == 2).  The retail initializer
   constructs and registers each element in turn. */
Vector3 gBmbCarryOffsets[4] = {
    Vector3(0x1c000, -0x14000, 0x28000),
    Vector3(0x1c000, -0x14000, 0x3c000),
    Vector3(0x2b000, -0xa000, -0x14000),
    Vector3(0x30000, -0x1e000, 0x3c000),
};

/* --------------------------------------------------------------------------
 * The one file-scope extern "C" region.  Everything here is reached from a
 * C++-named member, which cannot declare it in its own body.
 * ------------------------------------------------------------------------ */
extern "C" {

/* -- other modules -- */
/* Not declared in math/CalcLib.h (a shared header); callers spell it int, int. */
int AngleDiff(int, int);
/* The out-of-line stores of mWithMeshClsn's radius and height. */
/* local extern: no header declares these; each is spelled as its
   definition is (d_bg_actor.cpp, d_a_ply_methods.cpp, src/). */
int ApproachAsymptoticMinStep(int *out, int a1, int a2, int a3, int a4);
/* Real definition: PlayBank3SoundAt (arm9). The methods call through it so the
   name stays unmangled. */

extern signed char gCurrentSublevel;
extern unsigned char gCurrentStarId;
extern unsigned char gGameMode;
}
void GiveCoins(int who, int count);
int SurfaceInfo_TestFlag0x20(int *si);
#include "BgChEvt.h"
#include "sound_data.h"
#include "Sublevel.h"
#include "enemy_death_ids.h"

/* mState values, named after the function that enters each one. */
#define STATE_WALK 0
#define STATE_TURN 1
#define STATE_NOTICE_HOP 2
#define STATE_CARRIED 3
#define STATE_THROWN 4
#define STATE_RESPAWN 5

/* mVariant, param1 & 7 (0 is the plain walking Bob-omb). */
#define BMB_VARIANT_STILL 1        /* does not walk */
#define BMB_VARIANT_INERT 2        /* starts inert; wakes as ACTIVATED */
#define BMB_VARIANT_ACTIVATED 3
#define BMB_VARIANT_NO_COIN 4
#define BMB_VARIANT_HOME_BOUND 5   /* keeps turning back to mHomePos */

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_OFF_SCREEN 0x8
#define MFLAG_YOSHI_MOUTH_B 0x40000

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_COIN 288

/* ==========================================================================
 *
 * The registry factory.  It is the TOP of the cartridge's contiguous run
 * (daShl_c's run starts right after it), so it is written FIRST here: mwccarm
 * lays .text down in reverse source order.
 *
 * C linkage preserves the project's existing bare registry-factory label.
 * The address is ROM-proven; the original SM64DS spelling is not preserved.
 * `return new daBmb_c()` MATCHES (size 0x50); the synthesized ctor stores
 * `_ZTV7daBmb_c + 2` because this TU defines the vtable. `new` calls the
 * inherited fBase_c::operator new, the retail `_ZN7fBase_cnwEm` allocator.
 *
 * Reconstructed source-style name: SM64DS proves daBmb_c through RTTI,
 * allocation size, vtable identity, and the BOMBHEI registry profile; later EAD
 * lineage supplies classInit.  Exact original spelling is not preserved.
 * Historical alias: BobOmb_Spawn.
 * ======================================================================== */

daBmb_c *daBmb_c_classInit(void)
{
    return new daBmb_c();
}

extern "C" SpawnInfo<daBmb_c> g_profile_BOMBHEI = {
    daBmb_c_classInit,
    0x00ce, /* BOMBHEI registry id 206 */
    0x002d,
    0x10008083,
    0x00032000,
    0x00046000,
    0x01000000,
    0x01000000,
};

/* ==========================================================================
 * Vtable slot 18.  THE KEY FUNCTION: the first out-of-line virtual this class
 * declares, so this TU owns _ZTV7daBmb_c, _ZTI7daBmb_c and _ZTS7daBmb_c.
 * ======================================================================== */

s32 daBmb_c::OnYoshiTryEat() {
    /* 263 == 0x107, dEnemyBase_c's own byte at that offset. */
    return mEatenByYoshi == 0;
}

/* ==========================================================================
 * Vtable slot 0.
 *
 * param1's low three bits pick the variant: 2 is the one that starts inert --
 * it sets the collision volume's `hit` bit, clears a behaviour flag and leaves
 * mCoinType clear -- 4 also starts clear, and everything else starts live.
 * ======================================================================== */

int daBmb_c::InitResources()
{
    BMD_File* bmd;

    dExtFrameCtrl_c::LoadFile(gBmbWalkAnimFile);
    dExtFrameCtrl_c::LoadFile(gBmbCarryAnimFile);
    bmd = dExtSimpleModel_c::LoadFile(gBombheiModelFile);
    if (mAnmModel.SetFile(bmd, 1, -1) == 0)
        return 0;
    if (mShadowModel.InitCylinder() == 0)
        return 0;

    mVariant = (unsigned char)(param1 & 7);
    mNoticeAngle = DEG(45);
    BeginWalk();
    mdCc_c.Init(this, FX32_CONST(60), FX32_CONST(80), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0xa6d380);
    mTerminalVelocity = -FX32_CONST(55);

    if (mVariant == BMB_VARIANT_INERT) {
        /* Variant 2 starts inert: set the cylinder's flags bit 2 and clear
           mFlags bit 0 (the profile clip-enable bit). */
        mdCc_c.flags |= DCC_CHAR_MOVEMENT;
        mFlags &= ~MFLAG_CLIP_BEHAVIOR;
        mCoinType = ENEMY_COIN_NONE;
    } else if (mVariant == BMB_VARIANT_NO_COIN) {
        mCoinType = ENEMY_COIN_NONE;
    } else {
        mCoinType = ENEMY_COIN_PLAIN;
    }

    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mMatrix = IDENTITY_MATRIX4X3;
    mTurnTimer = 0;
    mFuse = 0;
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mCarrier = 0;
    mTurnCount = 0;
    mWithMeshClsn.Init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
    mWithMeshClsn.StartDetectingWater();
    mShouldRender = 1;
    mCarryMatrix = 0;
    mHurtDamage = 2;
    mDetonate = 0;
    mHomeAngleY = mAngle.y;
    return 1;
}

/* ==========================================================================
 * Vtable slot 6.
 * ======================================================================== */

int daBmb_c::Behavior()
{
    int flag;
    int killResult;
    void *other;

    if (mDetonate != 0) {
        Explode();
        return 1;
    }
    if (UpdateEatenByYoshi()) {
        return 1;
    }
    if (UpdateInertVariant()) {
        return 1;
    }

    killResult = UpdateKillByInvincibleChar(mWithMeshClsn, mAnmModel, 0);
    if (killResult != 0) {
        if (killResult == 2) {
            Explode();
        }
        return 1;
    }

    if (mDeathState != ENEMY_DEATH_NONE) {
        UpdateDeath(mWithMeshClsn);
        CheckInteractions();
        flag = mFlags & ACTOR_FLAG_HELD;
        flag = flag != 0;
        if (flag != false) {
            mDeathState = ENEMY_DEATH_NONE;
        } else if (mDeathState != ENEMY_DEATH_NONE) {
            UpdateAttachedPose();
            mdCc_c.Clear();
            mdCc_c.Update();
            return 1;
        }
    }

    UpdateState();
    if (mState != STATE_RESPAWN) {
        if (mVertAccel != 0) {
            if ((mdCc_c.hitFlags & DCC_MEGA_CHARACTER) != 0) {
                Vector3_16 spin;
                daPly_c *player = (daPly_c *)dActor_c::FindWithID(mdCc_c.otherOwner);
                spin.x = -0x2000;
                spin.y = 0;
                spin.z = 0;
                KillByInvincibleChar(spin, *player, FX32_CONST(50));
                UpdatePos(&mdCc_c);
                UpdateWMClsn(mWithMeshClsn, 0);
                mdCc_c.Clear();
                return 1;
            }

            UpdatePos(&mdCc_c);
            if (gCurrentSublevel == SUBLEVEL_BOMBHEI_MAP && gCurrentStarId == 3) {
                if (mHorzSpeed == FX32_CONST(5)) {
                    UpdateWMClsn(mWithMeshClsn, 3);
                } else {
                    UpdateWMClsn(mWithMeshClsn, 2);
                }
            } else {
                UpdateWMClsn(mWithMeshClsn, 2);
            }

            if (mWithMeshClsn.IsOnGround()) {
                if (SurfaceInfo_TestFlag0x20((int *)&mWithMeshClsn.GetFloorResult()->surface)) {
                    Explode();
                    return 1;
                }
                if (mWithMeshClsn.IsOnWall() && mState == STATE_WALK) {
                    BeginTurn();
                }
            }
        }

        killResult = UpdateFuse();
        if (killResult == 0) {
            return 0;
        }

        if (mdCc_c.otherOwner != 0) {
            if ((mdCc_c.hitFlags & DCC_EXPLOSION) != 0) {
                LightFuse(4);
            }
            if (mState == STATE_THROWN) {
                unsigned char b = mVariant;
                if (b == BMB_VARIANT_INERT || b == BMB_VARIANT_ACTIVATED) {
                    other = dActor_c::FindWithID(mdCc_c.otherOwner);
                    if (other != 0) {
                        int flag2 = ((dActor_c *)other)->actorID;
                        flag2 = flag2 == 0xbd;
                        if (flag2 != false) {
                            LightFuse(2);
                            mdCc_c.flags |= DCC_EXPLOSION;
                        }
                    }
                }
            }
        }

        UpdateAttachedPose();
        mdCc_c.Clear();
        mdCc_c.Update();
        ExplodeWhenFallenBelowHome();
    }
    return 1;
}

/* ==========================================================================
 * Vtable slot 9.
 * ======================================================================== */

int daBmb_c::Render()
{
    if (mShouldRender != 0) {
        int inYoshiMouth = (mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
        if (!inYoshiMouth) {
            mAnmModel.Render(&mScale);
        }
    }
    return 1;
}

/* ==========================================================================
 * Vtable slot 3.  Releases the three shared files InitResources claimed and
 * touches no field of its own.
 * ======================================================================== */

int daBmb_c::CleanupResources()
{
    gBombheiModelFile.Release();
    gBmbWalkAnimFile.Release();
    gBmbCarryAnimFile.Release();
    return 1;
}

/* ==========================================================================
 *
 * Back to mState arm 0: walk animation, walking speed (none for variant 1),
 * mTurnTimer 0x200, gravity on, no carrier.
 * ======================================================================== */

void daBmb_c::BeginWalk() {
    mState = STATE_WALK;
    if (mVariant == BMB_VARIANT_STILL)
        mHorzSpeed = 0;
    else
        mHorzSpeed = FX32_CONST(5);
    mAnmModel.SetAnim((BCA_File *)gBmbWalkAnimFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mTurnTimer = 512;
    mVertAccel = -FX32_CONST(2);
    mCarrier = 0;
}

/* ==========================================================================
 *
 * mState arm 0 (COINED NAME -- ov102 carries this address and no identifier;
 * UpdateState switching on mState is what proves the index): the walk.
 * With nobody to chase, variant 5 steers toward home and the others hand off
 * to arm 1 when mTurnTimer runs out or they stray 0x500000 from home.  A
 * player inside the notice window starts a hop (arm 2); while chasing, it
 * runs at the player.  Variant 1 stands still.  Scalar position members remain borrowed
 * Vector3 views; no owning Vector3 temporaries are introduced.
 * ======================================================================== */

static inline int IsGrabbed(daPly_c *player) {
    return player->mGrabbedByActor != 0;
}

void daBmb_c::State0() {
    DecIfAbove0_Short(&mTurnTimer);
    if (mVariant != BMB_VARIANT_STILL) {
        if (mChasePlayer == 0) {
            ApproachLinear(mHorzSpeed, FX32_CONST(5), 0x2aa);
            NoticePlayer();
            if (mChasePlayer != 0) {
                mHorzSpeed = 0;
                mSpeed.y = FX32_CONST(20);
                mState = STATE_NOTICE_HOP;
            } else {
                if (mVariant == BMB_VARIANT_HOME_BOUND) {
                    s16 ang = Vec3_HorzAngle(&mPos, &mHomePos);
                    ApproachLinear(mPrevAngle.y, ang, 0x200);
                    mAngle.y = mPrevAngle.y;
                } else {
                    if (mTurnTimer == 0 || Vec3_Dist(&mPos, &mHomePos) >= FX32_CONST(1280)) {
                        mHorzSpeed = FX32_CONST(5);
                        BeginTurn();
                    }
                }
            }
        } else {
            ApproachLinear(mHorzSpeed, FX32_CONST(16), FX32_ONE);
            s16 target = Vec3_HorzAngle(&mPos, &mChasePlayer->mPos);
            if (mVariant == BMB_VARIANT_ACTIVATED) {
                /* daPly_c::mGrabbedByActor: stop turning toward a held player. */
                if (IsGrabbed(mChasePlayer))
                    target = mPrevAngle.y;
            }
            ApproachLinear(mPrevAngle.y, target, 0x800);
            mAngle.y = mPrevAngle.y;
        }
        mAnmModel.speed = mHorzSpeed >> 3;
    }
    mAnmModel.dExtFrameCtrl_c::Advance();
}

/* ==========================================================================
 * ======================================================================== */

extern "C" {

void daBmb_c::BeginTurn() {
    extern int gActorRng;

    mState = STATE_TURN;
    mTurnCount += 1;
    daPly_c *o = mChasePlayer;
    if (o == 0) {
        mTargetAngY = Vec3_HorzAngle(&mPos, &mHomePos);
        if (Vec3_Dist(&mPos, &mHomePos) >= FX32_CONST(1280))
            return;
        unsigned int r = RandomIntInternal(&gActorRng);
        mTargetAngY += (short)(r >> 0x10);
        return;
    }
    mTargetAngY = Vec3_HorzAngle(&mPos, &o->mPos);
}
}

/* ==========================================================================
 *
 * mState arm 1 (COINED NAME -- ov102 carries this address and no identifier;
 * UpdateState switching on mState is what proves the index): turns the facing angle (+0x94) toward the stored target angle (+0x3ee) at 0x400 a
 * frame with no target actor and 0x800 with one, mirrors it into +0x8e, advances
 * the animation, and once the two angles meet -- and only while mState is not 2 --
 * hands off to BeginWalk.
 * ======================================================================== */

void daBmb_c::State1() {
    if (mChasePlayer == 0) {
        mAnmModel.speed = FX32_CONST(0.5);
        ApproachLinear(mPrevAngle.y, mTargetAngY, 0x400);
    } else {
        mAnmModel.speed = FX32_ONE;
        ApproachLinear(mPrevAngle.y, mTargetAngY, 0x800);
    }
    mAngle.y = mPrevAngle.y;
    mAnmModel.dExtFrameCtrl_c::Advance();
    if (mState == STATE_NOTICE_HOP) return;
    if (mPrevAngle.y != mTargetAngY)
        return;
    BeginWalk();
}

/* ==========================================================================
 *
 * mState arm 2. It calls the inherited dActor_c::SpawnGroundPuff at this
 * Bob-omb's position.
 * ======================================================================== */

void daBmb_c::State2() {
    if (mWithMeshClsn.JustHitGround()) {
        struct Vector3 v;
        v.x = mPos.x;
        v.y = mPos.y;
        v.z = mPos.z;
        SpawnGroundPuff(&v, 1);
    }
    if (mWithMeshClsn.IsOnGround()) {
        if (mChasePlayer == 0) {
            mHorzSpeed = FX32_CONST(5);
        }
        BeginTurn();
    } else {
        State1();
    }
}

/* ==========================================================================
 * ======================================================================== */

void daBmb_c::BeginCarried() {
    mState = STATE_CARRIED;
    mVertAccel = 0;
    mHorzSpeed = 0;
    mAnmModel.SetAnim((BCA_File *)gBmbCarryAnimFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    LightFuse(0x96);
    mdCc_c.flags |= DCC_CHAR_MOVEMENT;
    mdCc_c.flags &= ~DCC_CHAR_PROJECTILE;
}

/* ==========================================================================
 *
 * mState arm 3 (COINED NAME -- ov102 carries this address and no identifier;
 * UpdateState switching on mState is what proves the index): the held arm: on mFlags bit 0x400 it runs Throw (which checks
 * mState == 3, runs BeginThrown, copies the carrier's facing angle and
 * clears mCarrier), on bit 0x100 it does nothing at all, and otherwise it hands off
 * to BeginWalk.  Always advances the animation.
 * ======================================================================== */

static inline int IsFlagSet(dActor_c *actor, u32 bit) {
    return (actor->mFlags & bit) != 0;
}

void daBmb_c::State3()
{
    /* Nothing names these two mFlags bits yet, so they are tested through
     * IsFlagSet rather than a guessed meaning. The int-returning predicate is
     * what leaves the cartridge's materialized 0/1 behind each test.
     *
     * The empty 0x100 arm is real -- on that bit this state does nothing at all,
     * and the else-branch is what carries the work. */
    if (IsFlagSet(this, 0x400)) {
        Throw();
    } else if (IsFlagSet(this, 0x100)) {
    } else {
        BeginWalk();
    }
    mAnmModel.dExtFrameCtrl_c::Advance();
}

/* ==========================================================================
 * ======================================================================== */

extern "C" {

/* THE QUAD VIEW AND ITS TWO TABLES SIT AT FILE SCOPE. A function-local class
   has no linkage, so an extern of that type is ill-formed. Hoisting the type
   changes nothing the compiler emits. */
typedef struct { int v[4]; } Quad;
/* Thrown-bob-omb launch speeds, indexed by the carrier's param1 (clamped to 4):
   horizontal, then vertical. */
extern "C" Quad sThrowHorzSpeeds = {{0x28000, 0x28000, 0x50000, 0x28000}};
extern "C" Quad sThrowVertSpeeds = {{0xa000, 0xa000, 0x1a000, 0xa000}};
}

void daBmb_c::BeginThrown() {
    Quad a1 = sThrowHorzSpeeds;
    Quad a2 = sThrowVertSpeeds;
    daPly_c *p = mCarrier;
    u32 idx = 0;
    if (p != 0) {
        idx = p->param1;
        if (idx > 4)
            idx = 4;
    }
    mHorzSpeed = a1.v[idx];
    mSpeed.y = a2.v[idx];
    mState = STATE_THROWN;
    mAnmModel.SetAnim((BCA_File *)gBmbWalkAnimFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mVertAccel = -FX32_CONST(2);
}

/* ==========================================================================
 *
 * mState arm 4 (COINED NAME -- ov102 carries this address and no identifier;
 * UpdateState switching on mState is what proves the index): the thrown arm: unless the collision actor reports neither ground nor wall contact
 * it calls LightFuse(4) and zeroes the forward speed.
 * ======================================================================== */

int daBmb_c::State4() {
    if (mWithMeshClsn.IsOnGround() == 0) {
        int r = mWithMeshClsn.IsOnWall();
        if (r == 0) return r;
    }
    LightFuse(4);
    mHorzSpeed = 0;
    return 0;
}

/* Void on purpose. An int return keeps r0 live, so the final param1 = 0
   lands in r1 and the function no longer matches. */
void daBmb_c::BeginRespawn() {
    u8 variant;

    mFlags &= ~0x10000000;
    variant = mVariant;
    if (!(variant < BMB_VARIANT_INERT || variant == BMB_VARIANT_HOME_BOUND)) {
        KillAndTrackInDeathTable();
        return;
    }

    mState = STATE_RESPAWN;
    mHorzSpeed = 0;
    mdCc_c.Clear();

    mFlags &= 0xfff1fffe;
    mPos.x = mHomePos.x;
    mPos.y = mHomePos.y;
    mPos.z = mHomePos.z;
    mShouldRender = 0;
    mChasePlayer = 0;
    mCarrier = 0;
    mFuse = 0;
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mAngle.x = 0;
    mAngle.y = 0;
    mAngle.z = 0;
    mPrevAngle.x = 0;
    mPrevAngle.y = 0;
    mPrevAngle.z = 0;

    {
        s16 angle = mHomeAngleY;
        mAngle.y = angle;
        s16 copy = mAngle.y;
        mPrevAngle.y = copy;
    }

    mdCc_c.flags &= ~(DCC_CHAR_MOVEMENT | DCC_EXPLOSION);
    mdCc_c.flags |= DCC_CHAR_PROJECTILE;
    mdCc_c.radius = FX32_CONST(60);
    mdCc_c.height = FX32_CONST(80);

    mWithMeshClsn.SetRadius(FX32_CONST(50));
    mWithMeshClsn.SetHeight(FX32_CONST(50));
    param1 = 0;
}

/* ==========================================================================
 *
 * mState arm 5 (COINED NAME -- ov102 carries this address and no identifier;
 * UpdateState switching on mState is what proves the index): the dormant arm, which BeginRespawn puts the actor into after clearing
 * mShouldRender: once the camera player is at least 0x7d0000 away -- or the actor is
 * off-camera and gGameMode is 1 -- it runs BeginWalk, sets mFlags
 * 0x10000001 and turns rendering back on.
 * ======================================================================== */

static inline int IsVsMode(void) {
    return gGameMode == GAME_MODE_VS;
}

void daBmb_c::State5()
{
    if (DistToCPlayer() < FX32_CONST(2000))
        return;
    if ((mFlags & MFLAG_OFF_SCREEN) == 0) {
        if (!IsVsMode())
            return;
    }
    BeginWalk();
    mFlags |= 0x10000001;
    mShouldRender = 1;
}

/* ==========================================================================
 * ======================================================================== */

void daBmb_c::NoticePlayer() {
    daPly_c *pl;
    struct Vector3 v;

    mChasePlayer = 0;
    pl = ClosestPlayer();
    if (!pl) return;
    if (Vec3_Dist(&mPos, &pl->mPos) > FX32_CONST(400))
        return;
    {
        const Vector3 &p = pl->mPos;
        v = p;
    }
    if (AngleDiff(Vec3_HorzAngle(&mPos, &v), mAngle.y) >= mNoticeAngle)
        return;
    mChasePlayer = pl;
    LightFuse(0x96);
}

/* ==========================================================================
 *
 * The positions are plain Vector3 locals: its user-declared dtor keeps the
 * never-read eaterPos copy and the zeroing of p. The eater's angle and head
 * rotation are block-scoped Vector3_16 copies, and p is offset x first, then
 * y, then z; declared at function scope they lose the dead stores (0x424
 * against 0x44c). mHeadBoneRot is u16[3] in daPly_c.h, so its copy takes a
 * cast. The shard's chained `& 0xFFFFFFFFu` masks were C-only and were
 * dropped; the plain `&&` MATCHES.
 * ======================================================================== */

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

void daBmb_c::UpdateAttachedPose() {
    extern Matrix4x3 gScratchMtx;

    Vector3 p;
    Vector3 eaterPos;
    Vector3 d;
    Matrix4x3 *src;
    /* Plain short-circuit.  A chain of `& 0xFFFFFFFFu` masks is C-only: under
     -lang c++ the `&&` is a bool and the mask costs three instructions. */
    if ((mVariant == BMB_VARIANT_INERT) && ((src = mCarryMatrix) != 0)) {
        mAnmModel.mat4x3 = *src;
    } else {
        daPly_c *player0;
        if ((IsFlagSet(this, 0x4000) && ((player0 = mCarrier) != 0)) &&
            (player0->mCarryMatrix != 0)) {
            dExtAnmModel_c *ret = (dExtAnmModel_c *)player0->GetBodyModel();
            u8 idx = 0;
            if (mCarrier->IsFrontSliding() != 0) {
                idx = 1;
            }
            if ((mCarrier->LostGrabbedObject() != 0) &&
                ((((u32)(ret->currFrame << 4)) >> 0x10) < 0xe)) {
                idx = 1;
            }
            if (mCarrier->param1 == PLAYER_CHAR_WARIO) {
                idx = (idx + 2);
            }
            ApproachAsymptoticMinStep(mCarryOff, gBmbCarryOffsets[idx].x, 0x800, 0x3e8000, 4);
            ApproachAsymptoticMinStep(&mCarryOff[1], gBmbCarryOffsets[idx].y, 0x800, 0x3e8000, 4);
            ApproachAsymptoticMinStep(&mCarryOff[2], gBmbCarryOffsets[idx].z, 0x800, 0x3e8000, 4);
            Matrix4x3 *rmtx = UpdateCarry(*mCarrier, *(Vector3 *)mCarryOff);
            mAnmModel.mat4x3 = *rmtx;
        } else {
            mCarryOff[0] = 0;
            mCarryOff[1] = 0;
            mCarryOff[2] = 0;
            Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
            mAnmModel.mat4x3.t.x = mPos.x >> 3;
            mAnmModel.mat4x3.t.y = mPos.y >> 3;
            mAnmModel.mat4x3.t.z = mPos.z >> 3;
        }
    }
    if (IsFlagSet(this, 0x4000) || (mFuse != 0)) {
        p.x = 0;
        p.y = 0;
        p.z = 0;
        gScratchMtx = mAnmModel.mat4x3;
        MTX_Concat43(&mAnmModel.data.transforms[2], &gScratchMtx, &gScratchMtx);
        p.x = gScratchMtx.t.x;
        p.y = gScratchMtx.t.y;
        p.z = gScratchMtx.t.z;
        Vec3_Lsl(&d, &p, 3);
        p = d;
        if (IsFlagSet(this, 0x4000)) {
            mCarryParticle =
                Particle::System::New(mCarryParticle, kPtclBobOmbCarried, p.x, p.y, p.z, 0, 0);
        }
        if (mFuse != 0) {
            if (IsInYoshiMouth(this)) {
                if (mEatingPlayer != 0) {
                    eaterPos = mEatingPlayer->mPos;
                    gScratchMtx = mEatingPlayer->mHeadMatrix;
                    p.x = gScratchMtx.t.x;
                    p.y = gScratchMtx.t.y;
                    p.z = gScratchMtx.t.z;
                    Vec3_LslInPlace(&p, 3);
                    daPly_c *eater = mEatingPlayer;
                    Vector3_16 rot = eater->mAngle;
                    Vector3_16 head = (const Vector3_16 &)eater->mHeadBoneRot;
                    rot.y = rot.y + 0x1800 - head.y;
                    p.x += FX_SinIdx((u16)rot.y >> 4) * 0x3c;
                    p.y += FX32_CONST(20);
                    p.y += FX_SinIdx((u16)head.y >> 4) * 0x1e;
                    p.z += FX_CosIdx((u16)rot.y >> 4) * 0x3c;
                }
            }
            mFuseParticle =
                Particle::System::New(mFuseParticle, kPtclBobOmbFuse, p.x, p.y, p.z, 0, 0);
        }
    }
    UpdateShadow();
}

/* ==========================================================================
 * ======================================================================== */

void daBmb_c::UpdateShadow() {
    int v;
    int b = (mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
    if (b)
        return;

    v = mPos.y;
    if (mWithMeshClsn.IsOnGround() == 0) {
        dBgCh_Gnd rg;
        rg.SetObjAndPos(mPos, (dActor_c *)0);
        if (rg.DetectClsn() != 0)
            v = rg.clsnY;
    }

    {
        int b2 = (mFlags & ACTOR_FLAG_CARRIED) != 0;
        if (b2) {
            daPly_c *p = mCarrier;
            if (p != 0) {
                if (p->mCarryMatrix != 0)
                    v = p->mPos.y;
            }
        }
    }

    mMatrix.t.x = mPos.x >> 3;
    mMatrix.t.y = v >> 3;
    mMatrix.t.z = mPos.z >> 3;

    DropShadowRadHeight(mShadowModel, mMatrix, mScale.x * 0x50, FX32_CONST(30), 0xf);
}

/* ==========================================================================
 * ======================================================================== */

extern "C" {

void daBmb_c::PickUp(int a1) {
    if (mState == STATE_CARRIED || mState == STATE_THROWN)
        return;
    if (mFuse > 4 || mFuse == 0) {
        mCarrier = (daPly_c *)a1;
        BeginCarried();
    }
}
}

/* ==========================================================================
 * ======================================================================== */

extern "C" {

void daBmb_c::Throw() {
    if (mState != STATE_CARRIED)
        return;
    BeginThrown();
    mPrevAngle.y = mCarrier->mAngle.y;
    mCarrier = 0;
}
}

/* ==========================================================================
 *
 * CALLED FROM OUTSIDE THIS TU: daBombking_c::TickThrowBomb, and ov102's own
 * daObjHatenaBlock_c run.
 * ======================================================================== */

void daBmb_c::LightFuse(unsigned int count) {
    unsigned int cur = mFuse;
    if (cur == 0 || cur > count) {
        mFuse = (unsigned short)count;
    }
    mFlags &= ~MFLAG_CLIP_BEHAVIOR;
}

/* ==========================================================================
 *
 * The fuse.  Each frame it counts mFuse down and keeps the fuse-tick sound
 * going.  Over the last four counts it swells the body, the hit cylinder and
 * the mesh-collision size; at 1 it detonates and returns 0.  With no fuse lit it
 * hands the frame to the hit reactions (CheckInteractions).
 * ======================================================================== */

int daBmb_c::UpdateFuse() {
    if (DecIfAbove0_Short(&mFuse)) {
        mFuseSound = Sound::PlayLong(mFuseSound, NCS_SEQARC_SCENE, NCS_SE_SCL_BMH_STEAM, mCamSpacePos, 0);
    }

    {
        unsigned short st = mFuse;
        if (st != 0 && st <= 4) {
            mdCc_c.flags &= ~DCC_YOSHI_TONGUE;
            if (mFuse == 1) {
                Explode();
                return 0;
            }
            {
                int v = ((5 - mFuse) << 12) / 4 + 0x1000;
                mScale.z = v;
                mScale.y = mScale.z;
                mScale.x = mScale.y;
                mdCc_c.radius = v * 0x3c;
                mdCc_c.height = v * 0x50;
                mWithMeshClsn.SetRadius(v * 0x3c);
                mWithMeshClsn.SetHeight(v * 0x3c);
                ((BgChEvt *)&mWithMeshClsn)->NotifyWallAttacked1(this);
            }
            {
                mdCc_c.flags &= ~DCC_CHAR_PROJECTILE;
                if (mFuse == 2) {
                    mdCc_c.flags |= DCC_EXPLOSION;
                }
            }
        } else {
            CheckInteractions();
        }
    }
    return 1;
}

/* ==========================================================================
 * ======================================================================== */

void daBmb_c::CheckInteractions() {
    int t;
    if (FindEgg(mdCc_c) || (mdCc_c.hitFlags & 0x20000)) {
        mFuse = 4;
        mFlags &= ~MFLAG_CLIP_BEHAVIOR;
        mHorzSpeed = 0;
        return;
    }
    t = (int)GetGrabbingPlayer(&mdCc_c);
    if (t) {
        PickUp(t);
        return;
    }
    t = mdCc_c.hitFlags;
    if (t & DCC_FIRE) {
        LightFuse(4);
        return;
    }
    if (!(t & (DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK))) return;
    t = mState;
    if (t < 0) return;
    if (t > 2) return;
    {
        dActor_c *hitter = dActor_c::FindWithID(mdCc_c.otherOwner);
        if (!hitter) return;
        BeginThrown();
        mPrevAngle.y = hitter->mAngle.y;
        UpdatePos(&mdCc_c);
        mWithMeshClsn.ClearGroundFlag();
    }
}

/* ==========================================================================
 * ======================================================================== */

void daBmb_c::UpdateState() {
    if (mState < STATE_NOTICE_HOP && mAnmModel.file == (BCA_File *)gBmbWalkAnimFile.filePtr) {
        if (mAnmModel.WillHitFrame(0) != 0 || mAnmModel.WillHitFrame(0x10) != 0) {
            PlayBank3SoundAt(NCS_SE_SCT_BMH_WALK, &mCamSpacePos);
        }
    }
    switch (mState) {
    case STATE_WALK:
        State0();
        return;
    case STATE_TURN:
        State1();
        return;
    case STATE_NOTICE_HOP:
        State2();
        return;
    case STATE_CARRIED:
        State3();
        return;
    case STATE_THROWN:
        State4();
        return;
    case STATE_RESPAWN:
        State5();
        return;
    }
}

/* ==========================================================================
 *
 * CALLED FROM OUTSIDE THIS TU: daWanwan_c::HandleCylinderHit and
 * daCnn_c::StateWaitForRider.
 * ======================================================================== */

void daBmb_c::Explode() {
    Vector3 v;
    int y, z, w;
    mdCc_c.flags &= ~DCC_YOSHI_TONGUE;
    y = mPos.y;
    z = mPos.z;
    w = y + FX32_CONST(120);
    v.x = mPos.x;
    v.y = w;
    v.z = z;
    if (mCoinType) {
        dActor_c::Spawn(ACTOR_COIN, 2, v, 0, mAreaId, -1);
        mCoinType = ENEMY_COIN_NONE;
    }
    PlayBank3SoundAt(NCS_SE_SCT_BMH_EXPLOSION, &mCamSpacePos);
    v.y = mPos.y + FX32_CONST(100);
    Particle::System::NewSimple(kPtclBobOmbExplodeA, v.x, v.y, v.z);
    Particle::System::NewSimple(kPtclBobOmbExplodeB, v.x, v.y, v.z);
    Particle::System::NewSimple(kPtclBobOmbExplodeC, v.x, v.y, v.z);
    Particle::System::NewSimple(kPtclBobOmbExplodeD, v.x, v.y, v.z);
    Particle::System::NewSimple(kPtclBobOmbExplodeE, v.x, v.y, v.z);
    ((BgChEvt *)&mWithMeshClsn)->NotifyWallAttacked1(this);
    if (mCarrier) {
        Vector3 w;
        mCarrier->DropActor();
        w.x = mPos.x;
        w.y = mPos.y;
        w.z = mPos.z;
        mCarrier->Hurt(w, 2, FX32_CONST(12), 1, 0, 1);
        mCarrier = 0;
    } else if (mdCc_c.otherOwner) {
        dActor_c *a = dActor_c::FindWithID(mdCc_c.otherOwner);
        if (a) {
            if (mdCc_c.hitFlags & DCC_PLAYER) {
                Vector3 w;
                w.x = mPos.x;
                w.y = mPos.y;
                w.z = mPos.z;
                ((daPly_c *)a)->Hurt(w, mHurtDamage, FX32_CONST(12), 1, 0, 1);
            }
        }
    }
    if (mEatingPlayer) {
        Vector3 w;
        w.x = mPos.x;
        w.y = mPos.y;
        w.z = mPos.z;
        mEatingPlayer->Hurt(w, mHurtDamage, FX32_CONST(12), 1, 0, 1);
        mEatingPlayer->ClearMouthObject();
        mEatingPlayer = 0;
    }
    BeginRespawn();
}

/* ==========================================================================
 * Vtable slot 19.
 * ======================================================================== */

void daBmb_c::OnTurnIntoEgg(daPly_c &player) {
    if (mCoinType == ENEMY_COIN_PLAIN) {
        Sound::PlayBank3(NCS_SE_SCT_COIN_OUTDOOR, mCamSpacePos);
        GiveCoins(player.mPlayerNo, 1);
        player.Heal(0x100);
    }
    BeginRespawn();
}

/* ==========================================================================
 * ======================================================================== */

/* ExplodeWhenFallenBelowHome: variant 2 or 3 more than 0x12c000 below mHomePos, with the
 * fuse not already in its last 4 counts: LightFuse(4), so UpdateFuse detonates it three
 * frames later; variant 3, BeginWalk(); callers are Behavior and UpdateInertVariant
 */
void daBmb_c::ExplodeWhenFallenBelowHome() {
    if ((unsigned char)(mVariant + 0xfe) > 1)
        return;
    if (mPos.y >= mHomePos.y - FX32_CONST(300))
        return;
    {
        unsigned short v = mFuse;
        if (v > 4)
            ;
        else if (v != 0)
            return;
    }
    LightFuse(4);
    mVariant = BMB_VARIANT_ACTIVATED;
    mdCc_c.flags &= ~DCC_CHAR_MOVEMENT;
    BeginWalk();
}

/* ==========================================================================
 *
 * CALLED FROM OUTSIDE THIS TU: daECreate_c::Behavior, daBombking_c::TickThrowBomb, and
 * ov102's own daObjHatenaBlock_c run.
 * ======================================================================== */

void daBmb_c::ChaseClosestPlayer() {
    LightFuse(0x96);
    mChasePlayer = ClosestPlayer();
    BeginWalk();
}

/* ==========================================================================
 * ======================================================================== */

int daBmb_c::UpdateEatenByYoshi() {
    daPly_c *player;

    int eatState = UpdateYoshiEat(mWithMeshClsn);
    if (eatState != 0) {
        mFlags &= ~0x10000000u;

        player = mEatingPlayer;
        if (player != 0) {
            if (player->IsInsideOfCannon() == 0 && player->IsBeingShotOutOfCannon() == 0) {
                if (UpdateFuse() == 0) {
                    mFlags &= ~0xe0000u;
                    mEatenByYoshi = 0;
                    return 1;
                }
            } else {
                LightFuse(3);
            }
        }

        if (mVariant == BMB_VARIANT_INERT) {
            mVariant = BMB_VARIANT_ACTIVATED;
            mState = STATE_WALK;
            mAnmModel.SetAnim((BCA_File *)gBmbWalkAnimFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
            mTurnTimer = 512;
            mVertAccel = -FX32_CONST(2);
            mdCc_c.flags &= ~DCC_CHAR_MOVEMENT;
        }

        if (eatState == YOSHI_EAT_STATE_HELD) {
            LightFuse(0x50);
        }

        if (eatState == YOSHI_EAT_STATE_SPAT_OUT) {
            if (mWithMeshClsn.IsOnGround() != 0) {
                mUnusedState = 3;
            }
        }

        if (mEatenByYoshi != 0) {
            if (mSpitOutTimer == 5) {
                mdCc_c.flags &= ~DCC_YOSHI_TONGUE;
            }
        }

        if (SpawnParticlesIfHitOtherObj(mdCc_c) != 0 ||
            (eatState == YOSHI_EAT_STATE_SPAT_OUT && mWithMeshClsn.IsOnGround() != 0)) {
            LightFuse(4);
            mEatenByYoshi = 0;
            return 1;
        }

        mdCc_c.Clear();
        if (mEatenByYoshi != 0) {
            if (mSpitOutTimer == 0) {
                mdCc_c.dCc_c::Update();
            }
        }
        UpdateAttachedPose();
        return 1;
    }
    return 0;
}

/* ==========================================================================
 * ======================================================================== */

/* UpdateInertVariant: runs Behavior's variant-2 branch (the variant that starts inert, per
 * the file header): follows mCarryMatrix while one is set, otherwise falls with its own
 * physics and, once on the ground, becomes variant 3 and BeginWalk()s; sole caller
 * Behavior
 */
int daBmb_c::UpdateInertVariant() {
    if (mVariant == BMB_VARIANT_INERT) {
        if (mCarryMatrix != 0) {
            UpdateAttachedPose();
            return 1;
        }
        UpdatePos(&mdCc_c);
        UpdateWMClsn(mWithMeshClsn, 0);
        UpdateAttachedPose();
        ExplodeWhenFallenBelowHome();
        mdCc_c.Clear();
        mdCc_c.dCc_c::Update();
        if (mWithMeshClsn.JustHitGround()) {
            Vector3 v;
            v.x = mPos.x;
            v.y = mPos.y;
            v.z = mPos.z;
            SpawnGroundPuff(&v, 1);
        }
        if (mWithMeshClsn.IsOnGround() == 0)
            return 1;
        mdCc_c.flags &= ~DCC_CHAR_MOVEMENT;
        mVariant = BMB_VARIANT_ACTIVATED;
        BeginWalk();
        return 1;
    }
    return 0;
}

/* ==========================================================================
 * Vtable slot 29.
 *
 * Below this, at daBmb_c and daBmb_c, the compiler emits D0 and D1 from
 * the header's inline destructor body.  Nothing is written for them here.
 * ======================================================================== */

s32 daBmb_c::OnAimedAtWithEgg() {
    return 0x32000;
}
