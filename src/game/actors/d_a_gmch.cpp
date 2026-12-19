//cpp
/* leftovers:
 * - decl_common.h is not included.
 * - GetFloorResult / GetWallResult return the raw word; a dBgPi* return
 *   disagrees with the definitions, so the callers still cast.
 *   TouchesWater and FX_Div are the const method and the divide.
 * - holder->mPos.x/.y/.z in place of the word triple changes EnterState7 and
 *   UpdateState6.
 * - UpdateState0 keeps mPhase++. mPhase = (u8)(mPhase + 1) is 0x144
 *   against 0x158, and mSpinAngleY += 0xc00 is four words off.
 * - The hit mask 0x66fe0 stays numeric.
 * - The loaded BCA is gGamaguchiWalkAnimationFile.filePtr. GmchDrawReg is the
 *   one-slot init sentinel the folded sinit needs.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daGmch_c_AssetId {
    ASSET_GAMAGUCHI_BMD = 0x02fd,
    ASSET_GAMAGUCHI_JUMP_BCA = 0x02fe,
    ASSET_GAMAGUCHI_JUMP_END_BCA = 0x02ff,
    ASSET_GAMAGUCHI_WALK_BCA = 0x0300,
    ASSET_GAMAGUCHI_WALK_END_BCA = 0x0301
};

/* daGmch_c::mStateIndex, the index into sGmchStates. */
#define GMCH_STATE_HIDDEN 0
#define GMCH_STATE_WALK 1
#define GMCH_STATE_WALK_END 2
#define GMCH_STATE_HOP 3
#define GMCH_STATE_HOP_END 4
#define GMCH_STATE_RETURN_HOME 5
#define GMCH_STATE_EATEN 6
#define GMCH_STATE_SPAT_OUT 7
#define GMCH_STATE_KNOCKED_AWAY 8

/* mPhase in GMCH_STATE_HIDDEN: sink into the ground, wait for the player, rise. */
#define GMCH_HIDDEN_PHASE_SINK 0
#define GMCH_HIDDEN_PHASE_WAIT_PLAYER 1
#define GMCH_HIDDEN_PHASE_RISE 2

#pragma defer_codegen off

#include "types.h"
#include "math/Approach.h"
#include "nitro/fx/fx_cp.h"
#include "common.h"
#include "daGmch_c.h"
#include "dBgCh_Gnd.h"
#include "daPly_c.h"
#include "Sound.h"
#include "dExtSimpleModel_c.h"
#include "dExtFrameCtrl_c.h"
#include "SharedFilePtr.h"
#include "SpawnInfo.h"
#include "nitro/fx/fx.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "math/CalcLib.h"
#include "nitro/fx/fx_trig.h"
#include "math/MtxStack.h"
#include "sound_data.h"

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_CLIP_BEHAVIOR 0x1

#define GMCH_HOP_CHANCE 7 /* chance in ten that it hops rather than walks */
#define GMCH_DEATH_COINS 5
#define GMCH_EGG_COINS 5
#define GMCH_HURT_HIT_MASK 0x66fe0 /* mdCcAc_c.hitFlags bits that hurt the player */
#define GMCH_HIT_MASK 0x6eff0 /* mdCcAc_c.Init's hit mask while it is out */
#define GMCH_FLAGS_BASE 0x10000000 /* mFlags profile bit (consumer unrecovered): set while it shows */
#define GMCH_OPACITY_LEVELS 0x20
#define GMCH_OPACITY_FULL 0x1f /* mState while it is fully visible */
#define GMCH_SUNK_LEVEL 1
#define GMCH_FADE_STEP 2
#define GMCH_SHADOW_ALPHA 0xf
#define GMCH_HOP_FRAMES 45
#define GMCH_BOUNCE_PERCENT 60 /* a landing keeps this percent of the fall speed, reversed */
#define GMCH_WALK_STEP_FRAME 7
#define GMCH_WANDER_FRAMES 120
#define GMCH_NUM_ANIMS 4


/* Actor ids are from symbols/actor_debug_names.tsv. */
enum {
    ACTOR_PLAYER = 191
};

/* dActor_c::mFlags bits 0x20000 / 0x40000: the yoshi-mouth states, written by
   actor code (see the bit table in dActor_c.h). */
enum {
    MFLAG_YOSHI_MOUTH_A = 0x20000,
    MFLAG_YOSHI_MOUTH_B = 0x40000
};

