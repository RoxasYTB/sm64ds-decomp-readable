//cpp
/* Notes: the shared file handles and the four state records keep address
 * names; their definitions at the bottom are this file's static initializer.
 * actorID and mFlags are tested through an int. ExecutePerch keeps its base
 * pointer. mSpeed.z is reloaded because a named temporary moves a word.
 * EnterDrop's unused Vector3 temporary is built with Vector3's (x, y, z)
 * constructor; three field stores do not schedule the same.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daBasabasa_c_AssetId {
    ASSET_BASABASA_BMD = 0x0298,
    ASSET_BASABASA_FLY_BCA = 0x0299,
    ASSET_BASABASA_WAIT_BCA = 0x029a,
    ASSET_BASABASA_WAIT_BMD = 0x029b
};

#pragma defer_codegen off
#include "common.h"
#include "daBasabasa_c.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "LevelRng.h"
#include "sound_data.h"
#include "enemy_death_ids.h"

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_CLIP_RENDER 0x2
#define MFLAG_OFF_SCREEN 0x8
#define MFLAG_YOSHI_MOUTH_B 0x40000


/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191

#define BASA_FLAGS_BASE 0x10000000 /* profile bit, consumer unrecovered */
#define BASA_MIN_FLY_TIME 20
#define BASA_PERCH_TIME 100
#define BASA_APPROACH_RATE 0xa
#define BASA_ANG_STEP_SHIFT 0xc /* a random 0..15 times 0x1000 */
#define BASA_FLY_TIME_MIN 50
#define BASA_TURN_STEP 0x500
#define BASA_LEVEL_PITCH 0x100
#define BASA_DROP_WAIT 100
#define BASA_DROP_TIME 25
#define BASA_DROP_TIME_HIGH 50 /* when mPos.y is exactly 2200.0 */
#define BASA_DROP_TIME_NEAR 20
#define BASA_POS_SHIFT 3
#define BASA_SHADOW_ALPHA 0xf
#define BASA_KILL_MODE 3 /* last argument of UpdateKillByInvincibleChar */
#define BASA_FLAP_FRAME_1 3
#define BASA_FLAP_FRAME_2 0xf
#define BASA_FLAP_FRAME_3 0x1b
#define BASA_HIT_FLAGS 0x7eff0

/* arm9 C helpers with no shared header. Vec3_Asr's definition takes a
 * file-local struct, so no shared spelling agrees with it yet. */

void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *pos);

extern AnimFile gBasabasaFlyAnimationFile;  /* flying animation */
extern ModelFile gBasabasaModelFile; /* flying model */
extern AnimFile gBasabasaWaitAnimationFile;  /* hanging animation */
extern ModelFile gBasabasaWaitModelFile; /* hanging model */

/* The four states, by the address of their .bss record. */
extern daBasabasa_c::State sBasabasaChaseState; /* chase */
extern daBasabasa_c::State sBasabasaReturnState; /* return */
extern daBasabasa_c::State sPerchState; /* perch */
extern daBasabasa_c::State sDropState; /* drop */

/* The compiler writes the whole body: the vtable store, the dExtShadowModel_c, both
 * dExtAnmModel_c, the dBgCh_Actr and the dCcAc_c in reverse declaration order,
 * then dEnemyBase_c::~dEnemyBase_c. */
daBasabasa_c::~daBasabasa_c() {}

