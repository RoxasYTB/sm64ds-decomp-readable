//cpp
/* daSanbo_c -- Pokey (ov096).
 *
 * Head (actor id 0xf0) and body segments (0xf1) are the same class.
 * mPrevSegment / mNextSegment link the pieces. Both factories are
 * return new daSanbo_c(). There is no out-of-line constructor.
 *
 * Source order is ROM-descending. mwccarm emits .text in reverse
 * source order, and the inline destructor in include/daSanbo_c.h
 * emits D1 then D0 with no D2. Do not reorder, and do not write
 * the destructor out of line.
 *
 * All helpers are daSanbo_c members; the func_ov096_<addr> names are
 * ours, not recovered. The state pairs they serve live in
 * sSanboStates, filled by this translation unit's native
 * static initializer. CalcShyAwayAngle's ROM signature carried a
 * dead first argument (r0) that was never read -- as a member its
 * real argument lands in r1 either way.
 *
 * deslop leftovers:
 *   - UpdateDiscreteNoLava2Veneer is the veneer onto
 *   dBgCh_Actr::UpdateDiscreteNoLava_2 (UpdateKnockback,
 *   UpdateMegaKill, UpdateFloorAndWalls).
 *   - UpdateFloorAndWalls copies the floor and wall collision normals;
 *   the wall normal is unused.
 *   - gSanboHeadModelFile and gSanboBodyModelFile are the head
 *   and segment file handles (InitResources LoadFile, CleanupResources
 *   Release). Both actor profiles are defined with their factories below.
 *   - HandleAttacks keeps five int[3] positions. One
 *   Vector3 in their place changes that function.
 *   - gScratchMtx is the scratch matrix UpdateModelAndShadow fills
 *   before copying it onto the model. Actor id 0x135 is only the id that function shoves
 *   the segment away from.
 */
/* Runtime asset handles resolved through the overlay 0 file table. */
enum daSanbo_c_AssetId {
    ASSET_SANBO_BODY_BMD = 0x041a,
    ASSET_SANBO_HEAD_BMD = 0x041b
};

#include "common.h"
#include "sound_data.h"
#include "math/CalcLib.h"
#include "daSanbo_c.h"
#include "dBgPi.h"
#include "types.h"
#include "SharedFilePtr.h"
#include "SpawnInfo.h"
#include "decl_common.h"
#include "daPly_c.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "math/Approach.h"
#include "LevelRng.h"
#include "nitro/fx/fx_cp.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"

#define SANBO_HURT_DAMAGE 2  /* second argument of daPly_c::Hurt for this actor's attacks */

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define SANBO_ENTER_MEGA_KILL_TIMER_FRAMES 45

/* Positions are shifted right by this to build a model or shadow matrix translation. */
#define SANBO_POS_SHIFT 3

/* Collider masks: hit flags this actor reacts to / tests for (see DCC_* in dCc_c.h). */
#define SANBO_VULN_FLAGS (DCC_MEGA_CHARACTER | DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_YOSHI_TONGUE | DCC_FIRE | 0x20800)
#define SANBO_HIT_MASK (DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | 0x20800)

/* Opacity (0..31) of the drop shadow. */
#define SANBO_SHADOW_ALPHA 15
#define SANBO_COIN_KIND_BLUE 2 /* GivePlayerCoins' last argument: the blue coin (actor 0x122) */
#define SANBO_COIN_SPAWN_BEHAVIOR 2 /* param1 of the blue coin it drops: coin behavior 2 */
#define SANBO_SEGMENT_PHASE 0x13000 /* a segment's mSegAngY is the next one's plus this */
#define SANBO_SEGMENT_RADIUS 0xe000 /* radius of the sway circle of a stacked segment, 20.12: 14 units */
#define SANBO_SPROUT_DELAY_FRAMES 90 /* head's mTimer unless mInstantSprout: frames before the next segment sprouts */
#define SANBO_GROW_STEP 0x12c /* ApproachLinear step of the growing segment's scale, ~0.07 per frame */
#define SANBO_SWAY_STEP 0x500 /* mSegAngY advance per frame */
#define SANBO_SPROUT_BELOW_INDEX 4 /* a segment sprouts the next one only while its index is below this */
#define SANBO_LAST_INSTANT_INDEX 3 /* from this index on, the head's mInstantSprout is cleared */
#define SANBO_PARTICLE_SCALE_FULL 0x7fff /* particle callbackScale: full size (Q15) */
#define SANBO_WANDER_RANDOM_MASK 0x7fff /* random yaw change: this mask minus DEG(90), so +-90 degrees */
#define SANBO_TURN_RATE 0x320 /* ApproachLinear step of the yaw toward its target */