/* mdCcAc_c.hitFlags bit set when a mega-sized character hits the cylinder. */
enum {
    HIT_MEGA_CHARACTER = 0x10
};

/* Non-virtual state handlers. daGmch_c is already complete here; the
   pointer-to-member call through mStatePmfPair still matches. */
typedef void (daGmch_c::*StateFn)();

/* The state table's PMF type.  Sixteen of the eighteen halves return int;
   EnterState1 is the lone void (its header decl stands), so it is cast in
   below.  The invokers keep reading the pair through StateFn. */
typedef int (daGmch_c::*StatePmf)();
struct StatePair { StatePmf enter, update; };

/* Four animation handles, in the order CleanupResources and InitResources walk. */
extern SharedFilePtr *const sGamaguchiAnimationFiles[4];

/* The draw offset is a plain Vector3, and `Vector3 v = {...}` cannot
   produce its init: brace init is constant initialization, so nothing runs
   in __sinit at all -- no stores, no destructor registration.  mwcc splits
   the two retail actions the way it does because the cartridge object was
   constructed: the stores come from a constructor body and the destructor
   registers as _ZN7Vector3D1Ev.  This one-slot sentinel supplies the
   stores from its ctor; the declared-ahead Vector3 then earns only the
   registration.  The sentinel's own 1-byte bss has no cartridge counterpart
   and is deadstripped in the manifest. */
struct GmchDrawReg { GmchDrawReg(Vector3 &v) { v.x = 0; v.y = FX32_CONST(2); v.z = 0; } };

/* External function bridges used by class methods, with C linkage.
 *
 * A class member function may not sit in a linkage-specification region, so
 * once a member becomes `daGmch_c::Something` a declaration written in its body
 * gets C++ linkage and the reference mangles.  The bridges used by these
 * methods are declared once here. The factory is `new daGmch_c()` and does
 * not redeclare the member constructors.
 *
 * Of the original 54 declarations, exactly NINE had more than one type spelling
 * across the 36 shards: Vec3_Dist, dActor_c::DistToCPlayer, UpdateDiscreteNoLava2Veneer,
 * dExtAnmModel_c::SetAnim, Vec3_HorzAngle, DecIfAbove0_Byte, Sound::PlayBank0,
 * ApproachLinear and RandomIntInternal.  Collapsing each onto ONE spelling was
 * measured, not assumed, and eight of the nine cost nothing:
 *
 *   TWO were never different types at all.  fx32 is `typedef s32`, so
 *   Vec3_Dist and dActor_c::DistToCPlayer spelt `fx32` and spelt `int` are
 *   the same declaration written twice.
 *
 *   FIVE disagreed only about something no call site can see: a return value
 *   that every caller discards or compares against zero (UpdateDiscreteNoLava2Veneer,
 *   dExtAnmModel_c::SetAnim, DecIfAbove0_Byte) or which pointer type spells the same
 *   address (Vec3_HorzAngle, dExtAnmModel_c::SetAnim, and ApproachLinear, which
 *   takes the short & its mangled name encodes).
 *
 *   ONE needed a call site adapted rather than a declaration chosen.
 *   Sound::PlayBank0's position is the camera-space vector, passed as
 *   mCamSpacePos.
 *   Same address, same register, and the member still matches.
 *
 * The RNG definition returns `int`; ChooseNextState needs an explicit unsigned
 * conversion before `% 10` to preserve the unsigned remainder encoded in the
 * ROM. This keeps the shared signature truthful without changing that codegen.
 *
 * Data is different -- mwccarm leaves a file-scope variable's name unmangled in
 * C++ -- so every `data_*` declaration stays at block scope in the member that
 * recovered it.  The sinit's own five handles and the PMF state table moved
 * here wholesale as file-scope definitions, and GmchDrawReg supplies the draw
 * offset's .init stores so the plain Vector3 earns its registered destructor
 * instead of constant initialization. */

/* One definition, two ROM variants (the D2 mwccarm also emits is
   deadstripped), and this is the key function: it is the first virtual
   daGmch_c.h declares out of line, so this TU is where the class's
   _ZTV/_ZTI/_ZTS are emitted.  The compiler writes both bodies -- the vptr
   store, the five members destroyed in reverse construction order, then
   ~dActor_c -- and D0 additionally reaches Memory::Deallocate through
   fBase_c's operator delete.  Nothing belongs in the braces. */
daGmch_c::~daGmch_c()
{
}

/* Vtable slot 18.  The ROM body ignores `this` and returns a constant. */
int daGmch_c::OnYoshiTryEat()
{
    return YOSHI_EAT_HOLD;
}

