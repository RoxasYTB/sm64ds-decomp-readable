//cpp
/* daYurei_Mucho_c -- Snufit, the masked Snifit that drifts around Hazy Maze
 * Cave and shoots at you (registry name YUREI_MUCHO, ov065).
 *
 * Class identity, layout evidence and the matching experiments behind the
 * spellings below are recorded in
 * notes/agents/handoffs/daYurei_Mucho_c-ov065.md.
 *
 * Remaining reconstruction under issue #2478:
 * - The V3A copy of a player's position in UpdateShoot: Vector3
 *   assignment scalarizes; UpdateChase's snapshot is a POD VecFx32
 *   copy-init.
 * - dExtAnmModel_c::SetAnim, dCcAc_c::Init, dBgCh_Actr::Init,
 *   DropShadowRadHeight, KillByInvincibleChar, SpawnCoins, daPly_c::Hurt
 *   and daPly_c::Bounce retain scalar ABI declarations. Native fixed-point
 *   call reconstruction remains separate work; the handoff records the
 *   measured Init alternatives. Hurt follows its current scalar definition.
 * - pad_3e2 is unobserved.
 */

#include "daYurei_Mucho_c.h"
#include "types.h"
#include "common.h"
#include "decl_common.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "math/Approach.h"
#include "SpawnInfo.h"
#include "LevelRng.h"
#include "math/CalcLib.h"

#include "math/MtxStack.h"
#include "sound_data.h"
#include "enemy_death_ids.h"

#define YUREI_MUCHO_SHADOW_ALPHA 15
#define YUREI_MUCHO_HIT_MASK (DCC_MEGA_CHARACTER | DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_YOSHI_TONGUE | DCC_FIRE | 0x30800)
#define YUREI_MUCHO_KILL_MODE 3 /* last argument of UpdateKillByInvincibleChar */
#define YUREI_MUCHO_TURN_DIVISOR 0xa /* ApproachAngle divisor of its yaw and of its pitch back to level */
#define YUREI_MUCHO_HEAD_BONE 4 /* animation transform whose matrix places the shot */
#define YUREI_MUCHO_WANDER_RANDOM_MASK 0x1f /* idle duration is 50 plus this much random */
#define YUREI_MUCHO_IDLE_BASE_FRAMES 50
#define YUREI_MUCHO_WANDER_MIN_FRAMES 20 /* wandering keeps at least this many frames once it turns toward home; the chase it starts also begins with this many */
#define YUREI_MUCHO_SHOT_FRAME 0xf /* attack-animation frame from which it may shoot */
#define YUREI_MUCHO_MAX_SHOTS 3 /* shots per attack */
#define YUREI_MUCHO_SHOT_GAP_FRAMES 4 /* frames between two shots */
#define YUREI_MUCHO_CHASE_FRAMES 50 /* chase duration after an attack that ended near the player */
#define YUREI_MUCHO_BUMPED_FRAMES 10 /* frames of the bumped hop */
#define YUREI_MUCHO_HURT_DAMAGE 2 /* Hurt's second argument when it touches a player */


/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_YOSHI_MOUTH_B 0x40000

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191
#define ACTOR_PROPELLER_HEYHO_FIRE 233

/* Kept for UpdateShoot's playerPos (measured r57): any Vector3 copy is
 * memberwise, and the ROM block-moves the player's position.
 * Kept: `playerPos = pl->mPos` gives UpdateShoot 0x220 (ROM 0x224);
 * a VecFx32 copy-init cannot feed the Vector3 target without a cast. */
struct V3A { int w[3]; };

/* Scalar ABI declarations retained by this TU. */

/* arm9 scalar ABI and unnamed helpers; see the remaining work above. */
extern void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *v);

/* Runtime asset handles, distinct from the NitroFS file IDs. */
enum daYurei_Mucho_c_AssetId {
    ASSET_YUREI_MUCHO_BMD = 0x042d,
    ASSET_YUREI_MUCHO_ATTACK_BCA = 0x042e,
    ASSET_YUREI_MUCHO_BALL_BMD = 0x042f,
    ASSET_YUREI_MUCHO_WAIT_BCA = 0x0430
};