/* mState values, named after the function that enters each one. */
#define STATE_STACKED 0
#define STATE_LEADER 1
#define STATE_KNOCKBACK 2
#define STATE_IN_MOUTH 3
#define STATE_STACKED_GROWING 4
#define STATE_MEGA_KILL 5

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191
#define ACTOR_BLUE_COIN 290
#define ACTOR_ONIMASU 309

enum { SANBO_HEAD = 0xf0, SANBO_BODY = 0xf1 };

extern "C" {

}

extern ModelFile gSanboHeadModelFile;
extern ModelFile gSanboBodyModelFile;
extern daSanbo_c::StateFunc sSanboStates[];

/* Both profiles construct this class. The synthesized ctor stores
 * `_ZTV9daSanbo_c + 2`; do not restate a file-local `extern _ZTV`. */

daSanbo_c *daSanbo_c_classInit_SANBO(void) {
    return new daSanbo_c();
}

/* Same class, SANBO_BODY profile (actor id 0xf1). */
daSanbo_c *daSanbo_c_classInit_SANBO_BODY(void) {
    return new daSanbo_c();
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

/* Only the head pays out a coin. Every piece then destroys itself. */
void daSanbo_c::OnTurnIntoEgg(daPly_c &player) {
    if (IsActorID(this, SANBO_HEAD))
        GivePlayerCoins(player, 1, SANBO_COIN_KIND_BLUE);
    MarkForDestruction();
}

int daSanbo_c::InitResources()
{
    int t;

    t = (actorID == SANBO_HEAD);
    if (t != false) {
        BMD_File *m = dExtSimpleModel_c::LoadFile(gSanboHeadModelFile);
        mModel.SetFile(m, 1, 1);
        dExtSimpleModel_c::LoadFile(gSanboBodyModelFile);
        LoadBlueCoinModel();
        mInstantSprout = 1;
    } else {
        t = (actorID == SANBO_BODY);
        if (t != false) {
            BMD_File *m = dExtSimpleModel_c::LoadFile(gSanboBodyModelFile);
            if (mModel.SetFile(m, 1, 1) == 0)
                return 0;
        }
    }

    if (mShadowModel.InitCylinder() == 0)
        return 0;

    mdCcAc_c.Init(this, FX32_CONST(60), FX32_CONST(120), DCC_CHAR_PROJECTILE | DCC_ENEMY, SANBO_VULN_FLAGS);
    mWithMeshClsn.Init(this, FX32_CONST(60), FX32_CONST(60), 0, 0);

    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mHorzSpeed = FX32_CONST(3);

    t = (actorID == SANBO_HEAD);
    if (t != false) {
        mRootPos = mPos;
        mScale.x = FX32_ONE;
        mScale.y = FX32_ONE;
        mScale.z = FX32_ONE;
        mPrevSegment = 0;
        mNextSegment = 0;
    } else {
        t = (actorID == SANBO_BODY);
        if (t != false) {
            mScale.x = 0;
            mScale.y = 0;
            mScale.z = 0;
            mPrevSegment = (daSanbo_c *)dActor_c::FindWithID(param1);
            mNextSegment = 0;
            mRootPos = mPrevSegment->mRootPos;
        }
    }

    ChangeState(STATE_LEADER);
    mMatrix = IDENTITY_MATRIX4X3;
    UpdateModelAndShadow();
    return 1;
}

int daSanbo_c::Behavior()
{
    int s = mState;
    if (s != STATE_KNOCKBACK && s != STATE_MEGA_KILL) {
        if (IsTooFarAwayFromPlayer(FX32_CONST(1500)))
            return 1;
    }
    CallStateUpdate();
    MakeVanishLuigiWork(mdCcAc_c);
    UpdateModelAndShadow();
    return 1;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

int daSanbo_c::Render()
{
    if (IsInYoshiMouth(this))
        return 1;
    mModel.Render(&mScale);
    return 1;
}

void daSanbo_c::OnPendingDestroy()
{
    int isBody = actorID;
    isBody = (isBody == SANBO_BODY);
    if (isBody) return;
    daSanbo_c *p = mNextSegment;
    if (!p) return;
    do {
        p->PoofAndDestroy();
        p = p->mNextSegment;
    } while (p);
}

int daSanbo_c::CleanupResources() {
    if (IsActorID(this, SANBO_HEAD)) {
        UnloadBlueCoinModel();
        gSanboHeadModelFile.Release();
        gSanboBodyModelFile.Release();
    } else {
        if (IsActorID(this, SANBO_BODY)) {
            gSanboBodyModelFile.Release();
        }
    }
    return 1;
}

void daSanbo_c::ChangeState(int a) {
    mStateFunctions = sSanboStates + (a << 1);
    CallStateEnter();
}

void daSanbo_c::CallStateEnter() {
    daSanbo_c::StateFunc *p = mStateFunctions;
    (this->**p)();
}

void daSanbo_c::CallStateUpdate() {
    daSanbo_c::StateFunc *p = mStateFunctions + 1;
    (this->**p)();
}

int daSanbo_c::EnterStacked() {
    mState = STATE_STACKED;
    return 1;
}

namespace Sound { void PlayBank0(unsigned int id, const Vector3 &pos); }


extern "C" {
}

/* A segment tracks the one in front of it while that piece is still small. */
int daSanbo_c::UpdateStackedBody() {
    daSanbo_c *next = mNextSegment;

    if (!next) {
        ChangeState(STATE_LEADER);
    } else {
        int vy;
        int clamped;

        mPos.x = next->mPos.x;
        mPos.z = mNextSegment->mPos.z;

        vy = mSpeed.y - FX32_CONST(2);
        clamped = mTerminalVelocity;
        if (vy >= clamped)
            clamped = vy;
        mSpeed.y = clamped;
        mPos.y += mSpeed.y;

        if (mPos.y < mNextSegment->mPos.y + FX32_CONST(110)) {
            mPos.y = mNextSegment->mPos.y + FX32_CONST(110);
            mSpeed.y = 0;
        }

        mAngle.y = mNextSegment->mAngle.y;
        mSegAngY = mNextSegment->mSegAngY + SANBO_SEGMENT_PHASE;
        mOffset.x = FX_MUL(FX_SinIdx((u16)mSegAngY >> 4), SANBO_SEGMENT_RADIUS);
        mOffset.y = 0;
        mOffset.z = FX_MUL(FX_CosIdx((u16)mSegAngY >> 4), SANBO_SEGMENT_RADIUS);
    }
    HandleAttacks();
    mdCcAc_c.Clear();
    mdCcAc_c.dCc_c::Update();
    return 1;
}

/* mInstantSprout on the head picks a zero delay or a 90-frame one. */
int daSanbo_c::EnterLeader() {
    daSanbo_c *head = GetHead();
    u8 timer = head->mInstantSprout;

    if (timer != 0)
        timer = 0;
    else
        timer = SANBO_SPROUT_DELAY_FRAMES;
    mTimer = timer;
    timer = mTimer;
    if (timer == 0) {
        mScale.x = FX32_ONE;
        mScale.y = FX32_ONE;
        mScale.z = FX32_ONE;
    }
    mState = STATE_LEADER;
    return 1;
}

/* Grow this segment, then sprout the next one when the timer expires. */
int daSanbo_c::UpdateLeader() {
    int scale = mScale.x;
    int copied;

    ApproachLinear(scale, FX32_ONE, SANBO_GROW_STEP);
    copied = scale;
    mScale.x = copied;
    mScale.y = copied;
    mScale.z = copied;
    mSegAngY = (mSegAngY + SANBO_SWAY_STEP);
    mOffset.x = 0;
    mOffset.y = 0;
    mOffset.z = 0;
    UpdateWanderYaw();
    if (GetSegmentIndex() < SANBO_SPROUT_BELOW_INDEX) {
        if (DecIfAbove0_Byte(&mTimer) == 0) {
            dActor_c *spawned = dActor_c::Spawn(SANBO_BODY, uniqueID, mPos, &mAngle, mAreaId, -1);
            if (spawned != 0) {
                mNextSegment = (daSanbo_c *)spawned;
                ChangeState(STATE_STACKED_GROWING);
                if (GetSegmentIndex() >= SANBO_LAST_INSTANT_INDEX)
                    GetHead()->mInstantSprout = 0;
            }
        }
    }
    UpdatePos(&mdCcAc_c);
    UpdateFloorAndWalls(&mWithMeshClsn);
    HandleAttacks();
    mdCcAc_c.Clear();
    mdCcAc_c.dCc_c::Update();
    if (mWithMeshClsn.IsOnGround() != 0) {
        Particle::RunningSlidingDustAt(mPos.x, mPos.y, mPos.z);
    }
    return 1;
}

int daSanbo_c::EnterKnockback() {

    if (IsActorID(this, SANBO_HEAD)) {
        dActor_c::Spawn(ACTOR_BLUE_COIN, SANBO_COIN_SPAWN_BEHAVIOR, mPos, (Vector3_16 *)0, mAreaId, -1);
    }
    UnlinkSegment();
    mPrevAngle.y = Vec3_HorzAngle(&mHitActor->mPos, &mPos);
    mSpeed.y = FX32_CONST(20);
    if (mHitActor->param1 == PLAYER_CHAR_WARIO)
        mHorzSpeed = FX32_CONST(40);
    else
        mHorzSpeed = FX32_CONST(20);
    mState = STATE_KNOCKBACK;
    return 1;
}

int daSanbo_c::UpdateKnockback() {
    struct Vector3 pos;
    Particle::System *p0;
    Particle::System *p1;
    int x;
    int y;
    int z;

    UpdatePos(&mdCcAc_c);
    if (mParticle0 != 0 && mParticle1 != 0) {
        x = mPos.x;
        z = mPos.z;
        y = mPos.y + FX32_CONST(60);
        pos.x = x;
        pos.y = y;
        pos.z = z;
        mParticle0 = Particle::System::New(mParticle0, kPtclDeathA, pos.x, pos.y, pos.z, 0, 0);
        mParticle1 =
            Particle::System::NewCleanParticle(mParticle1, kPtclDeathB, pos.x, pos.y, pos.z, 0);
        p0 = Particle::System::FromUniqueID(mParticle0);
        p1 = Particle::System::FromUniqueID(mParticle1);
        if (p0)
            p0->callbackScale = SANBO_PARTICLE_SCALE_FULL;
        if (p1)
            p1->callbackScale = SANBO_PARTICLE_SCALE_FULL;
    }
    mWithMeshClsn.UpdateDiscreteNoLava2Veneer();
    if (mWithMeshClsn.JustHitGround() != 0)
        PoofAndDestroy();
    return 1;
}

int daSanbo_c::EnterInMouth() {

    UnlinkSegment();
    mHorzSpeed = 0;
    mState = STATE_IN_MOUTH;
    return 1;
}

static inline int IsBeingEaten(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_A) != 0;
}

int daSanbo_c::UpdateInMouth() {
    if (!IsBeingEaten(this) && !IsInYoshiMouth(this))
        PoofAndDestroy();
    return 1;
}

int daSanbo_c::EnterStackedGrowing() {
    mState = STATE_STACKED_GROWING;
    return 1;
}

/* Follow the segment ahead. Once its scale reaches full size, settle. */
int daSanbo_c::UpdateStackedOnGrowingBody() {
    daSanbo_c *next = mNextSegment;

    if (!next) {
        ChangeState(STATE_LEADER);
    } else {
        int fullHeight = FX32_CONST(110);
        int scale = next->mScale.x;
        int raised = FX_MUL(scale, fullHeight);

        mPos.x = next->mPos.x;
        mPos.y = raised + mNextSegment->mPos.y;
        mPos.z = mNextSegment->mPos.z;
        mAngle.y = mNextSegment->mAngle.y;
        mSegAngY = mNextSegment->mSegAngY + SANBO_SEGMENT_PHASE;
        mOffset.x = FX_MUL(FX_SinIdx((u16)mSegAngY >> 4), SANBO_SEGMENT_RADIUS);
        mOffset.y = 0;
        mOffset.z = FX_MUL(FX_CosIdx((u16)mSegAngY >> 4), SANBO_SEGMENT_RADIUS);
        if (raised == fullHeight)
            ChangeState(STATE_STACKED);
    }
    HandleAttacks();
    mdCcAc_c.Clear();
    mdCcAc_c.dCc_c::Update();
    return 1;
}

int daSanbo_c::EnterMegaKill() {
    int rnd;

    if (IsActorID(this, SANBO_HEAD)) {
        dActor_c::Spawn(ACTOR_BLUE_COIN, SANBO_COIN_SPAWN_BEHAVIOR, mPos, 0, mAreaId, -1);
    }
    Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
    UnlinkSegment();
    mPrevAngle.y = Vec3_HorzAngle(&mHitActor->mPos, &mPos);
    rnd = RandomIntInternal(&gActorRng.value);
    mPrevAngle.y = (mPrevAngle.y + ((rnd & SANBO_WANDER_RANDOM_MASK) - DEG(90)));
    mAngle.y = (mPrevAngle.y + DEG(180));
    mSpeed.y = FX32_CONST(40);
    mHorzSpeed = FX32_CONST(10);
    mTimer = SANBO_ENTER_MEGA_KILL_TIMER_FRAMES;
    Particle::System::NewSimple(kPtclKnockAwayA, mPos.x, mPos.y + OnAimedAtWithEgg(), mPos.z);
    Particle::System::NewSimple(kPtclKnockAwayB, mPos.x, mPos.y + OnAimedAtWithEgg(), mPos.z);
    mState = STATE_MEGA_KILL;
    return 1;
}

int daSanbo_c::UpdateMegaKill() {
    if (IsActorID(this, SANBO_HEAD))
        mAngle.x = (mAngle.x - DEG(22.5));
    UpdatePos(&mdCcAc_c);
    mWithMeshClsn.UpdateDiscreteNoLava2Veneer();
    if (mWithMeshClsn.JustHitGround() || !DecIfAbove0_Byte(&mTimer))
        PoofAndDestroy();
    return 1;
}

void daSanbo_c::UpdateModelAndShadow() {
    struct Vector3 cam;
    int head;

    if (mState == STATE_MEGA_KILL) {
        head = (actorID == SANBO_HEAD);
        if (head) {
            int y;

            Vec3_Asr(&cam, &mPos, SANBO_POS_SHIFT);
            Matrix4x3_FromTranslation(&gScratchMtx, cam.x, cam.y, cam.z);

            y = OnAimedAtWithEgg() >> 3;
            Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, y, 0);
            Matrix4x3_ApplyInPlaceToRotationZXYExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);

            y = (-OnAimedAtWithEgg()) >> 3;
            Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, y, 0);
            mModel.mat4x3 = gScratchMtx;

            mMatrix.t.x = mPos.x >> 3;
            mMatrix.t.y = mPos.y >> 3;
            mMatrix.t.z = mPos.z >> 3;

            DropShadowRadHeight(mShadowModel, mMatrix, FX32_CONST(160), FX32_CONST(700), SANBO_SHADOW_ALPHA);
            return;
        }
    }

    Matrix4x3_FromRotationY(&mModel.mat4x3, mAngle.y);
    mModel.mat4x3.t.x = (mPos.x + mOffset.x) >> 3;
    mModel.mat4x3.t.y = (mPos.y + FX32_CONST(60)) >> 3;
    mModel.mat4x3.t.z = (mPos.z + mOffset.z) >> 3;

    if (mNextSegment == 0 || mState == STATE_KNOCKBACK || mState == STATE_MEGA_KILL) {
        DropShadowRadHeight(mShadowModel, mModel.mat4x3, FX32_CONST(130), FX32_CONST(700), SANBO_SHADOW_ALPHA);
    }
}