/* Vtable slot 29.  The ROM body ignores `this` and returns a constant. */
int daGmch_c::OnAimedAtWithEgg()
{
    return FX32_CONST(57.5);
}

void daGmch_c::ChooseNextState()
{
    extern int gActorRng;

    fx32 distC;
    fx32 dist;
    int curState;

    distC = DistToCPlayer();
    dist = Vec3_Dist(&mPos, &mSpawnPos);
    if (dist > FX32_CONST(1500)) {
        mNextState = GMCH_STATE_RETURN_HOME;
    } else if (distC > FX32_CONST(1000)) {
        mNextState = GMCH_STATE_HIDDEN;
    } else if (distC < FX32_CONST(500)) {
        mNextState = GMCH_STATE_HOP;
    } else {
        if ((unsigned int)RandomIntInternal(&gActorRng) % 10 < GMCH_HOP_CHANCE /* out of 10 */)
            mNextState = GMCH_STATE_HOP;
        else
            mNextState = GMCH_STATE_WALK;

        if (mStateIndex == GMCH_STATE_WALK && mNextState == GMCH_STATE_WALK) {
            ChooseNextState();
            return;
        }
    }

    curState = mStateIndex;
    if (curState == GMCH_STATE_WALK && mNextState != GMCH_STATE_WALK) {
        SetState(GMCH_STATE_WALK_END);
        return;
    }
    if (curState == GMCH_STATE_HOP && mNextState != GMCH_STATE_HOP) {
        SetState(GMCH_STATE_HOP_END);
        return;
    }
    SetState(mNextState);
}

void daGmch_c::SpawnCoinsAndDie()
{
    Vector3 coinPos;
    coinPos.x = mPos.x;
    coinPos.y = mPos.y;
    coinPos.z = mPos.z;
    SpawnCoins(coinPos, GMCH_DEATH_COINS, FX32_CONST(15), 0);
    PoofDust();
    KillAndTrackInDeathTable();
}

/* The actor found through mdCcAc_c.otherOwner is only acted on when its
   actorID is ACTOR_PLAYER, so it is typed as one.  Bounce and Hurt stay
   bridges: daPly_c.h does not declare them yet. */
void daGmch_c::CheckPlayerContact()
{
    daPly_c *player;
    int cmp;

    if (FindEgg(mdCcAc_c) != 0) {
        Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
        SpawnCoinsAndDie();
        return;
    }

    {
        unsigned int otherID = mdCcAc_c.otherOwner;
        if (otherID == 0)
            return;
        player = (daPly_c *)dActor_c::FindWithID(otherID);
    }
    if (player == 0)
        return;

    cmp = (player->actorID == ACTOR_PLAYER);
    if (cmp == 0)
        return;

    cmp = ((mFlags & MFLAG_YOSHI_MOUTH_A) != 0);
    if (cmp != 0) {
        SetState(GMCH_STATE_EATEN);
        return;
    }

    if ((mdCcAc_c.hitFlags & GMCH_HURT_HIT_MASK)
        || player->IsOnShell() != 0
        || player->mIsMetal != 0) {
        Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
        SpawnCoinsAndDie();
        return;
    }

    if (mdCcAc_c.hitFlags & HIT_MEGA_CHARACTER) {
        mPrevAngle.y = Vec3_HorzAngle(&player->mPos, &mPos);
        mAngle.y = (mPrevAngle.y + DEG(180));
        player->IncMegaKillCount();
        SetState(GMCH_STATE_KNOCKED_AWAY);
        return;
    }

    if (JumpedOnByPlayer(mdCcAc_c, *player) != 0) {
        if (mStateIndex == GMCH_STATE_HIDDEN)
            return;
        player->Bounce(FX32_CONST(40));
        SpawnCoinsAndDie();
        return;
    }

    if (mStateIndex == GMCH_STATE_SPAT_OUT)
        return;

    {
        Vector3 hurtPos;
        hurtPos.x = mPos.x;
        hurtPos.y = mPos.y;
        hurtPos.z = mPos.z;
        player->Hurt(hurtPos, 2, FX32_CONST(12), 1, 0, 1); /* second argument: hurt strength, above 1 plays the damage voice */
    }
}