/* This TU's four file handles, in the order the retail initializer
 * builds them. d_a_propeller_heyho_fire.cpp also loads the
 * shot model through an extern, so that handle keeps its address name. */
ModelFile gYureiMuchoBallModelFile(ASSET_YUREI_MUCHO_BALL_BMD);
ModelFile gYureiMuchoModelFile(ASSET_YUREI_MUCHO_BMD);
AnimFile gYureiMuchoWaitAnimFile(ASSET_YUREI_MUCHO_WAIT_BCA);
AnimFile gYureiMuchoAttackAnimFile(ASSET_YUREI_MUCHO_ATTACK_BCA);

/* The four State records, defined at the end of this file. */
extern daYurei_Mucho_c::State sYureiMuchoIdleState;
extern daYurei_Mucho_c::State sYureiMuchoChaseState;
extern daYurei_Mucho_c::State sShootState;
extern daYurei_Mucho_c::State sBumpedState;

/* -------------------------------------------------------------------------- */
/* The registry factory behind the YUREI_MUCHO / SNUFIT profile. `return new
   daYurei_Mucho_c()` MATCHES (size 0x50); the synthesized ctor stores
   `_ZTV15daYurei_Mucho_c + 2`. classInit is a reconstructed source-style
   name, not a preserved identifier. */
daYurei_Mucho_c *daYurei_Mucho_c_classInit(void) {
    return new daYurei_Mucho_c();
}

/* -------------------------------------------------------------------------- */
/* dActor_c vtable slot 18. */
s32 daYurei_Mucho_c::OnYoshiTryEat()
{
    return YOSHI_EAT_SWALLOW;
}

/* -------------------------------------------------------------------------- */
/* The `R6Player` reference spelling in the mangled name is a coined guess: a
 * reference and a pointer generate identical ARM for this body, so the bytes
 * cannot distinguish them. */
void daYurei_Mucho_c::OnTurnIntoEgg(daPly_c &player) {
    GivePlayerCoins(player, (mExtraCoinCount + 1), 0);
    KillAndTrackInDeathTable();
}

/* -------------------------------------------------------------------------- */
/* dActor_c vtable slot 29. */
s32 daYurei_Mucho_c::OnAimedAtWithEgg()
{
    return 0;
}

/* -------------------------------------------------------------------------- */
/* Both Init methods are declared. The current dCcAc_c fixed-point aggregate
   arguments add 16 bytes here; dBgCh_Actr's scalar declaration emits a name
   absent from symbols.txt. Retain these ABI calls pending interface repair. */
int daYurei_Mucho_c::InitResources()
{
    mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gYureiMuchoModelFile), 1, -1);
    dExtSimpleModel_c::LoadFile(gYureiMuchoBallModelFile);
    mShadowModel.InitCylinder();
    dExtFrameCtrl_c::LoadFile(gYureiMuchoWaitAnimFile);
    dExtFrameCtrl_c::LoadFile(gYureiMuchoAttackAnimFile);
    mTerminalVelocity = -FX32_CONST(30);
    mdCcAc_c.Init(this, FX32_CONST(56), FX32_CONST(126), DCC_ENEMY, YUREI_MUCHO_HIT_MASK);
    mAngle.y = mPrevAngle.y;
    mWithMeshClsn.Init(this, FX32_CONST(70), 0, 0, 0);
    mCoinType = ENEMY_COIN_PLAIN;
    mExtraCoinCount = 1;
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mAnmModel.speed = FX32_ONE;
    ChangeState(&sYureiMuchoIdleState);
    return 1;
}

