//cpp
/* Koopa Troopa, separable from its shell (ov062/daNknk_c). Both the
 * normal and the small registry profiles construct this same class.
 * Reactions pick a state into mDeathState; the state machine does the rest.
 *
 * Source runs in reverse ROM order (highest address first). Do not reorder.
 */

// leftovers:
// - PlayBank3SoundAt is the bank-3 Sound::Play wrapper.
// Inline definitions in Koopa.h, emitted here by the two factories.
/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_nknk_AssetId {
    ASSET_NOKONOKO_BMD = 0x03ba,
    ASSET_NOKONOKO_DIVE_BCA = 0x03bb,
    ASSET_NOKONOKO_DIVE_ED_BCA = 0x03bc,
    ASSET_NOKONOKO_DIVE_ST_BCA = 0x03bd,
    ASSET_NOKONOKO_RED_BMD = 0x03c0,
    ASSET_NOKONOKO_RUN_BCA = 0x03c1,
    ASSET_NOKONOKO_WAIT1_BCA = 0x03c2,
    ASSET_NOKONOKO_WAIT2_BCA = 0x03c3,
    ASSET_NOKONOKO_WALK_BCA = 0x03c4,
    ASSET_NOKONOKO_WALK_ED_BCA = 0x03c5,
    ASSET_NOKONOKO_WALK_ST_BCA = 0x03c6
};

#include "Koopa.h"
#include "ParticleIds.h"
#include "common.h"
#include "types.h"
#include "dActor_c.h"
#include "dBgCh_Actr.h"
#include "dExtFrameCtrl_c.h"
#include "decl_dBgCh_Actr.h"
#include "decl_common.h"
#include "decl_Enemy.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "decl_ActorBase.h"
#include "decl_dCcAc_c.h"
#include "decl_ShadowModel.h"
#include "Particle__System.h"
#include "Particle__Manager.h"
#include "dBgPi.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "Sound.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "LevelRng.h"
#include "sound_data.h"
#include "enemy_death_ids.h"

#define NKNK_SMALL_SCALE 0x599        /* scale (fx32, about 0.35) of the small NOKONOKO_S */
#define NKNK_TURN_RANDOM_MASK 0x1fff  /* random part of a turn, under 45 degrees (16-bit angle) */
#define NKNK_FAR_DIST 0x7FFFFFFF      /* starting bestDist of a nearest-target search */

#define NKNK_SLIDE_DECEL 0x4cc       /* SlideToStop's argument while the shell slides */
#define NKNK_DIVE_SLIDE_DECEL 0x800  /* SlideToStop's argument in UpdateDive */
#define NKNK_WALK_ACCEL 0x4cc        /* ApproachLinear step of mHorzSpeed while it walks */
#define NKNK_VERT_SPEED_DIVISOR 30          /* mSpeed.y = distance / this: the vertical speed to cover it */
#define NKNK_RANDOM_BIT15 0x8000     /* top bit of the 16-bit random value: a coin flip */
#define NKNK_COIN_KIND 2 /* GivePlayerCoins' last argument for the coin it pays */
#define NKNK_KILL_MODE 3 /* last argument of UpdateKillByInvincibleChar */
#define NKNK_CLIFF_ANGLE_LIMIT 0x3800 /* IsGoingOffCliff angle limit, about 79 degrees */
#define NKNK_MATERIAL_NO_SHELL 1 /* material list index shown for the shell-less variant and hidden otherwise */
#define NKNK_MATERIAL_SHELL 2 /* material list index shown while the shell is on */
#define NKNK_WALK_STEP_1_FIRST 2 /* walk animation frames in which a foot lands and kicks up dust: two windows */
#define NKNK_WALK_STEP_1_LAST 8
#define NKNK_WALK_STEP_2_FIRST 0x13
#define NKNK_WALK_STEP_2_LAST 0x19
#define NKNK_RUN_STEP_1_FIRST 2 /* the same for the run animation */
#define NKNK_RUN_STEP_1_LAST 5
#define NKNK_RUN_STEP_2_FIRST 8
#define NKNK_RUN_STEP_2_LAST 0xb
#define NKNK_LANDING_DUST_FRAME 0x1e /* animation frame on which the landing dust is spawned */
#define NKNK_DIVE_BOOST_DIV 5 /* the dive speed is mHorzSpeed plus a fifth of it */
#define NKNK_WAIT_RAND_RANGE 70 /* the timer is a random 0..69 frames */
#define NKNK_WAIT_MIN_FRAMES 30 /* plus this */
#define NKNK_BLUE_COIN_PARAM 2 /* spawnParam of the blue coin it drops */
#define NKNK_DUST_OFFSET_NOKONOKO 0xf /* units the footstep dust is raised and pushed out for the big NOKONOKO */
#define NKNK_DUST_OFFSET_SMALL 0xa /* the same for the small one */
#define NKNK_DUST_SELF_DESTRUCT_FLAG 0xf9 /* argument of Particle::SetSelfDestructFlag for the footstep dust */

#define NKNK_DIST_NONE 0x7fffffff /* initial distance: nothing measured yet */

#define NKNK_FLAGS_BASE 0x10000000 /* dActor_c::mFlags profile bit, consumer unrecovered */

/* Loop bounds: the number of entries each loop walks, named after the array it indexes. */
#define NKNK_NUM_ANIM_FILES 9

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define NKNK_UPDATE_RUN_STATE_TIMER_FRAMES_LIMIT 30
#define NKNK_UPDATE_CHASE_SHELL_TURN_TIMER_FRAMES 20
#define NKNK_UPDATE_CHASE_SHELL_TIMER_FRAMES 20
#define NKNK_UPDATE_WALK_NO_SHELL_TIMER_FRAMES 20
#define NKNK_DROP_SHELL_INVINCIBLE_TIMER_FRAMES 10
#define NKNK_SPAWN_LANDING_DUST_LANDING_DUST_TIMER_FRAMES 10

/* Positions are shifted right by this to build a model or shadow matrix translation. */
#define NKNK_POS_SHIFT 3