/* Adjust vertical speed from the floor normal; callers need no result. */
void daGmch_c::ApplySlopeToVertSpeed(dBgCh_Actr *clsn) {
    Vector3 floorNormal;
    Vector3 wallNormal;
    clsn->UpdateDiscreteNoLava2Veneer();
    if (clsn->IsOnGround()) {
        clsn->GetFloorResult()->surface.CopyNormalTo(floorNormal);
        if (floorNormal.y != 0) {
            /* mSpeed.x / mSpeed.z: world velocity X/Z next to mSpeed.y. */
            s32 velX = mSpeed.x;
            s32 velZ = mSpeed.z;
            int termX = FX_MUL(floorNormal.x, velX);
            int termZ = FX_MUL(floorNormal.z, velZ);
            int dot = termX + termZ;
            int slope = FX_Div(dot, floorNormal.y);
            mSpeed.y = -(slope + FX32_CONST(8));
        }
    }
    if (clsn->IsOnWall()) {
        clsn->GetWallResult()->surface.CopyNormalTo(wallNormal);
    }
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

/* Both model matrices are edited through the shared scratch matrix
   gScratchMtx: copied out whole, transformed in place, copied back.  The
   slot-29 calls are this class's own OnAimedAtWithEgg, dispatched virtually
   exactly as the ROM does. */
void daGmch_c::UpdateDrawMatrices()
{
    extern Matrix4x3 gScratchMtx;
    extern Vector3 sGmchDrawPivot;

    if (IsInYoshiMouth(this))
        return;

    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;

    mAnmModel.ApplyOpacity(mState, 0);

    if (mAngle.x != 0) {
        gScratchMtx = mAnmModel.mat4x3;
        int y1 = OnAimedAtWithEgg() >> 3;
        Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, y1, 0);
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngle.x);
        int y2 = (-OnAimedAtWithEgg()) >> 3;
        Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, y2, 0);
        mAnmModel.mat4x3 = gScratchMtx;
    } else {
        gScratchMtx = mAnmModel.mat4x3;
        Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, sGmchDrawPivot.x,
                                            sGmchDrawPivot.y, sGmchDrawPivot.z);
        Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mSpinAngleY);
        mModel.mat4x3 = gScratchMtx;
    }

    mModel.ApplyOpacity((GMCH_OPACITY_LEVELS - mState) & 0xff, 0); /* opacity is a byte */

    mMatrix.t.x = mPos.x >> 3;
    mMatrix.t.y = mPos.y >> 3;
    mMatrix.t.z = mPos.z >> 3;

    int dh = (mStateIndex == GMCH_STATE_KNOCKED_AWAY) ? FX32_CONST(600) : FX32_CONST(300);
    DropShadowRadHeight(mShadowModel, mMatrix, FX32_CONST(120), dh, GMCH_SHADOW_ALPHA);
}

int daGmch_c::UpdateState8()
{
    mAngle.x = mAngle.x - DEG(22.5);
    mAnmModel.Advance();
    UpdatePos(&mdCcAc_c);
    mWithMeshClsn.UpdateDiscreteNoLava2Veneer();
    if (mWithMeshClsn.JustHitGround() != 0 || DecIfAbove0_Byte(&mTimer) == 0) {
        SpawnCoinsAndDie();
    }
    return 1;
}