/* -------------------------------------------------------------------------- */
/* dActor_c vtable slot 6. */
int daYurei_Mucho_c::Behavior()
{
    if (UpdateYoshiEat(mWithMeshClsn) != 0) {
        mdCcAc_c.Clear();
        if (mEatenByYoshi != 0) {
            if (mSpitOutTimer == 0) {
                mdCcAc_c.Update();
            }
        }
        UpdateModelTransform();
        mHomePos.x = mPos.x;
        mHomePos.y = mPos.y;
        mHomePos.z = mPos.z;
        ChangeState(&sYureiMuchoIdleState);
        return 1;
    }
    if (UpdateKillByInvincibleChar(mWithMeshClsn, mAnmModel, YUREI_MUCHO_KILL_MODE) != 0) {
        return 1;
    }
    if (mDeathState != ENEMY_DEATH_NONE) {
        ApproachAngle(&mAngle.x, -DEG(90), YUREI_MUCHO_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));
        UpdateDeath(mWithMeshClsn);
        UpdateModelTransform();
        return 1;
    }
    DecIfAbove0_Short(&mStateTimer);
    {
        State *q = mCurrentState;
        if (q->mMain != 0) {
            (this->*(q->mMain))();
        }
    }
    {
        /* Gravity, clamped at terminal velocity. mSpeed.z is read and written
           back unchanged -- the ROM really does reload and restore it here. */
        int fallSpeed = mSpeed.y + mVertAccel;
        int clamped = mTerminalVelocity;
        if (fallSpeed >= clamped) {
            clamped = fallSpeed;
        }
        int keep = mSpeed.z;
        mSpeed.y = clamped;
        mSpeed.z = keep;
    }
    if (mCurrentState != &sShootState) {
        int ang;
        fx16 sine;
        int result;
        mBobAngle += DEG(2.8125);
        ang = mBobAngle;
        /* The shift must be LOGICAL so the angle wraps -- writing it on the
           signed s16 would read the wrong table entry for negative angles. */
        sine = FX_SinIdx((unsigned short)(short)ang >> 4);
        result = FX_MUL(sine, FX32_CONST(70));
        ApproachLinear(mPos.y, mHomePos.y + (result + FX32_CONST(180)), FX32_CONST(3));
    }
    UpdatePosWithOnlySpeed(&mdCcAc_c);
    UpdateWMClsn(mWithMeshClsn, 0);
    UpdateModelTransform();
    if (mCurrentState != &sBumpedState) {
        mAngle.x = mPrevAngle.x;
        mAngle.y = mPrevAngle.y;
        mAngle.z = mPrevAngle.z;
        HandleCollision();
    }
    mdCcAc_c.Clear();
    {
        daPly_c *p = ClosestPlayer();
        if (p != 0 && p->mIsVanish == 0) {
            mdCcAc_c.Update();
        }
    }
    mAnmModel.Advance();
    return 1;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

/* -------------------------------------------------------------------------- */
/* dActor_c vtable slot 9. */
int daYurei_Mucho_c::Render()
{
    if (IsInYoshiMouth(this))
        return 1;
    mAnmModel.Render(0);
    return 1;
}

/* -------------------------------------------------------------------------- */
/* fBase_c slot 12. Empty in the ROM: four bytes, `bx lr`. */
void daYurei_Mucho_c::OnPendingDestroy()
{
}

/* -------------------------------------------------------------------------- */
/* dActor_c vtable slot 3. Releases the four files InitResources claimed.
 *
 * The body does not read the incoming object pointer or access instance
 * fields. Spelling it as the class method preserves the ROM bytes. */
int daYurei_Mucho_c::CleanupResources()
{
    gYureiMuchoBallModelFile.Release();
    gYureiMuchoModelFile.Release();
    gYureiMuchoWaitAnimFile.Release();
    gYureiMuchoAttackAnimFile.Release();
    return 1;
}

/* -------------------------------------------------------------------------- */
/* Rebuilds the model matrix from the actor's position and Z/X/Y angles, then
   drops the shadow. Called three times from Behavior. */