/* Reacts to whatever the collision cylinder touched this frame. */
void daBasabasa_c::CheckTouch() {
    daPly_c *p;
    int flags;
    int isPlayer;

    if (mdCcAc_c.otherOwner == 0)
        return;
    p = (daPly_c *)dActor_c::FindWithID(mdCcAc_c.otherOwner);
    if (p == 0)
        return;
    flags = mdCcAc_c.hitFlags;
    if (flags & (DCC_DIVE | DCC_EGG)) {
        mIsFlying = 1;
        mAnmModel1.SetAnim((BCA_File *)gBasabasaFlyAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        mDeathState = ENEMY_DEATH_PUNCH;
        KillByAttack(p, 0);
        PlayBank3SoundAtPosition(NCS_SE_SCT_BAT_DOWN, &mCamSpacePos);
        return;
    }
    if (flags & DCC_MEGA_CHARACTER) {
        Vector3_16 v;
        v.x = DEG(-45);
        v.y = 0;
        v.z = 0;
        KillByInvincibleChar(v, *p, 0);
        PlayBank3SoundAtPosition(NCS_SE_SCT_BAT_DOWN, &mCamSpacePos);
        return;
    }
    if (flags & DCC_FIRE) {
        mDeathState = ENEMY_DEATH_FIRE;
        mIsFlying = 1;
        mAnmModel1.SetAnim((BCA_File *)gBasabasaFlyAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        KillByAttack(p, 0);
        PlayBank3SoundAtPosition(NCS_SE_SCT_BAT_DOWN, &mCamSpacePos);
        return;
    }
    if (flags & (DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_EXPLOSION)) {
        mIsFlying = 1;
        mAnmModel1.SetAnim((BCA_File *)gBasabasaFlyAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        mDeathState = ENEMY_DEATH_KICK;
        KillByAttack(p, 0);
        PlayBank3SoundAtPosition(NCS_SE_SCT_BAT_DOWN, &mCamSpacePos);
        return;
    }
    if (flags & DCC_PUNCH) {
        mIsFlying = 1;
        mAnmModel1.SetAnim((BCA_File *)gBasabasaFlyAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        mDeathState = ENEMY_DEATH_PUNCH;
        KillByAttack(p, 0);
        PlayBank3SoundAtPosition(NCS_SE_SCT_BAT_DOWN, &mCamSpacePos);
        return;
    }
    if (flags & DCC_GROUND_POUND) {
        mDeathState = ENEMY_DEATH_STOMP;
        KillByAttack(p, 0);
        PlayBank3SoundAtPosition(NCS_SE_SCT_BAT_DOWN, &mCamSpacePos);
        return;
    }

    /* Through an int: testing actorID in the `if` compiles differently. */
    isPlayer = (p->actorID == ACTOR_PLAYER);
    if (isPlayer == 0)
        return;

    if (BumpedUnderneathByPlayer(*p) == 1 || p->IsOnShell() == 1 || p->mIsMetal == 1) {
        Vector3 pos;
        SmallPoofDust();
        KillAndTrackInDeathTable();
        PlayBank3SoundAtPosition(NCS_SE_SCT_BAT_DOWN, &mCamSpacePos);
        pos.x = mPos.x;
        pos.y = mPos.y;
        pos.z = mPos.z;
        SpawnCoins(pos, mExtraCoinCount + 1, FX32_CONST(10), 0);
        return;
    }

    if (JumpedOnByPlayer(mdCcAc_c, *p) != 0) {
        p->Bounce(FX32_CONST(40));
        mDeathState = ENEMY_DEATH_STOMP;
        KillByAttack(p, 0);
        PlayBank3SoundAtPosition(NCS_SE_SCT_BAT_DOWN, &mCamSpacePos);
        return;
    }
    Vector3 pos;
    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    p->Hurt(pos, 1, FX32_CONST(12), 1, 0, 1);
    if (mCurrentState != &sBasabasaChaseState)
        return;
    mPerchTimer = 0;
    SetState(&sBasabasaReturnState);
}

int daBasabasa_c::ExecuteReturn() {
    Vector3 v;
    v.x = 0;
    v.y = 0;
    v.z = 0;
    int dist = Vec3_Dist(&mPos, &mHomePos);
    if (dist > FX32_CONST(500) || mWithMeshClsn.IsOnWall() != 0) {
        mTargetAngleY = Vec3_HorzAngle(&mPos, &mHomePos);
        /* The states read mStateTimer unsigned (ldrh). */
        if (mStateTimer < BASA_MIN_FLY_TIME)
            mStateTimer = BASA_MIN_FLY_TIME;
    }
    if (dist < FX32_CONST(500) && (mFlags & MFLAG_OFF_SCREEN)) {
        mPerchTimer++;
        if (mPerchTimer > BASA_PERCH_TIME) {
            mPerchTimer = 0;
            mFlags |= MFLAG_CLIP_BEHAVIOR;
            mPrevAngle.x = DEG(-180);
            mAngle.x = mPrevAngle.x;
            mPos.x = mHomePos.x;
            mPos.y = mHomePos.y;
            mPos.z = mHomePos.z;
            mSpeed.x = 0;
            mSpeed.y = 0;
            mSpeed.z = 0;
            SetState(&sPerchState);
            return 1;
        }
    }

    ApproachAngle(&mPrevAngle.x, 0, BASA_APPROACH_RATE, DEG(2.8125), DEG(1.40625));
    ApproachAngle(&mPrevAngle.y, mTargetAngleY, BASA_APPROACH_RATE, DEG(2.8125), DEG(1.40625));
    v.z = FX32_CONST(10);
    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    MTX_MultVec43(&v, &gScratchMtx, &mSpeed);
    if (mStateTimer == 0) {
        SetState(&sBasabasaReturnState);
    }
    return 1;
}

int daBasabasa_c::EnterReturn() {
    unsigned int r;
    r = RandomIntInternal(&gActorRng.value);
    mTargetAngleY = ((r >> 8) & 0xf) << BASA_ANG_STEP_SHIFT; /* random 0..15 */
    r = RandomIntInternal(&gActorRng.value);
    mStateTimer = ((r >> 8) & 0x1f) + BASA_FLY_TIME_MIN; /* random 0..31 */
    PlayBank3SoundAtPosition(NCS_SE_SCT_BAT_VOICE, &mCamSpacePos);
    mAnmModel1.speed = FX32_ONE;
    mFlags &= ~MFLAG_CLIP_BEHAVIOR;
    return 1;
}

int daBasabasa_c::ExecuteChase() {
    Vector3 v;
    v.x = 0;
    v.y = 0;
    v.z = 0;
    mTargetAngleY = HorzAngleToCPlayer();
    ApproachLinear(mPrevAngle.y, mTargetAngleY, BASA_TURN_STEP);
    ApproachLinear(mPrevAngle.x, BASA_LEVEL_PITCH, BASA_TURN_STEP);
    v.z = FX32_CONST(10);
    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mPrevAngle.x);
    MTX_MultVec43(&v, &gScratchMtx, &mSpeed);
    if (Vec3_Dist(&mPos, &mHomePos) > FX32_CONST(1500) || mStateTimer == 0) {
        mPerchTimer = 0;
        SetState(&sBasabasaReturnState);
    }
    return 1;
}

int daBasabasa_c::EnterChase() {
    mVertAccel = 0;
    mIsFlying = 1;
    mFlags = BASA_FLAGS_BASE | MFLAG_CLIP_BEHAVIOR | MFLAG_CLIP_RENDER;
    mStateTimer = BASA_DROP_WAIT;
    mAnmModel1.speed = FX32_CONST(2);
    mAnmModel1.SetAnim((BCA_File *)gBasabasaFlyAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mTargetAngleY = (((u32)RandomIntInternal(&gActorRng.value) >> 8) & 0xf) << BASA_ANG_STEP_SHIFT; /* random 0..15 */
    return 1;
}

int daBasabasa_c::ExecuteDrop() {
    int floorY, posY;
    daPly_c *p;
    mPrevAngle.y += DEG(22.5);
    p = ClosestPlayer();
    posY = mPos.y;
    floorY = posY - FX32_CONST(200);
    if (p != 0) {
        floorY = p->mGroundY + FX32_CONST(80);
    }
    if (mStateTimer == 0 || floorY > posY) {
        SetState(&sBasabasaChaseState);
    }
    return 1;
}

int daBasabasa_c::EnterDrop() {
    mVertAccel = -FX32_CONST(1.0);
    mTerminalVelocity = -FX32_CONST(10);
    mIsFlying = 0;
    mAnmModel2.speed = 0;
    mAnmModel2.SetAnim((BCA_File *)gBasabasaWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    Vector3 vec(mPos.x, mPos.y + FX32_CONST(100), mPos.z);
    mStateTimer = BASA_DROP_TIME;
    if (mPos.y == FX32_CONST(2200))
        mStateTimer = BASA_DROP_TIME_HIGH;
    PlayBank3SoundAtPosition(NCS_SE_SCT_BAT_VOICE, &mCamSpacePos);
    return 1;
}

int daBasabasa_c::ExecutePerch() {
    daPly_c *p = ClosestNonVanishPlayer();
    if (p) {
        Vector3 v;
        /* One base pointer: reading p->mPos.x and so on directly compiles differently. */
        int *q = &p->mPos.x;
        v.x = q[0];
        v.y = q[1];
        v.z = q[2];
        if (Vec3_Dist(&mPos, &v) < FX32_CONST(1000)) {
            mStateTimer = BASA_DROP_TIME_NEAR;
            SetState(&sDropState);
        }
    }
    return 1;
}

int daBasabasa_c::EnterPerch() {
    mFlags = MFLAG_CLIP_BEHAVIOR | MFLAG_CLIP_RENDER;
    mIsFlying = 0;
    mAnmModel2.speed = FX32_ONE;
    mAnmModel2.SetAnim((BCA_File *)gBasabasaWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daBasabasa_c::SetState(State *state) {
    mCurrentState = state;
    if (mCurrentState->enter == 0)
        return 1;
    return (this->*mCurrentState->enter)();
}

/* Places both models and the drop shadow at the current position. */
void daBasabasa_c::UpdateModelTransform() {
    Vector3 v;
    Vec3_Asr(&v, &mPos, BASA_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    if (mIsFlying == 1) {
        mAnmModel1.mat4x3 = gScratchMtx;
    } else {
        mAnmModel2.mat4x3 = gScratchMtx;
    }
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x >> 3, (mPos.y - FX32_CONST(24)) >> 3, mPos.z >> 3);
    mShadowMatrix = gScratchMtx;
    DropShadowRadHeight(mShadowModel, mShadowMatrix, FX32_CONST(50), FX32_CONST(600), BASA_SHADOW_ALPHA);
}

/* Releases the four files InitResources claimed. */
int daBasabasa_c::CleanupResources() {
    gBasabasaModelFile.Release();
    gBasabasaWaitModelFile.Release();
    gBasabasaFlyAnimationFile.Release();
    gBasabasaWaitAnimationFile.Release();
    return 1;
}

void daBasabasa_c::OnPendingDestroy() {}

int daBasabasa_c::Render() {
    /* Through an int: testing mFlags in the `if` compiles differently. */
    int flag = (mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
    if (flag != 0)
        return 1;
    if (mIsFlying == 1) {
        mAnmModel1.Render(0);
    } else {
        mAnmModel2.Render(0);
    }
    return 1;
}

int daBasabasa_c::Behavior() {
    if (UpdateYoshiEat(mWithMeshClsn) != 0) {
        mdCcAc_c.Clear();
        if (mEatenByYoshi != 0) {
            if (mSpitOutTimer == 0) {
                mdCcAc_c.Update();
            }
        }
        UpdateModelTransform();
        return 1;
    }
    if (UpdateKillByInvincibleChar(mWithMeshClsn, mAnmModel1, BASA_KILL_MODE) != 0) {
        return 1;
    }
    if (mDeathState != ENEMY_DEATH_NONE) {
        UpdateDeath(mWithMeshClsn);
        UpdateModelTransform();
        return 1;
    }
    DecIfAbove0_Short(&mStateTimer);
    if (mCurrentState->execute != 0)
        (this->*mCurrentState->execute)();
    if (mCurrentState == &sBasabasaChaseState || mCurrentState == &sBasabasaReturnState) {
        /* Three wingbeat frames, one flap sound. */
        if (mAnmModel1.WillHitFrame(BASA_FLAP_FRAME_1) != 0 || mAnmModel1.WillHitFrame(BASA_FLAP_FRAME_2) != 0 ||
            mAnmModel1.WillHitFrame(BASA_FLAP_FRAME_3) != 0) {
            PlayBank3SoundAtPosition(NCS_SE_SCT_BAT_FLAP, &mCamSpacePos);
        }
    }
    {
        /* Gravity, clamped at terminal velocity. mSpeed.z is reloaded and
           stored back unchanged, as in the ROM. */
        int fallSpeed = mSpeed.y + mVertAccel;
        int clamped = mTerminalVelocity;
        if (fallSpeed >= clamped)
            clamped = fallSpeed;
        int keep = mSpeed.z;
        mSpeed.y = clamped;
        mSpeed.z = keep;
    }
    UpdatePosWithOnlySpeed(&mdCcAc_c);
    UpdateWMClsn(mWithMeshClsn, 0);
    mAngle.x = mPrevAngle.x;
    mAngle.y = mPrevAngle.y;
    mAngle.z = mPrevAngle.z;
    UpdateModelTransform();
    if (mIsFlying == 1) {
        CheckTouch();
    }
    mdCcAc_c.Clear();
    {
        daPly_c *p = ClosestPlayer();
        if (p != 0 && p->mIsVanish == 0) {
            mdCcAc_c.Update();
        }
    }
    if (mIsFlying == 1) {
        mAnmModel1.Advance();
    } else {
        mAnmModel2.Advance();
    }
    return 1;
}

/* Both dExtAnmModel_c are loaded here, the other half of the evidence that 0x300
 * and 0x364 are two members. */
int daBasabasa_c::InitResources() {
    mAnmModel1.SetFile(dExtSimpleModel_c::LoadFile(gBasabasaModelFile), 1, -1);
    mAnmModel2.SetFile(dExtSimpleModel_c::LoadFile(gBasabasaWaitModelFile), 1, -1);
    mShadowModel.InitCylinder();
    dExtFrameCtrl_c::LoadFile(gBasabasaFlyAnimationFile);
    dExtFrameCtrl_c::LoadFile(gBasabasaWaitAnimationFile);
    mTerminalVelocity = -FX32_CONST(10);
    mdCcAc_c.Init(this, FX32_CONST(40), FX32_CONST(40), DCC_ENEMY, BASA_HIT_FLAGS);
    mAngle.y = mPrevAngle.y;
    mPrevAngle.x = DEG(-180);
    mAngle.x = mPrevAngle.x;
    mIsFlying = 0;
    mAnmModel1.speed = FX32_ONE;
    mAnmModel2.speed = FX32_ONE;
    mWithMeshClsn.Init(this, FX32_CONST(40), FX32_CONST(30), 0, 0);
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mCoinType = ENEMY_COIN_PLAIN;
    SetState(&sPerchState);
    return 1;
}

s32 daBasabasa_c::OnAimedAtWithEgg() {
    return 0;
}

void daBasabasa_c::OnTurnIntoEgg(daPly_c &player) {
    GivePlayerCoins(player, (unsigned char)(mExtraCoinCount + 1), 0);
    KillAndTrackInDeathTable();
}

s32 daBasabasa_c::OnYoshiTryEat() {
    return YOSHI_EAT_SWALLOW;
}

daBasabasa_c *daBasabasa_c_classInit() {
    return new daBasabasa_c();
}

ModelFile gBasabasaModelFile(ASSET_BASABASA_BMD);
ModelFile gBasabasaWaitModelFile(ASSET_BASABASA_WAIT_BMD);
AnimFile gBasabasaFlyAnimationFile(ASSET_BASABASA_FLY_BCA);
AnimFile gBasabasaWaitAnimationFile(ASSET_BASABASA_WAIT_BCA);
daBasabasa_c::State sPerchState = {&daBasabasa_c::EnterPerch, &daBasabasa_c::ExecutePerch};
daBasabasa_c::State sDropState = {&daBasabasa_c::EnterDrop, &daBasabasa_c::ExecuteDrop};
daBasabasa_c::State sBasabasaChaseState = {&daBasabasa_c::EnterChase, &daBasabasa_c::ExecuteChase};
daBasabasa_c::State sBasabasaReturnState = {&daBasabasa_c::EnterReturn,
                                           &daBasabasa_c::ExecuteReturn};
