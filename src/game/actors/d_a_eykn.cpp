//cpp
/* Enemy - Mr. I (EYEKUN / EYEKUN_BOSS). Not daIwante_c.
 * The small eye and the big one that holds a star turn in place and shoot
 * EYEKUN_BEAM. Circling one of them until the yaw count passes kDizzyYaw
 * makes it die. Wait, attack, and die are the three rows of
 * gEyknStates.
 *
 * deslop leftovers:
 * - daPly_c::Hurt stays a scalar extern; daPly_c.h does not declare it.
 * - PlayBank3SoundAt is the bank-3 veneer around Sound::Play. Sound::Play(NCS_SEQARC_SCENE,
 *   id, Vector3 &) is +4 a call: St_Die_Init 0xd4->0xd8, St_Attack_Main
 *   0x314->0x318, St_Die_Main (two calls) 0x3dc->0x3e4. &mCamSpacePos
 *   does not bind to Vector3 &.
 * - dActor_c::MakeVanishLuigiWorkByPtr clears cylinder +0x18 bit 2 unless the closest
 *   player's byte at +0x6fb is set. No recovered name.
 * - UpdateCircling `if (actorID == kBigMrI)` is 0x154->0x148, so it goes
 *   through IsActorID. CheckAttacks' egg test and its player test go
 *   through IsActorID and IsPlayerActor; written plainly they are each
 *   0x17c->0x170, both at once 0x17c->0x164.
 * - St_Wait_Main `mAngle.y += mHorzSpeed` is 0x44->0x48.
 * - St_Attack_Main `(u16)mAngle.x/.y/.z` is 44 words off at 0x314. The
 *   unsigned-short pun is what loads them with ldrh.
 *   Kept: `rot = mAngle;`, plain field copies in either order and
 *   a Vector3_16 copy-init -> ldrsh, 44 words off (copy-init 0x32c).
 * - St_Die_Main's blue-coin position as plain field copies is 13 words
 *   off at 0x3dc.
 * - St_Attack_Main's three aim points written off mTarget are
 *   0x314->0x32c. LookForPlayer's eye point written off the player is
 *   27 words off at 0xcc.
 * - The shadow matrix is twelve s32s. Assigning a Matrix4x3 in
 *   InitResources is 0x298->0x2b4.
 * - gEyknModelFile and gEyknDeathAnimationFile load eyekun.bmd and
 *   eyekun_dead.bca. gEyknCloseTextureSequenceFile and
 *   gEyknOpenTextureSequenceFile load the close/open BTP animations.
 *   gEyknDeathAnimationFilePtr and gEyknTextureSequenceFiles hold the
 *   readonly resource pointers. gAbukuModelFile is ov002's shared
 *   sleep-bubble model.
 * - gCurrentSublevel is the current sublevel. 0x2e maps through
 *   SUBLEVEL_LEVEL_TABLE to course 19, which is not BBH's entrance
 *   (that is sublevel 0xc). On 0x2e the kill is entered in the death
 *   table; otherwise the eye is only marked for destruction.
 * - Both registry profiles, native state descriptors and readonly resource
 *   pointer tables are compiler-owned alongside the existing initializer.
 *
 * daEykn_c_classInit_EYEKUN_BOSS (daEykn_c_classInit_EYEKUN_BOSS) and daEykn_c_classInit_EYEKUN
 * (daEykn_c_classInit_EYEKUN) are reconstructed names (RTTI daEykn_c, the two registry
 * profiles); retail does not store them. Historical aliases: BigMrI_Spawn
 * and MrI_Spawn. Each hand-called fBase_c::operator new(536) + the inherited
 * dActor_c ctor + this class's vtable store + the four member subobjects in
 * field order (dExtAnmModel_c, dExtAnmTexPat_c, dExtShadowModel_c, dCcAcPos_c).
 * daEykn_c has no user-declared constructor, so both factories are now
 * `new daEykn_c()`. This TU keeps `#pragma defer_codegen off`, so emission
 * follows source order (ROM-ascending); the two factories append after
 * InitResources, in ROM order.
 */