void daSanbo_c::UpdateFloorAndWalls(dBgCh_Actr *clsn) {
    Vector3 n0;
    Vector3 n1;

    clsn->UpdateDiscreteNoLava2Veneer();
    if (clsn->IsOnGround()) {
        clsn->GetFloorResult()->surface.CopyNormalTo(n0);
        if (n0.y != 0) {
            int x = FX_MUL(n0.x, mSpeed.x);
            int z = FX_MUL(n0.z, mSpeed.z);
            int dot = x + z;
            int slope = FX_Div(dot, n0.y);
            mSpeed.y = -(slope + FX32_CONST(8));
        }
    }
    if (clsn->IsOnWall()) {
        clsn->GetWallResult()->surface.CopyNormalTo(n1);
    }
}

#include "decl_Actor.h"
#include "decl_Player.h"
static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

void daSanbo_c::HandleAttacks() {
    unsigned int hitId;
    dActor_c *other;
    int radius;
    int angle;
    int index;
    s16 sine;
    int dist;
    s16 cosine;
    int dist2;
    unsigned int flags;
    int state;
    daSanbo_c *prev;
    struct Vector3 pos;
    /* Five vectors on purpose. One shared local changes this function. */
    Vector3 vv1;
    Vector3 vv2;
    Vector3 vv3;
    Vector3 vv4;
    Vector3 vv5;
    int x;
    int y;
    int z;

    if (FindEgg(mdCcAc_c) != 0 ||
        FindExplosionActor(mdCcAc_c) != 0) {
        Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
        UnlinkSegment();
        {
            if (IsActorID(this, SANBO_HEAD))
                dActor_c::Spawn(ACTOR_BLUE_COIN, SANBO_COIN_SPAWN_BEHAVIOR, mPos, 0, mAreaId, -1);
        }
        PoofAndDestroy();
        return;
    }

    hitId = mdCcAc_c.otherOwner;
    if (hitId == 0)
        return;

    other = dActor_c::FindWithID(hitId);
    if (other == 0)
        return;

    if (mState == STATE_LEADER) {
        if (IsActorID(other, ACTOR_ONIMASU)) {
            radius = mdCcAc_c.radius;
            if (Vec3_HorzDist(&mPos, &other->mPos) < radius + FX32_CONST(425)) {
                angle = Vec3_HorzAngle(&other->mPos, &mPos);
                index = (unsigned short)angle >> 4;
                sine = FX_SinIdx(index);
                dist = mdCcAc_c.radius + FX32_CONST(425);
                mPos.x = other->mPos.x + FX_MUL(dist, sine);
                cosine = FX_CosIdx(index);
                dist2 = mdCcAc_c.radius + FX32_CONST(425);
                mPos.z = other->mPos.z + FX_MUL(dist2, cosine);
            }
        }
    }

    {
        if (!IsPlayerActor(other))
            return;
    }

    flags = mdCcAc_c.hitFlags;
    if (!(flags & DCC_YOSHI_TONGUE)) {
        daPly_c *player = (daPly_c *)other;

        if (flags & DCC_FIRE) {
            x = mPos.x;
            z = mPos.z;
            y = mPos.y + FX32_CONST(60);
            pos.x = x;
            pos.y = y;
            pos.z = z;
            mParticle0 = Particle::System::New(mParticle0, kPtclDeathA, pos.x, pos.y, pos.z, 0, 0);
            mParticle1 =
                Particle::System::NewCleanParticle(mParticle1, kPtclDeathB, pos.x, pos.y, pos.z, 0);
            Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
            mHitActor = player;
            ChangeState(STATE_KNOCKBACK);
        } else if ((flags & SANBO_HIT_MASK) || player->IsOnShell() != 0 ||
                   player->mIsMetal != 0) {
            Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
            mHitActor = player;
            ChangeState(STATE_KNOCKBACK);
        } else if (mdCcAc_c.hitFlags & DCC_MEGA_CHARACTER) {
            mHitActor = player;
            player->IncMegaKillCount();
            ChangeState(STATE_MEGA_KILL);
        } else {
            state = mState;
            if (state == 0) {
                prev = mPrevSegment;
                if (prev == 0) {
                    if (mSpeed.y == 0) {
                        vv1.x = mPos.x;
                        vv1.y = mPos.y;
                        vv1.z = mPos.z;
                        player->Hurt(vv1, SANBO_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
                    }
                } else if (mSpeed.y == 0 && prev->mSpeed.y == 0) {
                    vv2.x = mPos.x;
                    vv2.y = mPos.y;
                    vv2.z = mPos.z;
                    player->Hurt(vv2, SANBO_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
                }
            } else if (state == 1) {
                if (mPrevSegment == 0) {
                    if (mWithMeshClsn.IsOnGround() != 0) {
                        vv3.x = mPos.x;
                        vv3.y = mPos.y;
                        vv3.z = mPos.z;
                        player->Hurt(vv3, SANBO_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
                    }
                } else if (mWithMeshClsn.IsOnGround() != 0 && mPrevSegment->mSpeed.y == 0) {
                    vv4.x = mPos.x;
                    vv4.y = mPos.y;
                    vv4.z = mPos.z;
                    player->Hurt(vv4, SANBO_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
                }
            } else {
                vv5.x = mPos.x;
                vv5.y = mPos.y;
                vv5.z = mPos.z;
                player->Hurt(vv5, SANBO_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
            }
        }
    }

    {
        int inMouth = (mFlags & MFLAG_YOSHI_MOUTH_A) != 0;
        if (inMouth)
            ChangeState(STATE_IN_MOUTH);
    }
}

void daSanbo_c::UpdateWanderYaw() {
    daPly_c *player = ClosestNonVanishPlayer();
    const Vector3 *target;
    int dist;
    short ang;
    int turn;

    if (player) {
        dist = Vec3_HorzDist(&mRootPos, &player->mPos);
        if (dist < FX32_CONST(1000))
            target = &player->mPos;
        else
            target = &mRootPos;
    } else {
        target = &mRootPos;
    }
    dist = Vec3_HorzDist(&mPos, target);
    ang = Vec3_HorzAngle(&mPos, target);
    ApproachLinear(mAngle.y, ang, SANBO_TURN_RATE);
    turn = CalcShyAwayAngle(dist);
    mPrevAngle.y = (mAngle.y + turn);
}

int daSanbo_c::CalcShyAwayAngle(int x) {
    if (x > FX32_CONST(400))
        return 0;
    int rate = FX_Div(FX32_CONST(4), FX32_CONST(200));
    int drop = FX_MUL(rate, x);
    s16 r = DEG(180) - drop;
    return r;
}

void daSanbo_c::PoofAndDestroy() {

    PoofDust();
    MarkForDestruction();
}

int daSanbo_c::GetSegmentIndex() {
    daSanbo_c *seg = mPrevSegment;
    int count = 0;

    if (seg == 0)
        return count;
    do {
        seg = seg->mPrevSegment;
        count = count + 1;
    } while (seg != 0);
    return count;
}

void daSanbo_c::UnlinkSegment() {
    daSanbo_c *next;
    daSanbo_c *prev;

    if (IsActorID(this, SANBO_HEAD))
        return;
    next = mNextSegment;
    prev = mPrevSegment;
    prev->mNextSegment = next;
    next = mNextSegment;
    if (next)
        next->mPrevSegment = mPrevSegment;
}

daSanbo_c *daSanbo_c::GetHead() {
    daSanbo_c *prev = mPrevSegment;

    if (prev == 0)
        return this;
    while (prev) {
        unsigned int notHead = (prev->actorID != SANBO_HEAD) ? 1u : 0u;
        if (!notHead)
            return prev;
        prev = prev->mPrevSegment;
    }
    return 0;
}

/* Constant height used by the segment particles and the head's shadow. */
int daSanbo_c::OnAimedAtWithEgg()
{
    return FX32_CONST(60);
}

/* Returns a constant. The body ignores `this`. */
int daSanbo_c::OnYoshiTryEat()
{
    return YOSHI_EAT_SWALLOW;
}

/* D1 and D0 come from the inline destructor in include/daSanbo_c.h.
 * An out-of-line body here would emit D2 and put D0 below D1. */

ModelFile gSanboHeadModelFile(ASSET_SANBO_HEAD_BMD); /* head model */
ModelFile gSanboBodyModelFile(ASSET_SANBO_BODY_BMD); /* segment model */

/* Native member pointers emit twelve descriptors in .data. The initializer
 * copies them into this runtime table as six entry/update pairs. The state
 * numbers and address-named helpers are retained reconstruction identities. */

daSanbo_c::StateFunc sSanboStates[12] = {
    &daSanbo_c::EnterStacked,        &daSanbo_c::UpdateStackedBody,          /* state 0 */
    &daSanbo_c::EnterLeader,         &daSanbo_c::UpdateLeader,               /* state 1 */
    &daSanbo_c::EnterKnockback,      &daSanbo_c::UpdateKnockback,            /* state 2 */
    &daSanbo_c::EnterInMouth,        &daSanbo_c::UpdateInMouth,              /* state 3 */
    &daSanbo_c::EnterStackedGrowing, &daSanbo_c::UpdateStackedOnGrowingBody, /* state 4 */
    &daSanbo_c::EnterMegaKill,       &daSanbo_c::UpdateMegaKill,             /* state 5 */
};
SpawnInfo<daSanbo_c> g_profile_SANBO = {
    daSanbo_c_classInit_SANBO, 0xf0, 0x5f, 0x10000002, 0x1f4000, 0x1f4000, 0x1000000, 0x1000000};
SpawnInfo<daSanbo_c> g_profile_SANBO_BODY = {daSanbo_c_classInit_SANBO_BODY,
                                             0xf1,
                                             0x60,
                                             0x10000002,
                                             0x1f4000,
                                             0x1f4000,
                                             0x1000000,
                                             0x1000000};