void daYurei_Mucho_c::UpdateModelTransform() {
    Vector3 v;

    Vec3_Asr(&v, &mPos, 3); /* matrix units are position >> 3 */
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);

    mAnmModel.mat4x3 = gScratchMtx;
    mShotPos.x = 0;
    mShotPos.y = 0;
    mShotPos.z = 0;
    gScratchMtx = mAnmModel.mat4x3;

    MTX_Concat43(&mAnmModel.data.transforms[YUREI_MUCHO_HEAD_BONE], &gScratchMtx, &gScratchMtx);

    mShotPos.x = gScratchMtx.t.x;
    mShotPos.y = gScratchMtx.t.y;
    mShotPos.z = gScratchMtx.t.z;
    mShotPos.x <<= 3;
    mShotPos.y <<= 3;
    mShotPos.y -= FX32_CONST(10);
    mShotPos.z <<= 3;

    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x >> 3, (mPos.y - FX32_CONST(24)) >> 3, mPos.z >> 3);

    mShadowMat = gScratchMtx;

    DropShadowRadHeight(mShadowModel, mShadowMat, FX32_CONST(100), FX32_CONST(600), YUREI_MUCHO_SHADOW_ALPHA);
}

/* -------------------------------------------------------------------------- */
/* The state setter. Stores the State into mCurrentState, RE-READS it -- the ROM
   really does reload the field it has just written -- null-tests the entry hook
   at +0x00 and calls it through the object. Called eight times inside this run.

   The pointer-to-member call is the ROM's own `ldr r2,[r3]; cmp r2,#0;
   ldr r1,[r3,#4]; add r0,r0,r1,asr #1; ands r1,r1,#1; ldrne r1,[r0];
   ldrne r1,[r1,r2]; ldreq r1,[r3]; blx r1` sequence, i.e. the Itanium
   {ptr_or_vtable_offset, adj*2|isVirtual} encoding. All eight records in
   ov065's .data carry adj word 0: non-virtual, no this-adjustment. */
int daYurei_Mucho_c::ChangeState(State *s) {
    mCurrentState = s;
    State *q = mCurrentState;
    if (q->mEnter == 0) {
        return 1;
    }
    return (this->*(q->mEnter))();
}