int daGmch_c::EnterState8()
{
    extern AnimFile gGamaguchiWalkAnimationFile;

    Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
    mFlags &= ~MFLAG_CLIP_BEHAVIOR;
    mHorzSpeed = FX32_CONST(10);
    mSpeed.y = FX32_CONST(40);
    mTimer = GMCH_HOP_FRAMES;
    mAnmModel.SetAnim((BCA_File *)gGamaguchiWalkAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_CONST(4);
    int yOffset1 = OnAimedAtWithEgg();
    Particle::System::NewSimple(kPtclKnockAwayA, mPos.x, mPos.y + yOffset1, mPos.z);
    int yOffset2 = OnAimedAtWithEgg();
    Particle::System::NewSimple(kPtclKnockAwayB, mPos.x, mPos.y + yOffset2, mPos.z);
    mStateIndex = GMCH_STATE_KNOCKED_AWAY;
    return 1;
}

/* The angle reset is on the IsOnGround path, not the JustHitGround one. */
int daGmch_c::UpdateState7()
{
    mWithMeshClsn.UpdateDiscreteNoLava2Veneer();
    mAngle.x = mAngle.x + DEG(22.5);
    if (mWithMeshClsn.JustHitGround() != 0) {
        mSpeed.y = mSpeed.y * -GMCH_BOUNCE_PERCENT / 100; /* percent */
    } else if (mWithMeshClsn.IsOnGround() != 0) {
        mSpeed.y = 0;
        mWithMeshClsn.ClearLimMovFlag();
        {
            short heading = mPrevAngle.y;
            mAngle.x = 0;
            mAngle.y = heading;
            mAngle.z = 0;
            ChooseNextState();
        }
    }
    UpdatePos(&mdCcAc_c);
    CheckPlayerContact();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

/* mEatingPlayer is re-read before each use, as the ROM reloads it: the stores in
   between go to this object's own fields, but the shards were written with the
   reload and the bytes keep it. */
int daGmch_c::EnterState7()
{

    Vector3 rayStart;
    dActor_c *holder;
    s32 *holderPos;
    int zero;
    s16 holderAngle;
    int angleIdx;
    s16 trig;

    mFlags &= ~ACTOR_FLAG_SPAT_OUT;
    zero = 0;
    holder = mEatingPlayer;
    mHorzSpeed = holder->mHorzSpeed + FX32_CONST(7);
    mSpeed.y = zero;
    holder = mEatingPlayer;
    holderAngle = holder->mAngle.y;
    mAngle.y = holderAngle;
    mPrevAngle.y = mAngle.y;

    /* Word triple through &mPos.x. Naming the three fields is 0x178 vs 0x17c. */
    holder = mEatingPlayer;
    holderPos = &holder->mPos.x;
    mPos.x = holderPos[0];
    mPos.y = holderPos[1];
    mPos.z = holderPos[2];

    angleIdx = ((u16)mAngle.y >> 4);
    trig = FX_SinIdx(angleIdx);
    mPos.x = mPos.x + FX_MUL(trig, FX32_CONST(80));
    mPos.y = mPos.y + FX32_CONST(80);
    angleIdx = ((u16)mAngle.y >> 4);
    trig = FX_CosIdx(angleIdx);
    mPos.z = mPos.z + FX_MUL(trig, FX32_CONST(80));

    holder = mEatingPlayer;
    {
        int y = holder->mPos.y;
        int z = holder->mPos.z;
        int y2 = y + FX32_CONST(20);
        int x = holder->mPos.x;
        rayStart.x = x;
        rayStart.y = y2;
        rayStart.z = z;
    }

    DetectRaycastClsn(rayStart, mPos, 1);
    mEatingPlayer = (daPly_c *)zero;
    mWithMeshClsn.SetLimMovFlag();
    mStateIndex = GMCH_STATE_SPAT_OUT;
    return 1;
}

int daGmch_c::UpdateState6()
{
    int flagSet;
    flagSet = (mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
    if (flagSet) {
        /* Same word triple. Naming the three fields is 0x9c vs 0xa0. */
        s32 *sv = &mEatingPlayer->mPos.x;
        mPos.x = sv[0];
        mPos.y = sv[1];
        mPos.z = sv[2];
    }
    flagSet = (mFlags & ACTOR_FLAG_SPAT_OUT) != 0;
    if (flagSet) {
        SetState(GMCH_STATE_SPAT_OUT);
    } else {
        flagSet = (mFlags & MFLAG_YOSHI_MOUTH_A) != 0;
        if (!flagSet) {
            flagSet = (mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
            if (!flagSet) {
                ChooseNextState();
            }
        }
    }
    return 1;
}

int daGmch_c::EnterState6()
{
    mHorzSpeed = 0;
    mdCcAc_c.Clear();
    mStateIndex = GMCH_STATE_EATEN;
    return 1;
}

int daGmch_c::UpdateState5()
{
    fx32 distToSpawn = Vec3_Dist(&mPos, &mSpawnPos);
    if (distToSpawn < mHorzSpeed) {
        mAngle.y = Vec3_HorzAngle(&mPos, &mSpawnPos);
        mPrevAngle.y = mAngle.y;
        mHorzSpeed = distToSpawn;
    } else {
        ApproachLinear(mAngle.y, Vec3_HorzAngle(&mPos, &mSpawnPos), DEG(3.845));
        mPrevAngle.y = mAngle.y;
    }
    mAnmModel.Advance();
    UpdatePos(&mdCcAc_c);
    ApplySlopeToVertSpeed(&mWithMeshClsn);
    CheckPlayerContact();
    if (distToSpawn < FX32_CONST(10)) {
        ChooseNextState();
    }
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daGmch_c::EnterState5()
{
    extern AnimFile gGamaguchiWalkAnimationFile;

    mHorzSpeed = FX32_CONST(10);
    mAnmModel.SetAnim((BCA_File *)gGamaguchiWalkAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mStateIndex = GMCH_STATE_RETURN_HOME;
    return 1;
}

int daGmch_c::UpdateState4()
{
    mAnmModel.Advance();
    if (mAnmModel.Finished()) {
        mFlags |= MFLAG_CLIP_BEHAVIOR;
        SetState(mNextState);
    }
    CheckPlayerContact();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daGmch_c::EnterState4()
{
    extern AnimFile gGamaguchiJumpEndAnimationFile;

    mAnmModel.SetAnim((BCA_File *)gGamaguchiJumpEndAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mHorzSpeed = 0;
    mStateIndex = GMCH_STATE_HOP_END;
    return 1;
}

int daGmch_c::UpdateState3()
{
    switch (mPhase) {
    case 0:
        if ((((unsigned int)mAnmModel.currFrame) << 4) >> 16 == GMCH_WALK_STEP_FRAME) {
            mHorzSpeed = FX32_CONST(18);
            mSpeed.y = FX32_CONST(30);
            PlayBank3SoundAt(NCS_SE_SCT_FLOG_JUMP, &mCamSpacePos);
            mPhase++;
        }
        break;
    case 1:
        if (mWithMeshClsn.JustHitGround()) {
            PlayBank3SoundAt(NCS_SE_SCT_FLOG_DOWN, &mCamSpacePos);
            ChooseNextState();
        }
        break;
    }
    mAnmModel.Advance();
    UpdatePos(&mdCcAc_c);
    ApplySlopeToVertSpeed(&mWithMeshClsn);
    CheckPlayerContact();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daGmch_c::EnterState3()
{
    extern AnimFile gGamaguchiJumpAnimationFile;
    extern int gActorRng[];

    mFlags &= ~MFLAG_CLIP_BEHAVIOR;
    mAnmModel.SetAnim((BCA_File *)gGamaguchiJumpAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mAnmModel.currFrame = 0;
    mAngle.y = (short)RandomIntInternal(gActorRng);
    mPrevAngle.y = mAngle.y;
    mHorzSpeed = 0;
    mPhase = 0;
    mStateIndex = GMCH_STATE_HOP;
    return 1;
}

int daGmch_c::UpdateState2()
{
    if (mAnmModel.Finished()) {
        SetState(mNextState);
    }
    mAnmModel.Advance();
    CheckPlayerContact();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daGmch_c::EnterState2()
{
    extern AnimFile gGamaguchiWalkEndAnimationFile;

    mAnmModel.SetAnim((BCA_File *)gGamaguchiWalkEndAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mHorzSpeed = 0;
    mStateIndex = GMCH_STATE_WALK_END;
    return 1;
}

int daGmch_c::UpdateState1()
{
    ApproachLinear(mAngle.y, mTargetAngleY, DEG(3.845));
    mPrevAngle.y = mAngle.y;
    UpdatePos(&mdCcAc_c);
    ApplySlopeToVertSpeed(&mWithMeshClsn);
    CheckPlayerContact();
    mAnmModel.Advance();
    if (DecIfAbove0_Byte(&mTimer) == 0) {
        ChooseNextState();
    }
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

void daGmch_c::EnterState1()
{
    extern AnimFile gGamaguchiWalkAnimationFile;
    extern int gActorRng[];

    mAnmModel.SetAnim((BCA_File *)gGamaguchiWalkAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mHorzSpeed = FX32_CONST(10);
    mTargetAngleY = (short)RandomIntInternal(gActorRng);
    mTimer = (unsigned char)((unsigned int)RandomIntInternal(gActorRng) % GMCH_WANDER_FRAMES);
    mStateIndex = GMCH_STATE_WALK;
}

int daGmch_c::UpdateState0()
{
    switch (mPhase) {
    case GMCH_HIDDEN_PHASE_SINK:
        if (ApproachLinear2(mState, GMCH_SUNK_LEVEL, GMCH_FADE_STEP) != 0) {
            mdCcAc_c.Init(this, FX32_CONST(75), FX32_CONST(115), DCC_ENEMY, 0);
            mFlags &= ~GMCH_FLAGS_BASE;
            mPhase++;
        }
        break;
    case GMCH_HIDDEN_PHASE_WAIT_PLAYER:
        if (DistToCPlayer() < FX32_CONST(500)) {
            mFlags |= GMCH_FLAGS_BASE;
            PlayBank3SoundAt(NCS_SE_SCT_FLOG_APPEAR, &mCamSpacePos);
            mPhase++;
        }
        break;
    case GMCH_HIDDEN_PHASE_RISE:
        if (ApproachLinear2(mState, GMCH_OPACITY_FULL, GMCH_FADE_STEP) != 0) {
            mdCcAc_c.Init(this, FX32_CONST(75), FX32_CONST(115), DCC_ENEMY, GMCH_HIT_MASK);
            SetState(GMCH_STATE_HOP);
        }
        break;
    }

    /* += 0xc00 differs by 4 words at the same 0x158. ldrsh's offset is 8
       bits, so 0x3ec is split: add this,#0x300, then [rN,#0xec]. */
    {
        s16 spin = mSpinAngleY;
        mSpinAngleY = (s16)(spin + DEG(16.875));
    }
    CheckPlayerContact();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daGmch_c::EnterState0()
{
    extern AnimFile gGamaguchiJumpEndAnimationFile;

    mAnmModel.SetAnim((BCA_File *)gGamaguchiJumpEndAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mAnmModel.currFrame = FX32_CONST(6);
    mPhase = GMCH_HIDDEN_PHASE_SINK;
    mStateIndex = GMCH_STATE_HIDDEN;
    return 1;
}

/* Invokes PMF[1] -- the update half -- of the pair mStatePmfPair points at. */
void daGmch_c::CallStateUpdate()
{
    StateFn *p = ((StateFn *)mStatePmfPair) + 1;
    (this->*(*p))();
}

/* Invokes PMF[0] -- the "enter" half -- of the current state's pair.  It is
   never BL'd: SetState takes its address from a literal pool and tail-calls
   it through `bx ip`. */
void daGmch_c::CallStateEnter()
{
    StateFn *p = (StateFn *)mStatePmfPair;
    (this->*(*p))();
}

void daGmch_c::SetState(int n)
{
    extern StatePair sGmchStates[GMCH_STATE_KNOCKED_AWAY + 1];

    mStatePmfPair = (void *)((int)&sGmchStates + (n << 4));
    CallStateEnter();
}

/* Vtable slot 3.  Releases one shared file, then a four-entry table; it never
   touches `this`. */
int daGmch_c::CleanupResources()
{
    extern ModelFile gGamaguchiModelFile;

    gGamaguchiModelFile.Release();
    for (int i = 0; i < GMCH_NUM_ANIMS; i++) {
        sGamaguchiAnimationFiles[i]->Release();
    }
    return 1;
}

/* Vtable slot 12.  The ROM body is one `bx lr`: the override exists only to
   occupy the slot. */
void daGmch_c::OnPendingDestroy()
{
}

/* Vtable slot 9.  Draws the dExtAnmModel_c only above mState 1 and the dExtSimpleModel_c only at
   or below 0x1f, so the two overlap for 2..0x1f.  Both draws go through the
   models' own slot-5 Render, virtually, as the ROM dispatches them. */
int daGmch_c::Render()
{
    bool inMouth = mFlags & MFLAG_YOSHI_MOUTH_B;
    if (inMouth != 0)
        return 1;
    if (mState > 1) {
        mAnmModel.Render(0);
    }
    if (mState <= GMCH_OPACITY_FULL) {
        mModel.Render(0);
    }
    return 1;
}

/* Vtable slot 6.  Runs the current state's update half, then the shared
   per-frame work. */
int daGmch_c::Behavior()
{
    CallStateUpdate();
    MakeVanishLuigiWork(mdCcAc_c);
    if (mWithMeshClsn.GetResultFlag1() != 0) {
        if (mWithMeshClsn.TouchesWater() != 0) {
            SpawnCoinsAndDie();
        }
    }
    UpdateDrawMatrices();
    return 1;
}

/* Vtable slot 0. */
int daGmch_c::InitResources()
{
    extern ModelFile gGamaguchiModelFile;
    extern ModelFile gCoinYellowPoly32ModelFile;

    Vector3 pos;
    BMD_File *modelFile = dExtSimpleModel_c::LoadFile(gGamaguchiModelFile);
    mAnmModel.SetFile(modelFile, 1, 1);
    if (mModel.SetFile((BMD_File *)gCoinYellowPoly32ModelFile.filePtr, 1, 1) == 0)
        return 0;
    for (int i = 0; i < GMCH_NUM_ANIMS; i++)
        dExtFrameCtrl_c::LoadFile(*sGamaguchiAnimationFiles[i]);
    if (mShadowModel.InitCylinder() == 0)
        return 0;
    mdCcAc_c.Init(this, FX32_CONST(75), FX32_CONST(115), DCC_ENEMY, GMCH_HIT_MASK);
    mWithMeshClsn.Init(this, FX32_CONST(75), FX32_CONST(75), 0, 0);
    mWithMeshClsn.StartDetectingWater();
    SetState(GMCH_STATE_HIDDEN);
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    {
        int curY;
        pos.x = mPos.x;
        curY = mPos.y;
        pos.y = curY;
        pos.z = mPos.z;
        pos.y = curY + FX32_CONST(20);
    }
    dBgCh_Gnd ground;
    ground.SetObjAndPos(pos, 0);
    if (ground.DetectClsn())
        mPos.y = ground.clsnY;
    else
        mPos.y = pos.y;
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mSpawnPos.x = mPos.x;
    mSpawnPos.y = mPos.y;
    mSpawnPos.z = mPos.z;
    mState = 1;
    mMatrix = IDENTITY_MATRIX4X3;
    UpdateDrawMatrices();
    return 1;
}

/* Vtable slot 19.  Gives the player 5 coins -- as cap-collection coins if Yoshi
   is wearing the cap, otherwise as egg coins -- then kills this actor and
   tracks it in the death table. */
void daGmch_c::OnTurnIntoEgg(daPly_c &player) {
    if (player.IsCollectingCap())
        GivePlayerCoins(player, GMCH_EGG_COINS, 0);
    else
        player.RegisterEggCoinCount(GMCH_EGG_COINS, 0, 0);
    KillAndTrackInDeathTable();
}

/* The GAMAGUCHI factory. `new` calls fBase_c::operator new (_ZN7fBase_cnwEm),
 * and daGmch_c has no user-declared constructor, so `new` is the base
 * constructor, the vtable store and the five member subobjects in field
 * order (mAnmModel, mModel, mShadowModel, mdCcAc_c, mWithMeshClsn). */
daGmch_c *daGmch_c_classInit(void) {
    return new daGmch_c();
}

/* Construction order is source order: the five file handles first (model,
 * then the four animations), then the nine {enter, update} state pairs,
 * then the draw offset, whose destructor registers last. The
 * registration nodes and the PMF literals are compiler temporaries. */
ModelFile gGamaguchiModelFile(ASSET_GAMAGUCHI_BMD);
AnimFile gGamaguchiWalkAnimationFile(ASSET_GAMAGUCHI_WALK_BCA);
AnimFile gGamaguchiWalkEndAnimationFile(ASSET_GAMAGUCHI_WALK_END_BCA);
AnimFile gGamaguchiJumpAnimationFile(ASSET_GAMAGUCHI_JUMP_BCA);
AnimFile gGamaguchiJumpEndAnimationFile(ASSET_GAMAGUCHI_JUMP_END_BCA);

SharedFilePtr *const sGamaguchiAnimationFiles[4] = {
    &gGamaguchiWalkAnimationFile,
    &gGamaguchiWalkEndAnimationFile,
    &gGamaguchiJumpAnimationFile,
    &gGamaguchiJumpEndAnimationFile,
};

StatePair sGmchStates[9] = {
    { &daGmch_c::EnterState0, &daGmch_c::UpdateState0 },
    { (StatePmf)&daGmch_c::EnterState1, &daGmch_c::UpdateState1 },
    { &daGmch_c::EnterState2, &daGmch_c::UpdateState2 },
    { &daGmch_c::EnterState3, &daGmch_c::UpdateState3 },
    { &daGmch_c::EnterState4, &daGmch_c::UpdateState4 },
    { &daGmch_c::EnterState5, &daGmch_c::UpdateState5 },
    { &daGmch_c::EnterState6, &daGmch_c::UpdateState6 },
    { &daGmch_c::EnterState7, &daGmch_c::UpdateState7 },
    { &daGmch_c::EnterState8, &daGmch_c::UpdateState8 },
};

extern Vector3 sGmchDrawPivot;
GmchDrawReg gmchDrawReg(sGmchDrawPivot);
Vector3 sGmchDrawPivot;

/* Registry priorities, flags and clipping ranges use the shared actor profile contract. */
extern "C" SpawnInfo<daGmch_c> g_profile_GAMAGUCHI = {
    daGmch_c_classInit, 0x105, 0x77, 0x10000007, 0x3f000, 0x50000, 0x1000000, 0xa28000};