/* Collider masks: hit flags this actor reacts to / tests for (see DCC_* in dCc_c.h). */
#define NKNK_VULN_FLAGS (DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_YOSHI_TONGUE | DCC_FIRE | DCC_COLLECTABLE | DCC_ENEMY | DCC_PLAYER_INTERACT | 0x20800)
#define NKNK_HIT_MASK (DCC_DIVE | DCC_EGG | 0x20000)
#define NKNK_HIT_MASK_2 (DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EXPLOSION | DCC_FIRE)
#define NKNK_HIT_MASK_3 (DCC_DIVE | 0x20000)

/* Opacity (0..31) of the drop shadow. */
#define NKNK_SHADOW_ALPHA 15

/* Indices into sNknkAnimFiles, named after their files. */
#define ANIM_WALK_ST 0
#define ANIM_WALK 1
#define ANIM_WALK_ED 2
#define ANIM_RUN 3
#define ANIM_WAIT1 4
#define ANIM_DIVE_ST 6
#define ANIM_DIVE 7
#define ANIM_DIVE_ED 8

/* daNknk_c::mKoopaVariant. NOKONOKO_S starts SMALL; DropShell turns a SHELL
 * Koopa into NO_SHELL. */
#define KOOPA_VARIANT_SHELL 0
#define KOOPA_VARIANT_NO_SHELL 1
#define KOOPA_VARIANT_SMALL 2

/* daNknk_c::mState for a Koopa with its shell (UpdateStateWithShell). */
#define SHELL_STATE_WAIT_UNTIL_GROUNDED 0
#define SHELL_STATE_WAIT 1
#define SHELL_STATE_WALK 2
#define SHELL_STATE_RUN 3
#define SHELL_STATE_SHELL_SLIDE 4

/* daNknk_c::mState for a shell-less Koopa (UpdateStateNoShell, mKoopaVariant 1). 2 and 3 both run UpdateDive. */
#define NOSHELL_STATE_WAIT_UNTIL_GROUNDED 0
#define NOSHELL_STATE_CHASE_SHELL 1
#define NOSHELL_STATE_DIVE 2
#define NOSHELL_STATE_SHELL_LOST 3
#define NOSHELL_STATE_WAIT 4
#define NOSHELL_STATE_WALK 5

/* daNknk_c::mWalkState: UpdateWalkStart, UpdateWalk, UpdateWalkEnd. */
#define WALK_STATE_START 0
#define WALK_STATE_WALK 1
#define WALK_STATE_END 2


/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_YOSHI_MOUTH_B 0x40000

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191
#define ACTOR_NOKONOKO 203
#define ACTOR_NOKONOKO_S 204
#define ACTOR_SHELL 285
#define ACTOR_BLUE_COIN 290

/* 25000.0: the distance kept while there is nothing to chase. */
#define NKNK_NO_TARGET_DIST 0x61a8000

/* File-scope resource handles: the two models and the nine animation
 * handles. The code reaches them through the sNknkModelFiles,
 * sNknkShellModelFiles and sNknkAnimFiles pointer tables. The model and animation initialization paths both store
 * a u16 file ID at +0, a byte reference count at +2, and a loaded-file
 * pointer at +4. */

extern AnimFile *const sNknkAnimFiles[9];
extern const int sNknkAnimFlags[9];

extern SharedFilePtr *const sNknkModelFiles[2];
extern SharedFilePtr *const sNknkShellModelFiles[2];
extern ModelFile gShellGreenModelFile;
extern ModelFile gShellRedModelFile;

int SurfaceInfo_TestFlag0x20(int *p); /* CLPS bit 0x20: water */

daNknk_c *daNknk_c_classInit_NOKONOKO()
{
    return new daNknk_c;
}

daNknk_c *daNknk_c_classInit_NOKONOKO_S()
{
    return new daNknk_c;
}

s32 daNknk_c::OnYoshiTryEat() {
  if(mModelIndex==0) return YOSHI_EAT_HOLD;
  return YOSHI_EAT_FIRE;
}

void daNknk_c::OnTurnIntoEgg(daPly_c &player) {
    if (mCoinType == ENEMY_COIN_BLUE) {
        if (OnYoshiTryEat() == YOSHI_EAT_HOLD && !player.IsCollectingCap()) {
            player.RegisterEggCoinCount(0, 0, 1);
        } else {
            GivePlayerCoins(player, 1, NKNK_COIN_KIND);
        }
    }
    KillAndTrackInDeathTable();
}

/* daNknk_c::OnAimedAtWithEgg - named from vtable slot identity */
s32 daNknk_c::OnAimedAtWithEgg() {
    unsigned short v = actorID;
    int r;
    if (v == ACTOR_NOKONOKO) r = 1; else r = 0;
    if (r != 0) r = FX32_CONST(70); else r = FX32_CONST(37.5);
    return r;
}

int daNknk_c::InitResources()
{
    int i;
    int r, h;
    int kind;
    BMD_File* f;
    unsigned int isSpecial;

    kind = param1 & 1;
    mModelIndex = kind;

    for (i = 0; i < NKNK_NUM_ANIM_FILES; i++)
        dExtFrameCtrl_c::LoadFile(*sNknkAnimFiles[i]);

    f = dExtSimpleModel_c::LoadFile(*sNknkModelFiles[mModelIndex]);
    if (mAnmModel.SetFile(f, 1, -1) == 0)
        return 0;

    if (mShadowModel.InitCylinder() == 0)
        return 0;

    isSpecial = actorID == ACTOR_NOKONOKO_S; /* NOKONOKO_S */
    if (isSpecial)
    {
        mKoopaVariant = KOOPA_VARIANT_SMALL;
        mAnimSpeed = FX32_CONST(2);
        mScale.x = NKNK_SMALL_SCALE;
        mScale.y = NKNK_SMALL_SCALE;
        mScale.z = NKNK_SMALL_SCALE;
        r = FX32_CONST(30);
        h = FX32_CONST(50);
    }
    else
    {
        mKoopaVariant = KOOPA_VARIANT_SHELL;
        mAnimSpeed = FX32_CONST(1.0);
        mScale.x = FX32_CONST(0.65);
        mScale.y = FX32_CONST(0.65);
        mScale.z = FX32_CONST(0.65);
        r = FX32_CONST(60);
        h = FX32_CONST(100);
        dExtSimpleModel_c::LoadFile(*sNknkShellModelFiles[mModelIndex]);
    }

    mdCc_c.Init(this, r, h, DCC_ENEMY, NKNK_VULN_FLAGS);

    mStateTimer = 0;
    mWalkState = WALK_STATE_START;
    mState = SHELL_STATE_WAIT;
    SetAnimByIndex(ANIM_WALK_ST);

    mCliffState = 0;
    mInvincibleTimer = 0;
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mWithMeshClsn.Init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);

    mWithMeshClsn.StartDetectingWater();

    mCoinType = ENEMY_COIN_BLUE;
    LoadBlueCoinModel();

    return 1;
}