#pragma defer_codegen off

#include "daEykn_c.h"
#include "Sublevel.h"
#include "sound_data.h"
#include "ParticleIds.h"
#include "common.h"
#include "types.h"
#include "SpawnInfo.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "Sound.h"
#include "Particle__System.h"
#include "dBgCh_Gnd.h"
#include "nitro/fx/fx.h"
#include "math/Approach.h"
#include "math/MtxStack.h"
#include "nitro/fx/fx_trig.h"
#include "math/CalcLib.h"

/* daEykn_c::mSubState outside the death state: the two blinks before a shot. */
#define BLINK_STEP_IDLE 0
#define BLINK_STEP_CLOSE_1 1
#define BLINK_STEP_OPEN_1 2
#define BLINK_STEP_WAIT_OPEN_1 3
#define BLINK_STEP_CLOSE_2 4
#define BLINK_STEP_OPEN_2 5
#define BLINK_STEP_WAIT_OPEN_2 6
#define BLINK_STEP_DONE 7

/* daEykn_c::mSubState in the death state. */
#define DIE_STEP_WOBBLE 0
#define DIE_STEP_PLAY_ANIM 1
#define DIE_STEP_SHRINK 2
#define DIE_STEP_DESPAWN 3

/* gEyknStates indices: the state SetState installs. */
#define STATE_WAIT 0
#define STATE_ATTACK 1
#define STATE_DIE 2

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_CLIP_BEHAVIOR 0x1

#define EYKN_SHADOW_SCALE 0xb4 /* shadow radius per 1.0 of scale */
#define EYKN_SHADOW_ALPHA 0xf
#define EYKN_DEATH_SPIN_ACCEL 300
#define EYKN_DEATH_SPIN_TURN 131070 /* the spin counter wraps at this value, a sound plays on each wrap */
#define EYKN_DEATH_PTCL_SCALE 0x7fff
#define EYKN_WOBBLE_DECAY 0x1b
#define EYKN_SHRINK_TARGET 0xa4
#define EYKN_SHRINK_STEP 0xa4
#define EYKN_BODY_RADIUS_SCALE 0x55 /* collision radius per 1.0 of scale */
#define EYKN_PARAM_MASK 0xf /* param1's low nibble: the star id */
#define EYKN_STAR_SPAWN_KIND 4 /* howToSpawnStar */
#define EYKN_STAR_MARKER 2 /* markerType */
#define EYKN_DEATH_SPIN_SPEED 0x2500
#define EYKN_WOBBLE_AMP 0x500
#define EYKN_SHOT_DELAY 83
#define EYKN_UNUSED_TIMER_START 0xf0
#define EYKN_LEVEL_OUT_STEP 0x320
#define EYKN_TURN_SPEED 0xc8
#define EYKN_NUM_TEXTURE_SEQUENCES 2 /* close and open */


ModelFile gEyknModelFile(0x02f7);                 // EYEKUN_BMD
TexSeqFile gEyknCloseTextureSequenceFile(0x02f8); // EYEKUN_CLOSE_BTP
TexSeqFile gEyknOpenTextureSequenceFile(0x02fb);  // EYEKUN_OPEN_BTP
AnimFile gEyknDeathAnimationFile(0x02f9);         // EYEKUN_DEAD_BCA

/* Native member pointers produce the six constant descriptors and initialize
 * the wait/attack/die rows in BSS. Names describe their consumers; the ROM
 * preserves neither these variable names nor the original source spelling. */

daEykn_c::State gEyknStates[3] = {
    {&daEykn_c::St_Wait_Init, &daEykn_c::St_Wait_Main},
    {&daEykn_c::St_Attack_Init, &daEykn_c::St_Attack_Main},
    {&daEykn_c::St_Die_Init, &daEykn_c::St_Die_Main},
};