/* -------------------------------------------------------------------------- */
int daYurei_Mucho_c::EnterIdle() {
    mTargetAngle = (((u32)RandomIntInternal(&gActorRng.value) >> 8) << 0xc);
    mStateTimer = ((((u32)RandomIntInternal(&gActorRng.value) >> 8) & YUREI_MUCHO_WANDER_RANDOM_MASK) + YUREI_MUCHO_IDLE_BASE_FRAMES);
    mAnmModel.SetAnim((BCA_File *)gYureiMuchoWaitAnimFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

/* -------------------------------------------------------------------------- */
int daYurei_Mucho_c::UpdateIdle() {
    Vector3 in;
    Vector3 dp;
    daPly_c *pl;
    int *pos;

    in.x = 0;
    in.y = 0;
    in.z = 0;

    if (Vec3_Dist(&mPos, &mHomePos) > FX32_CONST(500) || mWithMeshClsn.IsOnWall() != 0) {
        mTargetAngle = Vec3_HorzAngle(&mPos, &mHomePos);
        if (mStateTimer < YUREI_MUCHO_WANDER_MIN_FRAMES)
            mStateTimer = YUREI_MUCHO_WANDER_MIN_FRAMES;
    }

    ApproachAngle(&mPrevAngle.y, mTargetAngle, YUREI_MUCHO_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));
    ApproachAngle(&mPrevAngle.x, 0, 1, DEG(7.03125), DEG(7.03125));

    in.z = FX32_CONST(10);
    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    MTX_MultVec43(&in, &gScratchMtx, &mSpeed);

    if (mStateTimer == 0) {
        ChangeState(&sYureiMuchoIdleState);
        return 1;
    }

    pl = ClosestNonVanishPlayer();
    if (pl != 0) {
        pos = &pl->mPos.x;
        dp.x = pos[0];
        dp.y = pos[1];
        dp.z = pos[2];

        if (Vec3_Dist(&mPos, &dp) < FX32_CONST(1000)) {
            mStateTimer = YUREI_MUCHO_WANDER_MIN_FRAMES;
            ChangeState(&sYureiMuchoChaseState);
        }
    }

    return 1;
}

/* -------------------------------------------------------------------------- */
int daYurei_Mucho_c::EnterChase() {
    mSpeed.x = 0;
    mSpeed.y = 0;
    mSpeed.z = 0;
    return 1;
}

/* -------------------------------------------------------------------------- */
int daYurei_Mucho_c::UpdateChase() {
    short pitch = 0;
    daPly_c *p = ClosestNonVanishPlayer();
    if (p != 0) {
        /* POD: the ROM copy-inits with ldm/stm; a Vector3 copy is memberwise.
           `Vector3 playerPos = p->mPos;` gives 0x150 (ROM 0x154); passing the
           Vector3 copy b to Vec3_Dist instead of playerPos gives 0x14c. */
        VecFx32 playerPos = p->mPos;
        Vector3 v;
        Vector3 a;
        a.x = playerPos.x;
        a.y = playerPos.y;
        a.z = playerPos.z;
        mTargetAngle = Vec3_HorzAngle(&mPos, &a);
        Vector3 b;
        b.x = playerPos.x;
        b.y = playerPos.y;
        b.z = playerPos.z;
        pitch = Vec3_VertAngle(&mPos, &b);
        if (Vec3_Dist(&mPos, &playerPos) >= FX32_CONST(500)) {
            mSpeed.x = 0;
            mSpeed.y = 0;
            mSpeed.z = 0;
        } else {
            v.z = 0;
            v.z = -FX32_ONE;
            v.x = 0;
            v.y = 0;
            Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
            MTX_MultVec43(&v, &gScratchMtx, &mSpeed);
        }
    } else {
        mStateTimer = pitch;
    }
    ApproachAngle(&mPrevAngle.y, mTargetAngle, 1, DEG(7.03125), DEG(7.03125));
    ApproachAngle(&mPrevAngle.x, pitch, 1, DEG(7.03125), DEG(7.03125));
    if (mStateTimer == 0)
        ChangeState(&sShootState);
    return 1;
}

/* -------------------------------------------------------------------------- */
short daYurei_Mucho_c::EnterShoot() {
    mShotCount = 0;
    mAnmModel.SetAnim((BCA_File *)gYureiMuchoAttackAnimFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mStateTimer = 0;
    return 1;
}

/* -------------------------------------------------------------------------- */
int daYurei_Mucho_c::UpdateShoot() {
    Vector3 playerPos, shotSpeed, shotVel, shotPos, target;
    daPly_c *pl = ClosestNonVanishPlayer();
    if (pl != 0) {
        *(V3A *)(&playerPos) = *(V3A *)(&pl->mPos.x);
        target = playerPos;
        mTargetAngle = Vec3_HorzAngle(&mPos, &target);
        ApproachAngle(&mPrevAngle.y, mTargetAngle, 1, DEG(7.03125), DEG(7.03125));

        if ((((u32)mAnmModel.currFrame << 4) >> 16) >= YUREI_MUCHO_SHOT_FRAME && mStateTimer == 0 && mShotCount < YUREI_MUCHO_MAX_SHOTS) {
            void *spawned = dActor_c::Spawn(ACTOR_PROPELLER_HEYHO_FIRE, 1, mShotPos, 0, mAreaId, -1);
            if (spawned != 0) {
                dActor_c *shot = (dActor_c *)spawned;
                PlayBank3SoundAtPosition(NCS_SE_SCT_MCH_SHOT, &mCamSpacePos);
                shotSpeed.x = 0;
                shotSpeed.y = 0;
                shotSpeed.z = FX32_CONST(30);
                shotVel.x = 0;
                shotVel.y = 0;
                shotVel.z = 0;
                Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
                Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngle.x);
                MTX_MultVec43(&shotSpeed, &gScratchMtx, &shotVel);
                shot->mSpeed.x = shotVel.x;
                shot->mSpeed.y = shotVel.y;
                shot->mSpeed.z = shotVel.z;
                mShotCount += 1;
                mStateTimer = YUREI_MUCHO_SHOT_GAP_FRAMES;
            }
        }
    }

    if (mAnmModel.Finished() != 0) {
        if (pl != 0) {
            Vector3 *dsrc = &pl->mPos;
            shotPos.x = dsrc->x;
            shotPos.y = dsrc->y;
            shotPos.z = dsrc->z;
            if (Vec3_Dist(&mPos, &shotPos) > FX32_CONST(1000)) {
                mStateTimer = 0;
                ChangeState(&sYureiMuchoIdleState);
            } else {
                mStateTimer = YUREI_MUCHO_CHASE_FRAMES;
                mAnmModel.SetAnim((BCA_File *)gYureiMuchoWaitAnimFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
                ChangeState(&sYureiMuchoChaseState);
            }
        } else {
            mStateTimer = 0;
            ChangeState(&sYureiMuchoIdleState);
        }
    }
    return 1;
}

/* -------------------------------------------------------------------------- */
int daYurei_Mucho_c::EnterBumped() {
    mSpeed.x = 0;
    mSpeed.y = 0;
    mSpeed.z = 0;
    mSpeed.y = FX32_CONST(50);
    mVertAccel = -FX32_CONST(5);
    mStateTimer = YUREI_MUCHO_BUMPED_FRAMES;
    mFlags = 0;
    return 1;
}

/* -------------------------------------------------------------------------- */
int daYurei_Mucho_c::UpdateBumped() {
    ApproachAngle(&mAngle.x, -DEG(90), YUREI_MUCHO_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));
    ApproachLinear(mAngle.x, -DEG(90), DEG(2.8125));
    if (mStateTimer == 0)
        KillWithCoins();
    return 1;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

/* -------------------------------------------------------------------------- */
/* The collision response, called once from Behavior. */
void daYurei_Mucho_c::HandleCollision() {
    Vector3_16 v;
    Vector3 hv;
    daPly_c *p;
    int flags;
    unsigned int id;

    id = mdCcAc_c.otherOwner;
    if (id == 0) return;
    p = (daPly_c *)dActor_c::FindWithID(id);
    if (p == 0) return;
    flags = mdCcAc_c.hitFlags;

    if (flags & DCC_FIRE) {
        mDeathState = ENEMY_DEATH_FIRE;
        KillByAttack(p, 0);
        PlayBank3SoundAtPosition(NCS_SE_SCT_HNA_DOWN, &mCamSpacePos);
        return;
    }
    if (flags & (DCC_DIVE | DCC_EGG)) {
        mDeathState = ENEMY_DEATH_PUNCH;
        KillByAttack(p, 0);
        PlayBank3SoundAtPosition(NCS_SE_SCT_HNA_DOWN, &mCamSpacePos);
        return;
    }
    if (flags & (DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_EXPLOSION)) {
        mDeathState = ENEMY_DEATH_KICK;
        KillByAttack(p, 0);
        PlayBank3SoundAtPosition(NCS_SE_SCT_HNA_DOWN, &mCamSpacePos);
        return;
    }
    if (BumpedUnderneathByPlayer(*p) == 1) {
        PlayBank3SoundAtPosition(NCS_SE_SCT_HNA_DOWN, &mCamSpacePos);
        ChangeState(&sBumpedState);
        return;
    }
    if (flags & DCC_MEGA_CHARACTER) {
        v.x = -FX32_CONST(2);
        v.y = 0;
        v.z = 0;
        KillByInvincibleChar(v, *p, 0);
        PlayBank3SoundAtPosition(NCS_SE_SCT_HNA_DOWN, &mCamSpacePos);
        return;
    }
    if (flags & DCC_PUNCH) {
        mDeathState = ENEMY_DEATH_PUNCH;
        KillByAttack(p, 0);
        PlayBank3SoundAtPosition(NCS_SE_SCT_HNA_DOWN, &mCamSpacePos);
        return;
    }
    if (flags & DCC_GROUND_POUND) {
        mDeathState = ENEMY_DEATH_STOMP;
        KillByAttack(p, 0);
        PlayBank3SoundAtPosition(NCS_SE_SCT_HNA_DOWN, &mCamSpacePos);
        return;
    }
    {
        if (!IsPlayerActor(p))
            return;
    }
    if (p->mIsMetal == 1 || p->IsOnShell() == 1) {
        KillWithCoins();
        return;
    }
    if (JumpedOnByPlayer(mdCcAc_c, *p)) {
        p->Bounce(FX32_CONST(40));
        mDeathState = ENEMY_DEATH_STOMP;
        KillByAttack(p, 0);
        PlayBank3SoundAtPosition(NCS_SE_SCT_HNA_DOWN, &mCamSpacePos);
        return;
    }
    hv.x = mPos.x;
    hv.y = mPos.y;
    hv.z = mPos.z;
    p->Hurt(hv, YUREI_MUCHO_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
}

/* -------------------------------------------------------------------------- */
/* The death helper: poof, drop the coins, unregister. */
void daYurei_Mucho_c::KillWithCoins() {
    Vector3 v;
    SmallPoofDust();
    v.x = mPos.x;
    v.y = mPos.y;
    v.z = mPos.z;
    SpawnCoins(v, mExtraCoinCount + 1, FX32_CONST(10), 0);
    KillAndTrackInDeathTable();
    PlayBank3SoundAtPosition(NCS_SE_SCT_HNA_DOWN, &mCamSpacePos);
}

/* -------------------------------------------------------------------------- */
/* No separate body lives here. The inline virtual destructor in the directly
 * included class header makes mwccarm emit retail's D1 then D0 pair without
 * the otherwise homeless D2 variant an out-of-line definition produces.
 *
 * D1 stores the vptr, then destroys the dExtShadowModel_c at 0x364, the dExtAnmModel_c at
 * 0x300, the dBgCh_Actr at 0x144 and the dCcAc_c at 0x110 in reverse
 * declaration order, and tails into ov002 _ZN12dEnemyBase_cD2Ev. D0 repeats
 * that body verbatim -- it does NOT call D1 -- and then hands the object back
 * to the game heap. All of that is a consequence of the class declaration;
 * none of it is written out. */

/* The four {enter, main} State records, in the order the retail initializer
 * fills them. EnterShoot returns short, so its pointer is cast to
 * the record's int-returning type. */
typedef int (daYurei_Mucho_c::*YureiMuchoStateFn)();

daYurei_Mucho_c::State sYureiMuchoIdleState = {&daYurei_Mucho_c::EnterIdle,
                                              &daYurei_Mucho_c::UpdateIdle};
daYurei_Mucho_c::State sYureiMuchoChaseState = {&daYurei_Mucho_c::EnterChase,
                                              &daYurei_Mucho_c::UpdateChase};
daYurei_Mucho_c::State sShootState = {(YureiMuchoStateFn)&daYurei_Mucho_c::EnterShoot,
                                              &daYurei_Mucho_c::UpdateShoot};
daYurei_Mucho_c::State sBumpedState = {&daYurei_Mucho_c::EnterBumped,
                                              &daYurei_Mucho_c::UpdateBumped};

/* The actor profile, in SpawnInfo's layout (include/SpawnInfo.h). The
 * retail values are unchanged. */
SpawnInfo<daYurei_Mucho_c> g_profile_YUREI_MUCHO = {
    daYurei_Mucho_c_classInit, /* classInit */
    0x00ec,                    /* behaviorPriority */
    0x005b,                    /* renderPriority */
    0x10000003,                /* actorFlags */
    0x64000,                   /* clipOffsetY */
    0xc8000,                   /* clipRadius */
    0x01000000,                /* clipDistance */
    0x01000000                 /* farDistance */
};