int daNknk_c::Behavior()
{
    int state;
    int kind;

    if (UpdateKillByInvincibleChar(mWithMeshClsn, mAnmModel, NKNK_KILL_MODE) != 0)
        return 1;

    MakeVanishLuigiWork(mdCc_c);

    if (UpdateYoshiEat(mWithMeshClsn) != 0) {
        mFlags = mFlags & ~NKNK_FLAGS_BASE;
        if (SpawnParticlesIfHitOtherObj(mdCc_c) != 0) {
            PoofDust();
            SpawnBlueCoin();
            KillAndTrackInDeathTable();
        }
        if (mEatenByYoshi != 0)
            KillOnWaterFloor();
        UpdateModelMatrixAndShadow();
        mdCc_c.Clear();
        if (mEatenByYoshi != 0 && mSpitOutTimer == 0)
            mdCc_c.Update();
        if (mKoopaVariant == KOOPA_VARIANT_NO_SHELL)
            mState = NOSHELL_STATE_WAIT;
        else
            mState = SHELL_STATE_WAIT;
        if (mWithMeshClsn.IsOnGround() != 0) {
            mSafePos.x = mPos.x;
            mSafePos.y = mPos.y;
            mSafePos.z = mPos.z;
        }
        return 1;
    }

    if (mDeathState == ENEMY_DEATH_NONE) {
        if (IsTooFarAwayFromPlayer(FX32_CONST(1500)) != 0)
            return 1;

        {
            if (mLandingDustTimer != 0)
                mLandingDustTimer -= 1;
            mFlags = mFlags | NKNK_FLAGS_BASE;
        }
        UpdateClosestPlayer(FX32_CONST(1000));

        if (mState != 0)
            mAnmModel.Advance();

        kind = mKoopaVariant;
        state = mState;
        switch (kind) {
        case KOOPA_VARIANT_SHELL:
        case KOOPA_VARIANT_SMALL:
            UpdateStateWithShell();
            break;
        case KOOPA_VARIANT_NO_SHELL:
            UpdateStateNoShell();
            break;
        }

        {
            int ang = mPrevAngle.y;
            mAngle.y = (s16)ang;
            mStateTimer++;
        }
        if (state != mState || kind != mKoopaVariant) {
            mStateTimer = 0;
            mWalkState = WALK_STATE_START;
        }
        HandleCollision();
        UpdatePos(&mdCc_c);

        if (mDeathState == ENEMY_DEATH_NONE && mState != 0) {
            if (IsGoingOffCliff(mWithMeshClsn, FX32_CONST(50), NKNK_CLIFF_ANGLE_LIMIT, false, true, FX32_CONST(50)) != 0) {
                mPos.x = mSafePos.x;
                mPos.y = mSafePos.y;
                mPos.z = mSafePos.z;
            } else {
                mSafePos.x = mPos.x;
                mSafePos.y = mPos.y;
                mSafePos.z = mPos.z;
            }
        }

        UpdateWMClsn(mWithMeshClsn, 0);
        KillOnWaterFloor();
        mdCc_c.Clear();
        if (mDeathState == ENEMY_DEATH_NONE) {
            if (mInvincibleTimer == 0) {
                mdCc_c.Update();
            } else {
                mInvincibleTimer -= 1;
            }
        }
    } else {
        UpdateDeath(mWithMeshClsn);
    }

    UpdateModelMatrixAndShadow();
    return 1;
}