extern "C" {
int AngleDiff(int a, int b);

/* Sine and cosine pairs indexed by (angle >> 4) * 2. */
extern s8 gCurrentSublevel; /* current sublevel id */
extern ModelFile gAbukuModelFile; /* sleep-bubble model, out of ov002 */
extern SharedFilePtr *const gEyknTextureSequenceFiles[2] = {&gEyknCloseTextureSequenceFile,
                                                            &gEyknOpenTextureSequenceFile};
extern SharedFilePtr *const gEyknDeathAnimationFilePtr = &gEyknDeathAnimationFile;
}

/* Debug-table actor ids, and the thresholds this file compares against. */
enum {
    kYoshiEgg = 9,
    kPlayer = 0xbf,
    kSmallMrI = 0x106,
    kBigMrI = 0x107,
    kMrIBeam = 0x108,
    kBlueCoin = 0x122,
    kCircleFrames = 0x2e,
    kDizzyYaw = 0x17fff,
    kBigTurnLimit = 0x190,
    kSmallTurnLimit = 0x320,
    kWatchFov = 0x190,
    kWatchRange = 0x5dc000,
    kKillHit = 0x40000,
    kDeathPtcl0 = 0x13a,
    kDeathPtcl1 = 0x13b
};

daEykn_c::~daEykn_c()
{
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

/* Accumulates the yaw the eye turns while following a player around it in one
 * direction. Turning the other way, or too slowly, for 0x2e frames starts the
 * count again. Returns 1 once the count passes 0x17fff: the eye is dizzy. */
int daEykn_c::UpdateCircling()
{
    int delta;
    int limit;

    delta = (short)(mAngle.y - mTurnRefAngleY);
    if (IsActorID(this, kBigMrI))
        limit = kBigTurnLimit;
    else
        limit = kSmallTurnLimit;

    if (delta > limit) {
        if (mCircleAngle >= 0) {
            mCircleAngle += delta;
            mCircleTimer = kCircleFrames;
        } else {
            if (mCircleTimer == 0)
                mCircleAngle = 0;
            DecIfAbove0_Byte(&mCircleTimer);
        }
    } else if (delta < -limit) {
        if (mCircleAngle <= 0) {
            mCircleAngle += delta;
            mCircleTimer = kCircleFrames;
        } else {
            if (mCircleTimer == 0)
                mCircleAngle = 0;
            DecIfAbove0_Byte(&mCircleTimer);
        }
    } else {
        if (mCircleTimer == 0)
            mCircleAngle = 0;
        DecIfAbove0_Byte(&mCircleTimer);
    }

    if (mCircleAngle > kDizzyYaw || mCircleAngle < -kDizzyYaw) {
        mCircleAngle = 0;
        mCircleTimer = kCircleFrames;
        return 1;
    }
    return 0;
}

/* Steps the eye's texture animation through two identical blinks: steps 1-3
 * and steps 4-6 each play the gEyknCloseTextureSequenceFile sequence, then the
 * gEyknOpenTextureSequenceFile sequence. Step 7 resets to 0 and returns 1, one call
 * after the second blink finishes. */
int daEykn_c::UpdateEyeAnim()
{
    switch (mSubState) {
    case BLINK_STEP_IDLE:
        return 0;
    case BLINK_STEP_CLOSE_1:
    case BLINK_STEP_CLOSE_2:
        mTextureSequence.SetFile(*(BTP_File *)gEyknCloseTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        mTextureSequence.SetFlags(ANIM_PLAY_ONCE);
        mTextureSequence.speed = FX32_ONE;
        mTextureSequence.currFrame = 0;
        mSubState++;
        /* fall through */
    case BLINK_STEP_OPEN_1:
    case BLINK_STEP_OPEN_2:
        if (mTextureSequence.Finished() != 0) {
            mTextureSequence.SetFile(*(BTP_File *)gEyknOpenTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE,
                                     0);
            mTextureSequence.SetFlags(ANIM_PLAY_ONCE);
            mTextureSequence.speed = FX32_ONE;
            mTextureSequence.currFrame = 0;
            mSubState++;
        }
        mTextureSequence.Advance();
        return 0;
    case BLINK_STEP_WAIT_OPEN_1:
    case BLINK_STEP_WAIT_OPEN_2:
        if (mTextureSequence.Finished() != 0)
            mSubState++;
        mTextureSequence.Advance();
        return 0;
    case BLINK_STEP_DONE:
        mSubState = BLINK_STEP_IDLE;
        return 1;
    default:
        return 0;
    }
}

void daEykn_c::ResetEyeAnim()
{
    mTextureSequence.SetFile(*(BTP_File *)gEyknCloseTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mTextureSequence.SetFlags(ANIM_PLAY_ONCE);
    mTextureSequence.speed = FX32_ONE;
    mTextureSequence.currFrame = 0;
    mSubState = BLINK_STEP_IDLE;
}

/* Starts the blink that ends in a shot. Returns 0 if one is already running. */
int daEykn_c::StartEyeAnim()
{
    if (mSubState == BLINK_STEP_IDLE) {
        mSubState++;
        return 1;
    }

    return 0;
}

/* Watches for the closest visible player within range, inside the eye's
 * field of view and with a clear line of sight, and starts the attack. */
void daEykn_c::LookForPlayer()
{
    daPly_c *p = ClosestNonVanishPlayer();
    if (p == 0)
        return;
    if (Vec3_Dist(&mPos, &p->mPos) > kWatchRange)
        return;
    if (AngleDiff(Vec3_HorzAngle(&mPos, &p->mPos), mAngle.y) > kWatchFov)
        return;
    int px = p->mPos.x;
    int pz = p->mPos.z;
    int py = p->mPos.y + FX32_CONST(140);
    Vector3 v;
    v.x = px;
    v.y = py;
    v.z = pz;
    if (DetectRaycastClsn(v, mPos, false) != 0)
        return;
    mTarget = p;
    mCircleTimer = kCircleFrames;
    SetState(STATE_ATTACK);
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == kPlayer;
}

/* An egg (actor 9) or an explosion kills the eye. A player (actor 0xbf)
 * touching it is hurt, unless hit flag 0x40000 is set, which kills the eye
 * with particle systems kDeathPtcl0 and kDeathPtcl1 attached. */
void daEykn_c::CheckAttacks()
{
    dActor_c *egg = FindEgg(mdCcAcPos_c);
    if ((egg != 0 && IsActorID(egg, kYoshiEgg)) || FindExplosionActor(mdCcAcPos_c) != 0) {
        Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
        SetState(STATE_DIE);
        return;
    }

    if (mdCcAcPos_c.otherOwner == 0) return;

    daPly_c *f = static_cast<daPly_c *>(FindWithID(mdCcAcPos_c.otherOwner));
    if (f == 0) return;

    if (!IsPlayerActor(f))
        return;

    if (mdCcAcPos_c.hitFlags & kKillHit) {
        mParticleID0 =
            Particle::System::New(mParticleID0, kDeathPtcl0, mPos.x, mPos.y, mPos.z, 0, 0);
        mParticleID1 = Particle::System::NewCleanParticle(mParticleID1, kDeathPtcl1, mPos.x, mPos.y,
                                                          mPos.z, 0);
        SetState(STATE_DIE);
        return;
    }

    Vector3 hv;
    hv.x = mPos.x;
    hv.y = mPos.y;
    hv.z = mPos.z;
    f->Hurt(hv, 2, FX32_CONST(12), 1, 0, 1); /* second argument: hurt strength, above 1 plays the damage voice */
}

void daEykn_c::UpdateModelTransform()
{
    Matrix4x3_FromRotationXYZExt(&mAnmModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;
    mShadowMat.t.x = mPos.x >> 3;
    mShadowMat.t.y = mPos.y >> 3;
    mShadowMat.t.z = mPos.z >> 3;
    DropShadowRadHeight(mShadowModel, mShadowMat, mScale * EYKN_SHADOW_SCALE, mShadowHeight, EYKN_SHADOW_ALPHA);
}

/* State 2 exec: spin with a wobble, play the death animation, shrink to scale
 * 0xa4, then despawn, spawning actor 0x122 (small one) or releasing the star
 * (big one). */
int daEykn_c::St_Die_Main()
{
    u32 id0;

    ApproachLinear(mHorzSpeed, mDeathSpinSpeed, EYKN_DEATH_SPIN_ACCEL);
    mAngle.y = (mAngle.y + mHorzSpeed);
    mDeathSpinAngle += mHorzSpeed;
    if (mDeathSpinAngle / EYKN_DEATH_SPIN_TURN != 0) {
        PlayBank3SoundAt(NCS_SE_SCT_EYE_ROLL, &mCamSpacePos);
    }
    mDeathSpinAngle %= EYKN_DEATH_SPIN_TURN;

    id0 = mParticleID0;
    if (id0 != 0 && mParticleID1 != 0) {
        Particle::System *p0;
        Particle::System *p1;
        mParticleID0 = Particle::System::New(id0, kDeathPtcl0, mPos.x, mPos.y, mPos.z, 0, 0);
        mParticleID1 = Particle::System::NewCleanParticle(mParticleID1, kDeathPtcl1, mPos.x, mPos.y,
                                                          mPos.z, 0);
        p0 = Particle::System::FromUniqueID(mParticleID0);
        p1 = Particle::System::FromUniqueID(mParticleID1);
        if (p0 != 0) {
            p0->callbackScale = EYKN_DEATH_PTCL_SCALE;
        }
        if (p1 != 0) {
            p1->callbackScale = EYKN_DEATH_PTCL_SCALE;
        }
    }

    switch (mSubState) {
    case DIE_STEP_WOBBLE: {
        s16 sinv = FX_SinIdx(mWobblePhase >> 4);
        mAngle.x = (FX_MUL(mWobbleAmp, sinv));
        mWobblePhase = ((s16)mWobblePhase + DEG(315));
        ApproachLinear(mWobbleAmp, 0, EYKN_WOBBLE_DECAY);
        if (DecIfAbove0_Byte(&mSubTimer) == 0) {
            mSubState++;
        }
        break;
    }
    case DIE_STEP_PLAY_ANIM:
        mAnmModel.Advance();
        if (mAnmModel.Finished() != 0) {
            mSubState++;
        }
        break;
    case DIE_STEP_SHRINK: {
        int scale;
        if (ApproachLinear(mScale, EYKN_SHRINK_TARGET, EYKN_SHRINK_STEP) != 0) {
            mSubState++;
        }
        scale = mScale;
        dActor_c::mScale.x = scale;
        dActor_c::mScale.y = scale;
        dActor_c::mScale.z = scale;
        if (IsActorID(this, kSmallMrI)) {
            mdCcAcPos_c.radius = mScale * EYKN_BODY_RADIUS_SCALE;
        } else {
            if (IsActorID(this, kBigMrI)) {
                mdCcAcPos_c.radius = mScale * EYKN_BODY_RADIUS_SCALE;
            }
        }
        break;
    }
    case DIE_STEP_DESPAWN: {
        if (IsActorID(this, kSmallMrI)) {
            /* Plain field copies are 13 words off. */
            int yadj, zcopy, y, z, x;
            Vector3 pos;
            y = mPos.y;
            z = mPos.z;
            yadj = FX32_CONST(120);
            yadj = y + yadj;
            zcopy = z;
            x = mPos.x;
            pos.x = x;
            pos.z = zcopy;
            pos.y = yadj;
            Spawn(kBlueCoin, 2, pos, 0, mAreaId, -1); /* spawnParam */
            PoofDust();
        } else {
            if (IsActorID(this, kBigMrI)) {
                unsigned char star = (param1 & EYKN_PARAM_MASK);
                UntrackAndSpawnStar(mStarTrackID, star, mPos, EYKN_STAR_SPAWN_KIND);
                Particle::System::NewSimple(kPtclTriplePoofA, mPos.x, mPos.y, mPos.z);
                Particle::System::NewSimple(kPtclTriplePoofB, mPos.x, mPos.y, mPos.z);
                Particle::System::NewSimple(kPtclTriplePoofC, mPos.x, mPos.y, mPos.z);
            }
        }
        PlayBank3SoundAt(NCS_SE_SCT_ENEMYDOWN, &mCamSpacePos);
        if (gCurrentSublevel == SUBLEVEL_EX_L_MAP) {
            KillAndTrackInDeathTable();
        } else {
            MarkForDestruction();
        }
        break;
    }
    }
    return 1;
}

/* State 2 init: spin on in the direction of the last turn. */
int daEykn_c::St_Die_Init()
{
    short diff = mAngle.y - mTurnRefAngleY;
    mHorzSpeed = diff;
    if (mHorzSpeed > 0)
        mDeathSpinSpeed = EYKN_DEATH_SPIN_SPEED;
    else
        mDeathSpinSpeed = -EYKN_DEATH_SPIN_SPEED;
    mAnmModel.SetAnim((BCA_File *)gEyknDeathAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.SetFlags(ANIM_PLAY_ONCE);
    mAnmModel.speed = FX32_CONST(2.5);
    mAnmModel.currFrame = 0;
    mSubState = DIE_STEP_WOBBLE;
    mSubTimer = kCircleFrames;
    mWobblePhase = 0;
    PlayBank3SoundAt(NCS_SE_SCT_EYE_ROLL, &mCamSpacePos);
    mFlags &= ~MFLAG_CLIP_BEHAVIOR;
    mStateID = STATE_DIE;
    mWobbleAmp = EYKN_WOBBLE_AMP;
    return 1;
}

/* State 1 exec: turn toward the target, blink and fire a bullet (actor 0x108)
 * each time the blink reaches step 7, and fall back to waiting when the target
 * leaves range, vanishes or goes behind terrain. The three aim points
 * are built through locals; written off mTarget the function grows
 * 0x314->0x32c. */
int daEykn_c::St_Attack_Main()
{
    Vector3_16 rot;
    Vector3 target1;
    Vector3 target2;
    Vector3 pos;
    Vector3 target3;
    s16 ang;

    {
        daPly_c *pl;
        s32 py;
        s32 pz;
        s32 yoff;

        pl = mTarget;
        py = pl->mPos.y;
        pz = pl->mPos.z;
        yoff = py + FX32_CONST(120);
        target1.x = pl->mPos.x;
        target1.y = yoff;
        target1.z = pz;
    }

    Vec3_HorzAngle(&mPos, &target1);
    ang = Vec3_VertAngle(&mPos, &target1);
    UpdateAngle(mAngle.x, ang, 2, DEG(4.395)); /* third argument of UpdateAngle */
    ang = Vec3_HorzAngle(&mPos, &target1);
    UpdateAngle(mAngle.y, ang, 2, DEG(12.634)); /* third argument of UpdateAngle */

    if ((s16)(mAngle.y - mTurnRefAngleY) == 0) {
        if (DecIfAbove0_Byte(&mShotTimer) == 0 && StartEyeAnim() != 0)
            mShotTimer = EYKN_SHOT_DELAY;
        mUnusedTimer = EYKN_UNUSED_TIMER_START;
    }

    if (mSubState == BLINK_STEP_DONE) {
        daPly_c *pl2;
        s32 py2;
        s32 pz2;
        s32 yoff2;

        pl2 = mTarget;
        py2 = pl2->mPos.y;
        pz2 = pl2->mPos.z;
        yoff2 = py2 + FX32_CONST(75);
        target2.x = pl2->mPos.x;
        target2.y = yoff2;
        target2.z = pz2;

        {
            s32 px;
            s32 pz;
            s32 scale;
            s32 round;
            s16 s;
            int param;

            px = mPos.x;
            scale = FX32_CONST(80.0);
            pos.x = px;
            pos.y = mPos.y;
            pz = mPos.z;
            round = 0x800; /* local `round`, the ring size argument below */
            pos.z = pz;

            {
                /* ldrh. A (u16) cast is 44 words off. */
                unsigned short rx = *(unsigned short *)&mAngle.x;
                unsigned short ry = *(unsigned short *)&mAngle.y;
                rot.y = ry;
                rot.x = rx;
                unsigned short rz = *(unsigned short *)&mAngle.z;
                rot.z = rz;
            }

            s = FX_SinIdx((u16)mAngle.y >> 4);
            pos.x = px + (s32)(((s64)s * scale + round) >> 12);

            s = FX_CosIdx((u16)mAngle.y >> 4);
            pos.z = pz + (s32)(((s64)s * scale + round) >> 12);

            rot.x = Vec3_VertAngle(&pos, &target2);

            if (IsActorID(this, kBigMrI))
                param = 1;
            else
                param = 0;
            Spawn(kMrIBeam, param, pos, &rot, mAreaId, -1);
            PlayBank3SoundAt(NCS_SE_SCT_EYE_SHOT, &mCamSpacePos);
            mCircleTimer = kCircleFrames;
            mUnusedTimer = EYKN_UNUSED_TIMER_START;
            mShotTimer = EYKN_SHOT_DELAY;
            mCircleAngle = 0;
            ResetEyeAnim();
        }
    }

    UpdateEyeAnim();

    {
        daPly_c *p3;
        s32 y3;
        s32 z3;
        s32 yoff3;

        p3 = mTarget;
        y3 = p3->mPos.y;
        z3 = p3->mPos.z;
        yoff3 = y3 + FX32_CONST(140);
        target3.x = p3->mPos.x;
        target3.y = yoff3;
        target3.z = z3;
    }

    if (UpdateCircling() != 0) {
        SetState(STATE_DIE);
    } else if (Vec3_Dist(&mPos, &target1) > kWatchRange) {
        SetState(STATE_WAIT);
    } else if (mTarget->mIsVanish != 0) {
        SetState(STATE_WAIT);
    } else if (DetectRaycastClsn(target3, mPos, false) != 0) {
        SetState(STATE_WAIT);
    }

    CheckAttacks();
    return 1;
}

int daEykn_c::St_Attack_Init()
{
    mUnusedTimer = EYKN_UNUSED_TIMER_START;
    mShotTimer = 0;
    mCircleAngle = 0;
    mStateID = STATE_ATTACK;
    ResetEyeAnim();
    return 1;
}

/* State 0 exec: level out, keep turning, and look for a player. */
int daEykn_c::St_Wait_Main()
{
    ApproachLinear(mAngle.x, 0, EYKN_LEVEL_OUT_STEP);
    mAngle.y = mAngle.y + mHorzSpeed;
    LookForPlayer();
    CheckAttacks();
    return 1;
}

/* State 0 init: drift on in the direction of the last turn. */
int daEykn_c::St_Wait_Init()
{
    short v = mAngle.y - mTurnRefAngleY;
    if (v >= 0) mHorzSpeed = EYKN_TURN_SPEED;
    else mHorzSpeed = -EYKN_TURN_SPEED;
    ResetEyeAnim();
    mTarget = 0;
    mStateID = STATE_WAIT;
    return 1;
}

void daEykn_c::RunState()
{
    (this->*mState->exec)();
}

void daEykn_c::RunStateInit()
{
    (this->*mState->init)();
}

void daEykn_c::SetState(int state)
{
    mState = &gEyknStates[state];
    RunStateInit();
}

s32 daEykn_c::CleanupResources()
{
    UnloadBlueCoinModel();
    gAbukuModelFile.Release();
    gEyknModelFile.Release();
    for (s32 i = 0; i < EYKN_NUM_TEXTURE_SEQUENCES; ++i) {
        gEyknTextureSequenceFiles[i]->Release();
    }
    gEyknDeathAnimationFilePtr->Release();
    return 1;
}

/* daEykn_c::OnPendingDestroy -- vtable slot 12. The ROM body is empty: the
 * override exists only to occupy the slot. */
void daEykn_c::OnPendingDestroy()
{
}

int daEykn_c::Render()
{
    mTextureSequence.Update(mAnmModel.data);
    /* Not &mScale: daEykn_c's own s32 mScale hides dActor_c's vector. */
    mAnmModel.Render(&this->dActor_c::mScale);
    return 1;
}

int daEykn_c::Behavior()
{
    RunState();
    MakeVanishLuigiWorkByPtr(&mdCcAcPos_c);
    mTurnRefAngleY = mAngle.y;
    mdCcAcPos_c.Clear();
    mdCcAcPos_c.Update();
    UpdateModelTransform();
    return 1;
}

s32 daEykn_c::InitResources()
{
    BMD_File *bmd;
    LoadBlueCoinModel();

    dExtSimpleModel_c::LoadFile(gAbukuModelFile);
    bmd = dExtSimpleModel_c::LoadFile(gEyknModelFile);
    (&mAnmModel)->SetFile(bmd, 1, 1);

    int i;
    for (i = 0; i < EYKN_NUM_TEXTURE_SEQUENCES; i++) {
        SharedFilePtr *seq = gEyknTextureSequenceFiles[i];
        dExtAnmTexPat_c::LoadFile(*seq);
        BMD_File *bmd2 = (BMD_File *)gEyknModelFile.filePtr;
        BTP_File *btp = (BTP_File *)seq->filePtr;
        dExtAnmTexPat_c::Prepare(*bmd2, *btp);
    }

    dExtFrameCtrl_c::LoadFile(*gEyknDeathAnimationFilePtr);

    if (!mShadowModel.InitCylinder())
        return 0;

    if (IsActorID(this, kSmallMrI)) {
        Vector3 v;
        v.x = 0;
        v.y = -FX32_CONST(75);
        v.z = 0;
        mdCcAcPos_c.Init(this, v, FX32_CONST(85), FX32_CONST(150), DCC_CHAR_PROJECTILE | DCC_ENEMY, DCC_EGG | DCC_FIRE);
        dActor_c::mScale.x = FX32_ONE;
        dActor_c::mScale.y = FX32_ONE;
        dActor_c::mScale.z = FX32_ONE;
        mScale = FX32_CONST(1.0);
    } else {
        if (IsActorID(this, kBigMrI)) {
            Vector3 v;
            v.x = 0;
            v.y = -FX32_CONST(150);
            v.z = 0;
            mdCcAcPos_c.Init(this, v, FX32_CONST(170), FX32_CONST(300), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
            dActor_c::mScale.x = FX32_CONST(2);
            dActor_c::mScale.y = FX32_CONST(2);
            dActor_c::mScale.z = FX32_CONST(2);
            mScale = FX32_CONST(2.0);
            {
                unsigned char starID = (param1 & EYKN_PARAM_MASK);
                mStarTrackID = TrackStar(starID, EYKN_STAR_MARKER);
            }
        }
    }

    mVertAccel = 0;
    mTerminalVelocity = 0;
    SetState(STATE_WAIT);

    mAnmModel.SetAnim((BCA_File *)gEyknDeathAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);

    mAnmModel.speed = FX32_ONE;
    mTextureSequence.SetFile(*(BTP_File *)gEyknCloseTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);

    mTextureSequence.speed = FX32_ONE;
    mTarget = 0;
    mCircleTimer = kCircleFrames;

    mShadowMat = IDENTITY_MATRIX4X3;

    dBgCh_Gnd ray;
    ray.SetObjAndPos(mPos, this);
    int y;
    if (ray.DetectClsn()) {
        y = (mPos.y - ray.clsnY) + FX32_CONST(30);
    } else {
        y = FX32_CONST(300);
    }
    mShadowHeight = y;
    UpdateModelTransform();

    return 1;
}

daEykn_c *daEykn_c_classInit_EYEKUN_BOSS() {
    return new daEykn_c();
}

daEykn_c *daEykn_c_classInit_EYEKUN() {
    return new daEykn_c();
}

extern "C" {
SpawnInfo<daEykn_c> g_profile_EYEKUN = {
    daEykn_c_classInit_EYEKUN, 0x106, 0x78, 0x10000003, 0, 0x5f000, 0x1000000, 0xbb8000};
SpawnInfo<daEykn_c> g_profile_EYEKUN_BOSS = {
    daEykn_c_classInit_EYEKUN_BOSS, 0x107, 0x79, 0x10000003, 0, 0xbe000, 0x1000000, 0xbb8000};
}