int daNknk_c::Render()
{
    int b = (mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
    if (b)
        return 1;
    if (mKoopaVariant == KOOPA_VARIANT_NO_SHELL) {
        mAnmModel.ShowMaterial(0, NKNK_MATERIAL_NO_SHELL);
        mAnmModel.HideMaterial(0, NKNK_MATERIAL_SHELL);
    } else {
        mAnmModel.HideMaterial(0, NKNK_MATERIAL_NO_SHELL);
        mAnmModel.ShowMaterial(0, NKNK_MATERIAL_SHELL);
    }
    Vector3 saved = mScale;
    if (mDeathState == ENEMY_DEATH_STOMP && mKoopaVariant == KOOPA_VARIANT_SMALL) {
        mScale.x = FX_MUL(mScale.x, FX32_CONST(0.5));
        mScale.y = FX_MUL(mScale.y, FX32_CONST(0.5));
        mScale.z = FX_MUL(mScale.z, FX32_CONST(0.5));
    }
    mAnmModel.Render(&mScale);
    mScale = saved;
    return 1;
}

/* fBase_c slot 12. Empty in the ROM: four bytes, `bx lr`.
 */
void daNknk_c::OnPendingDestroy()
{
}

int daNknk_c::CleanupResources()
{
  int b = actorID == ACTOR_NOKONOKO_S; /* NOKONOKO_S has no second model */
  if (b == 0)
  {
    sNknkShellModelFiles[mModelIndex]->Release();
  }
  sNknkModelFiles[mModelIndex]->Release();
  for (int i = 0; i < NKNK_NUM_ANIM_FILES; ++i)
  {
    sNknkAnimFiles[i]->Release();
  }
  UnloadBlueCoinModel();
  return 1;
}

void daNknk_c::UpdateWait() {
    mHorzSpeed = 0;
    if (mAnimIndex == ANIM_WALK_ED) {
        if (mAnmModel.Finished() == 0)
            return;
        SetAnimByIndex(ANIM_WAIT1);
        return;
    }
    if (mAnmModel.WillHitFrame((unsigned short)(mAnmModel.GetFrameCount() - 1)) != 0) {
        mWalkState++;
    } else {
        TryStartRun();
        return;
    }
    SetAnimByIndex(ANIM_WALK_ST);
    if (mKoopaVariant == KOOPA_VARIANT_NO_SHELL)
        mState = NOSHELL_STATE_WALK;
    else
        mState = SHELL_STATE_WALK;
    if (((unsigned int)RandomIntInternal(&gActorRng.value) >> 16) & NKNK_RANDOM_BIT15) {
        int r = ((unsigned int)RandomIntInternal(&gActorRng.value) >> 16) & NKNK_TURN_RANDOM_MASK;
        mTargetAngle = (s16)(mPrevAngle.y - r);
    } else {
        int r = ((unsigned int)RandomIntInternal(&gActorRng.value) >> 16) & NKNK_TURN_RANDOM_MASK;
        mTargetAngle = (s16)(mPrevAngle.y + r);
    }
    TryStartRun();
}

void daNknk_c::UpdateWalkWithShell() {
    if (mTurning) {
        mTurning = (ApproachLinear(mPrevAngle.y, mTargetAngle, DEG(2.8125)) ^ 1) != 0;
    } else {
        if (mPlayerDist >= NKNK_NO_TARGET_DIST) {
            mTargetAngle = mAimAngle;
        }
        mTurning = AngleAwayFromWallOrCliff(mWithMeshClsn, mTargetAngle);
        ApproachLinear(mPrevAngle.y, mTargetAngle, DEG(2.8125));
    }
    if (mAnimIndex == ANIM_WALK) {
        SpawnFootstepDust(NKNK_WALK_STEP_1_FIRST, NKNK_WALK_STEP_1_LAST, NKNK_WALK_STEP_2_FIRST, NKNK_WALK_STEP_2_LAST);
    }
    switch (mWalkState) {
    case WALK_STATE_START:
        UpdateWalkStart();
        break;
    case WALK_STATE_WALK:
        UpdateWalk();
        break;
    case WALK_STATE_END:
        UpdateWalkEnd();
        break;
    }
    TryStartRun();
}

void daNknk_c::UpdateRun() {
    if (mAnimIndex == ANIM_RUN)
        SpawnFootstepDust(NKNK_RUN_STEP_1_FIRST, NKNK_RUN_STEP_1_LAST, NKNK_RUN_STEP_2_FIRST, NKNK_RUN_STEP_2_LAST);

    if (mModelIndex != 0) {
        if (mStateTimer > NKNK_UPDATE_RUN_STATE_TIMER_FRAMES_LIMIT && DistToClosestPlayer() > FX32_CONST(800)) {
            if (ApproachLinear(mHorzSpeed, 0, FX32_ONE) == 0)
                return;
            mState = SHELL_STATE_WAIT;
            SetAnimByIndex(ANIM_WALK_ED);
            return;
        }
        ApproachLinear(mPrevAngle.y, mAimAngle, DEG(5.625));
        ApproachLinear(mHorzSpeed, FX32_CONST(17), FX32_ONE);
        return;
    }

    if (mPlayerDist >= NKNK_NO_TARGET_DIST) {
        mAimAngle += DEG(180);
        mPlayerDist = 0;
    }
    if (mStateTimer > NKNK_UPDATE_RUN_STATE_TIMER_FRAMES_LIMIT && mPlayerDist > FX32_CONST(800)) {
        if (ApproachLinear(mHorzSpeed, 0, FX32_ONE) == 0)
            return;
        mState = SHELL_STATE_WAIT;
        SetAnimByIndex(ANIM_WALK_ED);
        return;
    }
    ApproachLinear(mPrevAngle.y, (s16)(mAimAngle + DEG(180)), DEG(5.625));
    ApproachLinear(mHorzSpeed, FX32_CONST(17), FX32_ONE);
}

void daNknk_c::UpdateShellSlide() {
    if (mHorzSpeed != 0) {
        if (mWithMeshClsn.IsOnWall() != 0) {
            dBgPi *wall = mWithMeshClsn.GetWallResult();
            wall->surface.CopyNormalTo(mWallNormal);
            mPrevAngle.y = ReflectAngle(mWallNormal.x, mWallNormal.z, mPrevAngle.y);
        }
        SlideToStop(NKNK_SLIDE_DECEL);
        return;
    }

    {
        if (mTimer != 0) {
            mTimer--;
            if (mTimer != 0)
                return;
            SetAnimByIndex(ANIM_DIVE_ED);
            return;
        }
    }

    if (mAnmModel.WillHitFrame(NKNK_LANDING_DUST_FRAME) != 0)
        SpawnLandingDust();
    if (mAnmModel.Finished() == 0)
        return;
    mState = SHELL_STATE_WAIT;
    SetAnimByIndex(ANIM_WALK_ED);
}

void daNknk_c::WaitUntilGrounded() {
    int gr = mWithMeshClsn.IsOnGround();
    if (gr == 0) return;
    int v = mKoopaVariant;
    if (v == KOOPA_VARIANT_NO_SHELL) {
        mState = NOSHELL_STATE_WALK;
    } else {
        mState = SHELL_STATE_WALK;
    }
    SetAnimByIndex(ANIM_WALK_ST);
    SpawnLandingDust();
}

void daNknk_c::UpdateChaseShell() {
    int dist = NKNK_DIST_NONE;
    dActor_c *other;

    if (mAnimIndex == ANIM_RUN)
        SpawnFootstepDust(NKNK_RUN_STEP_1_FIRST, NKNK_RUN_STEP_1_LAST, NKNK_RUN_STEP_2_FIRST, NKNK_RUN_STEP_2_LAST);

    if (mTurning) {
        mTurning = (ApproachLinear(mPrevAngle.y, mTargetAngle, DEG(2.8125)) ^ 1) != 0;
    } else {
        if (mPlayerDist >= NKNK_NO_TARGET_DIST)
            mTargetAngle = mAimAngle;

        other = FindNearestShell();
        if (other) {
            dist = Vec3_Dist(&mPos, &other->mPos);
            mTargetAngle = Vec3_HorzAngle(&mPos, &other->mPos);
        } else {
            mTurning =
                AngleAwayFromWallOrCliff(mWithMeshClsn, mTargetAngle);
            if (!mTurning) {
                if (mTurnTimer != 0) {
                    mTurnTimer--;
                } else {
                    if (((unsigned)RandomIntInternal(&gActorRng.value) >> 16) & NKNK_RANDOM_BIT15)
                        mTargetAngle -=
                            ((unsigned)RandomIntInternal(&gActorRng.value) >> 16) & NKNK_TURN_RANDOM_MASK;
                    else
                        mTargetAngle +=
                            ((unsigned)RandomIntInternal(&gActorRng.value) >> 16) & NKNK_TURN_RANDOM_MASK;
                    mTurnTimer = NKNK_UPDATE_CHASE_SHELL_TURN_TIMER_FRAMES;
                }
            }
        }

        if (mPlayerDist > FX32_CONST(800) ||
            (other != 0 && GetSubtraction(mTargetAngle, (mPrevAngle.y + DEG(180))) < DEG(45))) {
            ApproachLinear(mPrevAngle.y, mTargetAngle, DEG(8.4375));
        } else {
            if (mModelIndex != 0)
                ApproachLinear(mPrevAngle.y, mAimAngle, DEG(8.4375));
            else
                ApproachLinear(mPrevAngle.y, (short)(mAimAngle + DEG(180)), DEG(8.4375));
        }
    }

    if (ApproachLinear(mHorzSpeed, FX32_CONST(20), FX32_ONE) == 0)
        return;
    if (dist >= FX32_CONST(200))
        return;
    if (GetSubtraction(mTargetAngle, mPrevAngle.y) >= DEG(16.875))
        return;

    mPrevAngle.y = mTargetAngle;
    mState = NOSHELL_STATE_DIVE;
    mHorzSpeed += mHorzSpeed / NKNK_DIVE_BOOST_DIV;
    mSpeed.y = dist / NKNK_VERT_SPEED_DIVISOR;
    SetAnimByIndex(ANIM_DIVE_ST);
    mTimer = NKNK_UPDATE_CHASE_SHELL_TIMER_FRAMES;
}

void daNknk_c::UpdateDive() {
    dActor_c *found = 0;
    int match = 0;
    if (mState == NOSHELL_STATE_DIVE) {
        if (mdCc_c.otherOwner != 0) {
            found = dActor_c::FindWithID(mdCc_c.otherOwner);
            if (found != 0) {
                int t = found->actorID;
                t = (t == 0x11d); /* SHELL */
                if (t != 0)
                    match = 1;
            }
        }
    }
    if (match != 0) {
        mKoopaVariant = KOOPA_VARIANT_SHELL;
        mState = NOSHELL_STATE_WAIT;
        mHorzSpeed = mHorzSpeed / 2;
        found->MarkForDestruction();
        return;
    }
    if (mHorzSpeed != 0) {
        SlideToStop(NKNK_DIVE_SLIDE_DECEL);
        return;
    }

    {
        if (mTimer != 0) {
            mTimer--;
            if (mTimer != 0)
                return;
            SetAnimByIndex(ANIM_DIVE_ED);
            return;
        }
    }

    if (mAnmModel.WillHitFrame(NKNK_LANDING_DUST_FRAME) != 0)
        SpawnLandingDust();
    if (mAnmModel.Finished() == 0)
        return;
    if (mModelIndex != 0) {
        mState = NOSHELL_STATE_WALK;
        SetAnimByIndex(ANIM_WALK_ST);
        return;
    }
    mState = NOSHELL_STATE_CHASE_SHELL;
    SetAnimByIndex(ANIM_RUN);
}

void daNknk_c::UpdateWalkNoShell() {
    int dist = NKNK_DIST_NONE;
    dActor_c *other;

    if (mAnmModel.Finished())
        SetAnimByIndex(ANIM_WALK);

    if (mTurning) {
        mTurning = (ApproachLinear(mPrevAngle.y, mTargetAngle, DEG(2.8125)) ^ 1) != 0;
    } else {
        if (mPlayerDist >= NKNK_NO_TARGET_DIST)
            mTargetAngle = mAimAngle;
        other = FindNearestShell();
        if (other) {
            dist = Vec3_Dist(&mPos, &other->mPos);
            if (dist < FX32_CONST(200))
                mTargetAngle = Vec3_HorzAngle(&mPos, &other->mPos);
        }
        mTurning = AngleAwayFromWallOrCliff(mWithMeshClsn, mTargetAngle);
        ApproachLinear(mPrevAngle.y, mTargetAngle, DEG(2.8125));
    }

    if (dist < FX32_CONST(200.0) && GetSubtraction(mTargetAngle, mPrevAngle.y) < DEG(16.875)) {
        mPrevAngle.y = mTargetAngle;
        mState = NOSHELL_STATE_DIVE;
        mHorzSpeed = FX32_CONST(24);
        mSpeed.y = dist / NKNK_VERT_SPEED_DIVISOR;
        SetAnimByIndex(ANIM_DIVE_ST);
        mTimer = NKNK_UPDATE_WALK_NO_SHELL_TIMER_FRAMES;
        return;
    }

    if (mKoopaVariant == KOOPA_VARIANT_SMALL)
        ApproachLinear(mHorzSpeed, FX32_CONST(2), NKNK_WALK_ACCEL);
    else
        ApproachLinear(mHorzSpeed, FX32_CONST(3), NKNK_WALK_ACCEL);

    TryStartRun();
}

void daNknk_c::UpdateModelMatrixAndShadow() {
    Vector3 v;
    Vec3_Asr(&v, &mPos, NKNK_POS_SHIFT);
    MtxStack::transS(v.x, v.y, v.z);
    MtxStack::YrotM(mAngle.y);
    mAnmModel.mat4x3 = gScratchMtx;
    /* No drop shadow while in Yoshi's mouth. */
    int inMouth = (mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
    if (inMouth != 0)
        return;
    DropShadowRadHeight(mShadowModel, mAnmModel.mat4x3, FX32_CONST(80), FX32_CONST(80), NKNK_SHADOW_ALPHA);
}

void daNknk_c::UpdateClosestPlayer(int lim) {
    mClosestPlayer = ClosestPlayer();

    if (mClosestPlayer == 0 || Vec3_Dist(&mPos, &mHomePos) > lim) {
        mAimAngle = Vec3_HorzAngle(&mPos, &mHomePos);
        mPlayerDist = NKNK_NO_TARGET_DIST;
    } else {
        Vector3 v;
        int *src = &mClosestPlayer->mPos.x;
        v.x = src[0];
        v.y = src[1];
        v.z = src[2];
        if (Vec3_Dist(&mHomePos, &v) > lim) {
            mPlayerDist = FX32_CONST(20000);
            return;
        }
        mPlayerDist = Vec3_Dist(&mPos, &v);
        mAimAngle = Vec3_HorzAngle(&mPos, &v);
    }
}

void daNknk_c::UpdateWalkStart() {
    if (mKoopaVariant == KOOPA_VARIANT_SMALL) {
        ApproachLinear(mHorzSpeed, FX32_CONST(2), NKNK_WALK_ACCEL);
    } else {
        ApproachLinear(mHorzSpeed, FX32_CONST(3), NKNK_WALK_ACCEL);
    }
    if (mAnmModel.Finished() == 0)
        return;
    mWalkState++;
    mTimer = (u16)(((unsigned int)RandomIntInternal(&gActorRng.value) >> 0x10) % NKNK_WAIT_RAND_RANGE + NKNK_WAIT_MIN_FRAMES);
    SetAnimByIndex(ANIM_WALK);
}

void daNknk_c::UpdateWalk() {
    if (mTimer != 0) {
        mTimer--;
        return;
    }
    if (mAnmModel.WillHitFrame((unsigned short)(mAnmModel.GetFrameCount() - 1)) == 0)
        return;
    mWalkState++;
    SetAnimByIndex(ANIM_WALK_ED);
}

void daNknk_c::UpdateWalkEnd() {
    ApproachLinear(mHorzSpeed, 0, FX32_ONE);
    int done = mAnmModel.Finished();
    if (!done) return;
    mState = SHELL_STATE_WAIT;
    SetAnimByIndex(ANIM_WAIT1);
}

void daNknk_c::TryStartRun() {
    daPly_c *o = mClosestPlayer;
    int d = mPlayerDist;
    if (o != 0)
        d = Vec3_Dist(&mPos, &o->mPos);
    if (d >= FX32_CONST(300))
        return;
    int s = GetSubtraction(mAimAngle, mPrevAngle.y);
    if (s >= FX32_CONST(3))
        return;
    if (mKoopaVariant == KOOPA_VARIANT_NO_SHELL)
        mState = SHELL_STATE_WAIT;
    else
        mState = SHELL_STATE_RUN;
    SetAnimByIndex(ANIM_RUN);
}

void daNknk_c::SlideToStop(int a1) {
    int r = mWithMeshClsn.IsOnGround();
    if (r == 0) return;
    ApproachLinear(mHorzSpeed, 0, a1);
    int x = mPos.x;
    int y = mPos.y;
    int z = mPos.z;
    Particle::RunningSlidingDustAt(x, y, z);
}

void daNknk_c::HandleCollision() {
    dActor_c *found;
    int turnAround;
    s32 flags;
    u32 id;

    id = mdCc_c.otherOwner;
    if (id == 0)
        return;
    found = dActor_c::FindWithID(id);
    if (found == 0)
        return;

    flags = mdCc_c.hitFlags;
    turnAround = 0;

    if (flags & DCC_MEGA_CHARACTER) {
        Vector3_16 v;
        v.x = -FX32_CONST(2);
        v.y = turnAround;
        v.z = turnAround;
        KillByInvincibleChar(v, *(daPly_c *)found, FX32_CONST(70));
        return;
    }
    if (flags & NKNK_HIT_MASK) {
        if (mKoopaVariant == KOOPA_VARIANT_SHELL) {
            DropShell();
            return;
        }
        mDeathState = ENEMY_DEATH_DIVE;
        KillByAttack(found, (dBgCh_Actr *)turnAround);
        return;
    }
    if (flags & DCC_EXPLOSION) {
        mDeathState = ENEMY_DEATH_EXPLOSION;
        turnAround = 1;
    } else if (flags & NKNK_HIT_MASK_2) {
        if (mKoopaVariant == KOOPA_VARIANT_SHELL) {
            DropShell();
            if (flags & (DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK))
                mPrevAngle.y = found->mAngle.y;
        } else {
            if (flags & (DCC_PUNCH | DCC_FIRE))
                mDeathState = ENEMY_DEATH_PUNCH;
            else if (flags & NKNK_HIT_MASK_3)
                mDeathState = ENEMY_DEATH_DIVE;
            else if (flags & (DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK))
                mDeathState = ENEMY_DEATH_KICK;
            else if (flags & DCC_EXPLOSION)
                mDeathState = ENEMY_DEATH_EXPLOSION;
            else {
                mDeathState = ENEMY_DEATH_STOMP;
                PlayBank3SoundAt(NCS_SE_SCT_NOK_DOWN, &mCamSpacePos);
                mScale.x = FX32_ONE;
                mScale.y = FX32_ONE;
                mScale.z = FX32_ONE;
            }
            KillByAttack(found, 0);
            return;
        }
    } else {
        daPly_c *player = (daPly_c *)found;
        Vector3 plPos; /* copied below and never read; the copy is in the ROM */
        Vector3 hurtFrom;
        int isPlayer;
        isPlayer = (player->actorID == ACTOR_PLAYER /* PLAYER */) ? 1 : turnAround;
        if (isPlayer != 0) {
            if (player->mIsMetal != 0) {
                if (mKoopaVariant == KOOPA_VARIANT_SHELL) {
                    DropShell();
                } else {
                    mDeathState = ENEMY_DEATH_EXPLOSION;
                    KillByAttack(found, 0);
                    return;
                }
            } else {
                {
                    Vector3 *s = &player->mPos;
                    plPos = *s;
                }
                if (player->IsOnShell()) {
                    mDeathState = ENEMY_DEATH_DIVE;
                    turnAround = 1;
                } else if (JumpedOnByPlayer(mdCc_c, *player)) {
                    if (mKoopaVariant == KOOPA_VARIANT_SHELL) {
                        DropShell();
                    } else {
                        mDeathState = ENEMY_DEATH_STOMP;
                        KillByAttack(found, 0);
                        mScale.x = FX32_ONE;
                        mScale.y = FX32_ONE;
                        mScale.z = FX32_ONE;
                        PlayBank3SoundAt(NCS_SE_SCT_NOK_DOWN, &mCamSpacePos);
                    }
                    ((daPly_c *)found)->Bounce(FX32_CONST(40));
                    return;
                } else if (player->mIsVanish == 0 && (mdCc_c.hitFlags & DCC_PLAYER) != 0 &&
                           mState != 0) {
                    s32 pw;
                    hurtFrom = mPos;
                    pw = mHorzSpeed;
                    if (pw < FX32_CONST(15))
                        pw = FX32_CONST(15);
                    player->Hurt(hurtFrom, 0, pw, 1, 0, 1);
                    BounceOffHurtPlayer();
                    if (mKoopaVariant == KOOPA_VARIANT_SMALL) {
                        PoofDust();
                        SpawnBlueCoin();
                        KillAndTrackInDeathTable();
                    }
                }
            }
        }
    }

    KillByAttack(found, &mWithMeshClsn);
    if (turnAround)
        mAngle.y = (u16)(mPrevAngle.y + DEG(180));
}

void daNknk_c::DropShell() {
    PlayBank3SoundAt(NCS_SE_SCT_NOK_CRY, &mCamSpacePos);
    mKoopaVariant = KOOPA_VARIANT_NO_SHELL;
    mState = NOSHELL_STATE_SHELL_LOST;
    mHorzSpeed = FX32_CONST(20);
    SetAnimByIndex(ANIM_DIVE);
    {
        Vector3 v;
        int z = mPos.z;
        int y = mPos.y + FX32_CONST(60);
        v.x = mPos.x;
        v.y = y;
        v.z = z;
        dActor_c::Spawn(ACTOR_SHELL /* SHELL */, mModelIndex, v, 0, mAreaId, -1);
    }
    mInvincibleTimer = NKNK_DROP_SHELL_INVINCIBLE_TIMER_FRAMES;
    PlayBank3SoundAt(NCS_SE_SCT_BIGJUMP, &mCamSpacePos);
}

dActor_c *daNknk_c::FindNearestShell() {
    dActor_c *found = 0;
    dActor_c *best = 0;
    fx32 bestDist = NKNK_FAR_DIST;
    while (1) {
        found = dActor_c::FindWithActorID(ACTOR_SHELL /* SHELL */, found);
        if (!found) break;
        fx32 d = Vec3_Dist(&mPos, &found->mPos);
        if (d < bestDist) {
            bestDist = d;
            best = found;
        }
    }
    return best;
}

int daNknk_c::DistToClosestPlayer() {
    daPly_c *target = mClosestPlayer;
    if (!target) return NKNK_NO_TARGET_DIST;
    return Vec3_Dist(&mPos, &target->mPos);
}

void daNknk_c::BounceOffHurtPlayer() {
    mState = 0;
    mSpeed.y = FX32_CONST(20);
    mHorzSpeed = 0;
}

void daNknk_c::UpdateStateWithShell() {
    switch (mState) {
    case SHELL_STATE_WAIT_UNTIL_GROUNDED:
        WaitUntilGrounded();
        break;
    case SHELL_STATE_WAIT:
        UpdateWait();
        break;
    case SHELL_STATE_WALK:
        UpdateWalkWithShell();
        break;
    case SHELL_STATE_RUN:
        UpdateRun();
        break;
    case SHELL_STATE_SHELL_SLIDE:
        UpdateShellSlide();
        break;
    }
}

void daNknk_c::UpdateStateNoShell() {
    switch (mState) {
    case NOSHELL_STATE_WAIT_UNTIL_GROUNDED:
        WaitUntilGrounded();
        break;
    case NOSHELL_STATE_CHASE_SHELL:
        UpdateChaseShell();
        break;
    case NOSHELL_STATE_DIVE:
        UpdateDive();
        break;
    case NOSHELL_STATE_SHELL_LOST:
        UpdateDive();
        break;
    case NOSHELL_STATE_WAIT:
        UpdateWait();
        break;
    case NOSHELL_STATE_WALK:
        UpdateWalkNoShell();
        break;
    }
}

void daNknk_c::SpawnBlueCoin() {
    int x = mPos.x;
    int z = mPos.z;
    int y = mPos.y + FX32_CONST(120);
    Vector3 pos;
    pos.x = x;
    pos.y = y;
    pos.z = z;
    dActor_c::Spawn(ACTOR_BLUE_COIN, NKNK_BLUE_COIN_PARAM, pos, 0, mAreaId, -1);
}

/* idx indexes sNknkAnimFiles, whose nine handles are, in order:
 * 0 WALK_ST, 1 WALK, 2 WALK_ED, 3 RUN, 4 WAIT1, 5 WAIT2, 6 DIVE_ST,
 * 7 DIVE, 8 DIVE_ED. The state handlers above are named after the clip
 * each one plays. */
void daNknk_c::SetAnimByIndex(int idx) {
    mAnmModel.SetAnim((BCA_File *)sNknkAnimFiles[idx]->filePtr, sNknkAnimFlags[idx],
                      mAnimSpeed, 0);
    mAnimIndex = (u8)idx;
}

// 6f: keep constant live / flip coloring
void daNknk_c::SpawnFootstepDust(
    unsigned int a1, unsigned int a2, unsigned int a3,
    unsigned short a4) /* uxth vs a1-a3: ROM compares h<=a4 after a halfword arg */
{
    unsigned int h = (unsigned int)(mAnmModel.currFrame << 4) >> 16;
    if ((h >= a1 && h <= a2) || (h >= a3 && h <= a4)) {
        Vector3 pos;
        int k, iscb, idx, uid, iscb2;
        short ang;
        Particle::System *ps;
        if (mFootstep != 0) return;
        mFootstep = 1;
        PlayBank3SoundAt(NCS_SE_SCT_LNK_WALK, &mCamSpacePos);
        if (mAnimIndex == 1) return;
        ang = (mAngle.y + DEG(90));
        pos.x = mPos.x;
        pos.y = mPos.y;
        pos.z = mPos.z;
        iscb = actorID == ACTOR_NOKONOKO;
        k = iscb ? NKNK_DUST_OFFSET_NOKONOKO : NKNK_DUST_OFFSET_SMALL;
        pos.y = pos.y + (k << 12);
        if (h <= a2) {
            idx = (unsigned short)ang >> 4;
            pos.x -= k * FX_SinIdx(idx);
            pos.z -= k * FX_CosIdx(idx);
        } else {
            idx = (unsigned short)ang >> 4;
            pos.x += k * FX_SinIdx(idx);
            pos.z += k * FX_CosIdx(idx);
        }
        uid = Particle::System::New(0, kPtclFootstepDust, pos.x, pos.y, pos.z, 0, 0);
        Particle::SetSelfDestructFlag(NKNK_DUST_SELF_DESTRUCT_FLAG);
        if (uid == 0) return;
        ps = Particle::System::FromUniqueID(uid);
        if (ps == 0) return;
        iscb2 = actorID == ACTOR_NOKONOKO;
        if (iscb2)
            ps->callbackScale = (short)FX_MUL(ps->callbackScale, FX32_CONST(0.5));
        else
            ps->callbackScale = (short)FX_MUL(ps->callbackScale, FX32_CONST(0.3125));
    } else {
        mFootstep = 0;
    }
}

void daNknk_c::SpawnLandingDust() {
    Vector3 pos;
    int t;
    u32 spawned;
    Particle::System *particle;

    if (mLandingDustTimer != 0) return;

    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;

    t = actorID;
    t = t == ACTOR_NOKONOKO;
    {
        int zArg = pos.z;
        if (t != 0) {
            pos.y = pos.y + FX32_CONST(15);
        } else {
            pos.y = pos.y + FX32_CONST(10);
        }

        spawned = Particle::System::New(0, kPtclLandingDust, pos.x, pos.y, zArg,
                                        (const Vector3_16f *)((void *)0),
                                        (dPa_c::level_c::callback_c *)((void *)0));
    }

    Particle::SetSelfDestructFlag(kPtclLandingDust);

    mLandingDustTimer = NKNK_SPAWN_LANDING_DUST_LANDING_DUST_TIMER_FRAMES;
    if (spawned == 0) return;

    particle = Particle::System::FromUniqueID(spawned);
    if (particle == 0) return;

    {
        int t2 = actorID;
        t2 = t2 == ACTOR_NOKONOKO;
        if (t2 != 0) {
            int v = particle->callbackScale;
            int r = FX_MUL(v, FX32_CONST(0.5));
            particle->callbackScale = (short)r;
        } else {
            int v = particle->callbackScale;
            int r = FX_MUL(v, FX32_CONST(0.3125));
            particle->callbackScale = (short)r;
        }
    }
}

/* Standing on a water floor: drop a coin and die. */
void daNknk_c::KillOnWaterFloor() {
    if (!mWithMeshClsn.IsOnGround()) return;
    dBgPi *floor = mWithMeshClsn.GetFloorResult();
    if (!SurfaceInfo_TestFlag0x20((int *)&floor->surface)) return;
    SpawnCoin();
    KillAndTrackInDeathTable();
}

/* Two model handles (param1 & 1 selects the variant through
 * sNknkModelFiles) and nine animation handles (the shared noko-noko
 * clip set indexed by sNknkAnimFiles). */
ModelFile gNokonokoModelFile(ASSET_NOKONOKO_BMD);
ModelFile gNokonokoRedModelFile(ASSET_NOKONOKO_RED_BMD);
AnimFile gNokonokoWalkStAnimationFile(ASSET_NOKONOKO_WALK_ST_BCA);
AnimFile gNokonokoWalkAnimationFile(ASSET_NOKONOKO_WALK_BCA);
AnimFile gNokonokoWalkEdAnimationFile(ASSET_NOKONOKO_WALK_ED_BCA);
AnimFile gNokonokoRunAnimationFile(ASSET_NOKONOKO_RUN_BCA);
AnimFile gNokonokoWait1AnimationFile(ASSET_NOKONOKO_WAIT1_BCA);
AnimFile gNokonokoWait2AnimationFile(ASSET_NOKONOKO_WAIT2_BCA);
AnimFile gNokonokoDiveStAnimationFile(ASSET_NOKONOKO_DIVE_ST_BCA);
AnimFile gNokonokoDiveAnimationFile(ASSET_NOKONOKO_DIVE_BCA);
AnimFile gNokonokoDiveEdAnimationFile(ASSET_NOKONOKO_DIVE_ED_BCA);

extern SharedFilePtr *const sNknkModelFiles[2] = {
    &gNokonokoModelFile,
    &gNokonokoRedModelFile,
};
extern SharedFilePtr *const sNknkShellModelFiles[2] = {
    &gShellGreenModelFile,
    &gShellRedModelFile,
};
extern AnimFile *const sNknkAnimFiles[9] = {
    &gNokonokoWalkStAnimationFile, &gNokonokoWalkAnimationFile,  &gNokonokoWalkEdAnimationFile,
    &gNokonokoRunAnimationFile,    &gNokonokoWait1AnimationFile, &gNokonokoWait2AnimationFile,
    &gNokonokoDiveStAnimationFile, &gNokonokoDiveAnimationFile,  &gNokonokoDiveEdAnimationFile,
};
extern const int sNknkAnimFlags[9] = {
    0x40000000, 0x00000000, 0x40000000, 0x00000000, 0x00000000,
    0x00000000, 0x40000000, 0x40000000, 0x40000000,
};
