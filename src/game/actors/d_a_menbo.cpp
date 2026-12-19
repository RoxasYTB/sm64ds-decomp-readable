//cpp
/* daMenbo_c -- Skeeter, the water strider on the lake.
 *
 * defer_codegen is off, so the bodies are
 * ROM-ascending. No optimization pragma: the file used to compile with
 * opt_strength_reduction off for the sake of UpdateLegRipples alone, whose
 * ripple loop carried a hand-reduced `idx += 3` accumulator. Written as the
 * real `for (i = 0; i < 4; ++i)` with the bone index spelled `6 + i * 3`, the
 * loop reproduces with strength reduction on and the other 24 functions never
 * needed it (measured: with the pragma gone and the accumulator kept, that one
 * function is 0x124 against the ROM's 0x120).
 */

#pragma defer_codegen off

#include "common.h"
#include "daMenbo_c.h"
#include "dBgCh_Gnd.h"
#include "dBgCh_Lin.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "dExtFrameCtrl_c.h"
#include "math/Approach.h"
#include "Particle__System.h"
#include "nitro/fx/fx.h"
#include "LevelRng.h"
#include "math/MtxStack.h"
#include "sound_data.h"
#include "Sublevel.h"
#include "enemy_death_ids.h"
#include "GameMode.h"

#define MENBO_TUMBLE_KICKED 3 /* mDeathTumble after a kick-type hit: it spins onto its back while it dies */

#define MENBO_HURT_DAMAGE 2  /* second argument of daPly_c::Hurt for this actor's attacks */
#define MENBO_EXTRA_COIN_COUNT 2  /* mExtraCoinCount: SpawnCoin drops this plus one coins */

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define MENBO_ST_PATROL_MAIN_TURN_TIMER_FRAMES 10
#define MENBO_ST_PATROL_MAIN_SPEED_HOLD_TIMER_FRAMES 30
#define MENBO_ST_PATROL_INIT_WANDER_TIMER_FRAMES 50
#define MENBO_ST_WATER_CHASE_MAIN_TURN_TIMER_FRAMES 8

/* Positions are shifted right by this to build a model or shadow matrix translation. */
#define MENBO_POS_SHIFT 3
#define MENBO_RIPPLE_PARTICLE 0xea /* particle id of the ripple under each of its four legs */
#define MENBO_NUM_LEGS 4 /* mRippleParticles entries, one per leg */
#define MENBO_LEG_FIRST_JOINT 6 /* joint of the first leg; the others follow every 3 joints */
#define MENBO_LEG_JOINT_STRIDE 3
#define MENBO_IDLE_LOOP_FRAME 0x3b /* idle animation frame from which mAnimLoops counts */
#define MENBO_IDLE_MAX_LOOPS 2 /* idle animation loops before it starts patrolling */
#define MENBO_STEP_FRAME_MASK 0xf /* the patrol step sound plays when the frame is a multiple of 16 */
#define MENBO_HEADING_RAND_MASK 3 /* random 0..3 steps of 0x1000 angle units (22.5 degrees), subtracted from MENBO_HEADING_BIAS */
#define MENBO_HEADING_BIAS 0x1800 /* angle units (33.75 degrees) added to the heading when it turns away */
#define MENBO_WANDER_RAND_MASK 0x3f /* wander timer after a heading change: (roll + 50) masked to 0..63 frames */
#define MENBO_PATROL_LOOP_FRAME 0x10 /* patrol animation frame from which mAnimLoops counts */
#define MENBO_PATROL_MAX_LOOPS 0x1e /* patrol animation loops before it goes back to idle */
#define MENBO_CHASE_WANDER_FRAMES 30 /* mWanderTimer while it chases a target */
#define MENBO_WATER_JITTER_A_MASK 3 /* random 0..3 quarter turns added to the heading in water */
#define MENBO_WATER_JITTER_B_MASK 7 /* random 0..7 steps of an eighth of a turn added next */
#define MENBO_WATER_STATE_RAND_MASK 0x1f /* random 0..31 frames added to MENBO_WATER_STATE_MIN_FRAMES */
#define MENBO_WATER_STATE_MIN_FRAMES 150 /* mStateTimer minimum in the water-rest state */
#define MENBO_WATER_SWIM_FRAME 4 /* water chase animation frame from which it swims at speed 25, and on which the splash sound plays */
#define MENBO_WATER_MAX_LOOPS 0x14 /* water chase animation loops before it goes back to rest */
#define MENBO_KILL_MODE 3 /* last argument of UpdateKillByInvincibleChar */
#define MENBO_WMCLSN_MODE 2 /* UpdateWMClsn's second argument */
#define MENBO_SPAWN_HEADING_MASK 0xf /* random 0..15 steps of 0x1000 angle units for the spawn heading */

/* Collider masks: hit flags this actor reacts to / tests for (see DCC_* in dCc_c.h). */
#define MENBO_VULN_FLAGS (DCC_MEGA_CHARACTER | DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_YOSHI_TONGUE | DCC_FIRE | 0x30800)

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_OFF_SCREEN 0x8
#define MFLAG_YOSHI_MOUTH_B 0x40000


/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191

struct BMD_File;
struct BCA_File;

extern "C" void Vec3_Lsl(Vector3 *out, const Vector3 *in, int n);
extern "C" void Vec3_Asr(void *dst, void *src, int n);
/* local extern: CalcLib.h clashes with this TU's C Vec3_Asr (void *) and Vec3_Lsl (non-const source) */
extern "C" int Vec3_Dist(const VecFx32 *a, const VecFx32 *b);
/* local extern: CalcLib.h clashes with this TU's C Vec3_Asr (void *) and Vec3_Lsl (non-const source) */
extern "C" int Vec3_HorzDist(const Vector3 *a, const Vector3 *b);
/* local extern: CalcLib.h clashes with this TU's C Vec3_Asr (void *) and Vec3_Lsl (non-const source) */
extern "C" s16 Vec3_HorzAngle(const Vector3 *v0, const Vector3 *v1);
extern "C" int AngleDiff(int a, int b);
extern "C" int ApproachAngle(s16 *cur, s16 target, int divisor, int band, int maxStep);
extern "C" u16 DecIfAbove0_Short(u16 *p);
extern "C" int RandomIntInternal(int *seed);
void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *pos);

int SurfaceInfo_TestFlag0x20(int *p);
extern "C" int dBgCh_Actr_IsOnCeiling(dBgCh_Actr *clsn);

extern int gLevelMinY;
extern unsigned char gGameMode;
extern signed char gCurrentSublevel;
extern int gWaterHeight;

/* Cylinder offset (0, 0x1e000, 0): a POD twin, since a Vector3 global
 * would carry its constructor into .bss. */
struct MenboCylinderOffset {
    fx32 x, y, z;
};
extern MenboCylinderOffset sMenboCylinderOffset;
/* 8-byte file handles: filePtr is the loaded file. */
extern AnimFile gMenboMove2AnimationFile;  /* patrol anim, file 0x3a1 */
extern AnimFile gMenboMove1AnimationFile;  /* water-chase anim, file 0x3a0 */
extern AnimFile gMenboWait1AnimationFile;  /* water-rest anim, file 0x3a2 */
extern AnimFile gMenboWait2AnimationFile;  /* idle anim, file 0x3a3 */
extern ModelFile gMenboModelFile; /* model, file 0x39f */
/* Each node is the (entry, update) PMF pair the Behavior installs.
 * e4 idle, f4 water chase, 504 water rest, 514 patrol. */
extern daMenbo_c::StateFn sIdleState[2];
extern daMenbo_c::StateFn sWaterChaseState[2];
extern daMenbo_c::StateFn sWaterRestState[2];
extern daMenbo_c::StateFn sPatrolState[2];

/* dActor_c::mFlags bit 0x08 is written by the framework while the actor is
 * off screen. Actor ID 0xbf is PLAYER. gGameMode is the current game
 * mode. These int-returning predicates are what make the ROM materialize
 * 0/1 before testing it. */
static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

static inline int IsGameMode(int mode) {
    return gGameMode == mode;
}

daMenbo_c::~daMenbo_c()
{
}

/* One ripple under each of four leg bones. Skipped while the actor is off
 * screen. Bone matrices are transforms[6], [9], [12] and [15], multiplied
 * by the model matrix; the ripple sits on the water line. */
void daMenbo_c::UpdateLegRipples() {
    int zero;
    int sh;
    int i;
    Matrix4x3 *src;
    unsigned int id;

    if (IsOffScreen(this))
        return;

    src = &mAnmModel.mat4x3;
    zero = 0;
    sh = MENBO_POS_SHIFT;
    id = MENBO_RIPPLE_PARTICLE;
    for (i = 0; i < MENBO_NUM_LEGS; ++i) {
        Vector3 v;
        Vector3 r;

        gScratchMtx = *src;
        MTX_Concat43((const Matrix4x3 *)mAnmModel.data.transforms + (MENBO_LEG_FIRST_JOINT + i * MENBO_LEG_JOINT_STRIDE), &gScratchMtx,
                     &gScratchMtx);
        v.x = gScratchMtx.t.x;
        v.y = gScratchMtx.t.y;
        v.z = gScratchMtx.t.z;
        Vec3_Lsl(&r, &v, sh);
        v.x = r.x;
        v.y = r.y;
        v.z = r.z;
        v.y = mSurfaceY;
        mRippleParticles[i] = Particle::System::New(mRippleParticles[i], id, v.x, v.y, r.z,
                                                    (const Vector3_16f *)(zero),
                                                    (dPa_c::level_c::callback_c *)(zero));
    }
}

/* Contact response, in the order the tests run. */
void daMenbo_c::HandleContact() {
    Vector3_16 hv;
    Vector3 sv;
    Vector3 cv;
    Vector3 hurt;
    sv.x = sMenboCylinderOffset.x;
    sv.y = sMenboCylinderOffset.y;
    sv.z = sMenboCylinderOffset.z;
    mdCcAcPos_c.SetPosRelativeToActor(sv);

    if (mdCcAcPos_c.otherOwner == 0)
        return;
    /* Measured: p or flags declared at the top of the function
       swaps r4/r5 (26 words); declared where they are first set, both match. */
    dActor_c *p = dActor_c::FindWithID(mdCcAcPos_c.otherOwner);
    if (p == 0)
        return;
    int flags = mdCcAcPos_c.hitFlags;

    if (flags & (DCC_DIVE | DCC_EGG)) {
        mDeathState = ENEMY_DEATH_PUNCH;
        KillByAttack(p, 0);
        return;
    }
    if (flags & DCC_FIRE) {
        mDeathState = ENEMY_DEATH_FIRE;
        KillByAttack(p, 0);
        return;
    }
    if (flags & DCC_PUNCH) {
        mDeathState = ENEMY_DEATH_PUNCH;
        KillByAttack(p, 0);
        return;
    }
    if (JumpedOnByPlayer(mdCcAcPos_c, *(daPly_c *)p)) {
        ((daPly_c *)p)->Bounce(FX32_CONST(40));
        mDeathState = ENEMY_DEATH_STOMP;
        KillByAttack(p, 0);
        return;
    }
    if (flags & DCC_GROUND_POUND) {
        mVertAccel = 0;
        mSpeed.x = 0;
        mSpeed.y = 0;
        mSpeed.z = 0;
        mDeathState = ENEMY_DEATH_STOMP;
        KillByAttack(p, 0);
        return;
    }
    if (flags & DCC_MEGA_CHARACTER) {
        hv.x = FX32_CONST(1);
        hv.y = 0;
        hv.z = 0;
        KillByInvincibleChar(hv, *(daPly_c *)p, 0);
        PlayBank3SoundAtPosition(NCS_SE_SCT_HIT_SMALL, &mCamSpacePos);
        return;
    }
    if (flags & (DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_EXPLOSION)) {
        mDeathTumble = MENBO_TUMBLE_KICKED;
        mDeathState = ENEMY_DEATH_KICK;
        KillByAttack(p, 0);
        return;
    }
    if (!IsPlayerActor(p))
        return;
    if (((daPly_c *)p)->mIsMetal == 1 || ((daPly_c *)p)->IsOnShell() == 1) {
        cv.x = mPos.x;
        cv.y = mPos.y;
        cv.z = mPos.z;
        SpawnCoins(cv, mExtraCoinCount + 1, FX32_CONST(10), 0);
        PoofDust();
        KillAndTrackInDeathTable();
        return;
    }
    hurt.x = mPos.x;
    hurt.y = mPos.y;
    hurt.z = mPos.z;
    ((daPly_c *)p)->Hurt(hurt, MENBO_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
}

/* Ground probe. Mode 2 on course 0x12 skips it and only spawns ripples.
 * Otherwise a hit below the published water height (gWaterHeight) means
 * the skeeter is on the water: record that line, mark mOnWater, ripple.
 * A higher floor is the line instead, and either way Y is clamped up to it. */
void daMenbo_c::UpdateSurfaceY() {
    if (IsGameMode(GAME_MODE_CASTLE_FALL) && gCurrentSublevel == SUBLEVEL_WATER_LAND) {
        this->UpdateLegRipples();
        return;
    }
    dBgCh_Gnd rg;
    Vector3 v;
    int vz = mPos.z;
    int vy = mPos.y + FX32_CONST(50);
    v.x = mPos.x;
    v.y = vy;
    v.z = vz;
    mOnWater = 0;
    if (Vec3_HorzDist(&mPos, &mPrevPos) != 0) {
        rg.SetObjAndPos(v, this);
        if (rg.DetectClsn() != 0)
            mFloorY = rg.clsnY;
    }
    if (mFloorY < gWaterHeight) {
        mSurfaceY = gWaterHeight;
        if (mPos.y <= mSurfaceY) {
            mOnWater = 1;
            this->UpdateLegRipples();
        }
    } else {
        mSurfaceY = mFloorY;
    }
    if (mPos.y <= mSurfaceY) {
        mPos.y = mSurfaceY;
        mSpeed.y = 0;
    }
}

/* 1 while a player is close and within a quarter turn of the heading.
 * The held target latches; releasing it points the skeeter back at its
 * anchor and sets the patrol speed. */
int daMenbo_c::UpdateChaseTarget() {
    daPly_c *p = this->ClosestNonVanishPlayer();
    if (p != 0 && AngleDiff(this->mPrevAngle.y, this->HorzAngleToCPlayer()) < DEG(45)) {
        int *sv = &p->mPos.x;
        Vector3 v;
        v.x = sv[0];
        v.y = sv[1];
        v.z = sv[2];
        if (Vec3_Dist(&this->mPos, &v) < FX32_CONST(940)) {
            Vector3 w;
            w.x = v.x;
            w.y = v.y;
            w.z = v.z;
            this->mTargetAngleY = Vec3_HorzAngle(&this->mPos, &w);
            this->mChaseLatch = 1;
            return 1;
        }
    }
    if (this->mChaseLatch == 1) {
        this->mHorzSpeed = FX32_CONST(9);
        this->mChaseLatch = 0;
        this->mTargetAngleY = Vec3_HorzAngle(&this->mPos, &this->mAnchorPos);
    }
    return 0;
}

/* Idle. Speed stays zero. After a few loops of the idle anim, or as soon
 * as a player is in range, start patrolling. On the water, rest instead. */
int daMenbo_c::St_Idle_Main() {
    unsigned int v;
    mHorzSpeed = 0;
    v = ((unsigned int)mAnmModel.currFrame << 4) >> 0x10;
    if (v >= MENBO_IDLE_LOOP_FRAME)
        mAnimLoops += 1;
    if (mAnimLoops > MENBO_IDLE_MAX_LOOPS || this->UpdateChaseTarget() == 1)
        this->SetState(sPatrolState);
    if (mOnWater == 1)
        this->SetState(sWaterRestState);
    return 1;
}

/* Idle entry. */
int daMenbo_c::St_Idle_Init() {
    mAnimLoops = 0;
    mAnimSpeed = FX32_CONST(1.0);
    mAnmModel.SetAnim((BCA_File *)gMenboWait2AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

/* Patrol. A line probe ahead, the distance back to the anchor, and a wall
 * each turn it around, and each latches so the turn only fires on the edge.
 * A turn reloads the three timers and snaps the position back to last
 * frame's. The heading then eases toward mTargetAngleY. Close to a player, the
 * playback rate and the speed both double for a bit. */
int daMenbo_c::St_Patrol_Main() {
    int dist;
    u32 rnd;
    int selfY;
    Vector3 a, b, in, out;
    int angleSet;
    s16 *p39a;
    int sh;
    s16 ha;
    s32 *p390;

    rnd = (u32)RandomIntInternal(&gActorRng.value) >> 8;
    dist = Vec3_Dist(&mPos, &mAnchorPos);

    if (((((u32)mAnmModel.currFrame) << 4) >> 0x10 & MENBO_STEP_FRAME_MASK) == 0) {
        PlayBank3SoundAtPosition(NCS_SE_SCT_AME_WALK_G, &mCamSpacePos);
    }

    angleSet = 0;
    dBgCh_Lin line;

    a.x = 0; a.y = 0; a.z = 0;
    b.x = 0; b.y = 0; b.z = 0;
    in.x = 0; in.y = 0; in.z = 0;
    out.x = 0; out.y = 0; out.z = 0;

    a.x = mPos.x;
    selfY = mPos.y;
    a.y = selfY;
    a.z = mPos.z;
    a.y = selfY + FX32_CONST(100);
    in.y = FX32_CONST(100);
    in.z = FX32_CONST(500);

    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, DEG(45));
    MTX_MultVec43(&in, &gScratchMtx, &out);

    b.x = a.x;
    b.x = a.x + out.x;
    b.y = a.y;
    b.z = a.z;
    b.y = a.y + out.y;
    b.z = a.z + out.z;

    line.SetObjAndLine(a, b, this);

    if (!line.DetectClsn()) {
        if (mProbeLatch == 0) {
            ha = Vec3_HorzAngle(&mPos, &mAnchorPos);
            sh = (rnd & MENBO_HEADING_RAND_MASK) << 0xc;
            mTargetAngleY = ha;
            p39a = &mTargetAngleY;
            angleSet = 1;
            *p39a = *p39a + (MENBO_HEADING_BIAS - sh);
            mPos.x = mPrevPos.x;
            mPos.y = mPrevPos.y;
            mPos.z = mPrevPos.z;
            mProbeLatch = 1;
        }
    } else {
        mProbeLatch = (u8)angleSet;
    }

    if (dist > FX32_CONST(960)) {
        if (mFarLatch == 0 && mProbeLatch == 0) {
            ha = Vec3_HorzAngle(&mPos, &mAnchorPos);
            mTargetAngleY = ha;
            angleSet = 1;
            mPos.x = mPrevPos.x;
            mPos.y = mPrevPos.y;
            mPos.z = mPrevPos.z;
            mFarLatch = 1;
        }
    } else {
        mFarLatch = 0;
    }

    if (mWithMeshClsn.IsOnWall() != 0) {
        if (mWallLatch == 0 && mFarLatch == 0 && mProbeLatch == 0) {
            ha = Vec3_HorzAngle(&mPos, &mAnchorPos);
            sh = (rnd & MENBO_HEADING_RAND_MASK) << 0xc;
            mTargetAngleY = ha;
            p39a = &mTargetAngleY;
            angleSet = 1;
            *p39a = *p39a + (MENBO_HEADING_BIAS - sh);
            mPos.x = mPrevPos.x;
            mPos.y = mPrevPos.y;
            mPos.z = mPrevPos.z;
            mWallLatch = 1;
        }
    } else {
        mWallLatch = 0;
    }

    if (mWanderTimer == 0 && mWallLatch == 0 && mFarLatch == 0 && mProbeLatch == 0) {
        mWanderTimer = (u16)((rnd + MENBO_ST_PATROL_INIT_WANDER_TIMER_FRAMES) & MENBO_WANDER_RAND_MASK);
        p39a = &mTargetAngleY;
        *p39a = *p39a + (MENBO_HEADING_BIAS - ((rnd & MENBO_HEADING_RAND_MASK) << 0xc));
    }

    if (angleSet == 1) {
        mTurnTimer = MENBO_ST_PATROL_MAIN_TURN_TIMER_FRAMES;
        mWanderTimer = MENBO_ST_PATROL_INIT_WANDER_TIMER_FRAMES;
        mSpeedHoldTimer = MENBO_ST_PATROL_MAIN_SPEED_HOLD_TIMER_FRAMES;
        mHorzSpeed = FX32_CONST(9);
        mAnimSpeed = FX32_CONST(1.0);
    }

    ApproachLinear(mPrevAngle.y, mTargetAngleY, DEG(7.03125));

    if (mTurnTimer == 0 && mSpeedHoldTimer == 0) {
        mAnimSpeed = FX32_CONST(1.0);
        mHorzSpeed = FX32_CONST(9);
        if (UpdateChaseTarget() == 1) {
            mSpeedHoldTimer = MENBO_ST_PATROL_MAIN_SPEED_HOLD_TIMER_FRAMES;
            mWanderTimer = MENBO_CHASE_WANDER_FRAMES;
            mAnimSpeed = FX32_CONST(2);
            mHorzSpeed = FX32_CONST(14);
        }
    }

    if (((u32)(mAnmModel.currFrame << 4) >> 0x10) >= MENBO_PATROL_LOOP_FRAME) {
        p390 = &mAnimLoops;
        *p390 = *p390 + 1;
    }

    if (mAnimLoops > MENBO_PATROL_MAX_LOOPS && mFarLatch == 0) {
        SetState(sIdleState);
    }

    if (mOnWater == 1) {
        SetState(sWaterRestState);
    }

    return 1;
}

/* Patrol entry. */
int daMenbo_c::St_Patrol_Init() {
    mAnimSpeed = FX32_CONST(1.0);
    mSpeedHoldTimer = 0;
    mWanderTimer = MENBO_ST_PATROL_INIT_WANDER_TIMER_FRAMES;
    mAnimLoops = 0;
    mAnmModel.SetAnim((BCA_File *)gMenboMove2AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

/* Water rest. Bleed the speed off. Once it is gone, and the skeeter is not
 * on the water, drop the anchor here, pick a random heading and go idle.
 * When the rest timer expires, start the water chase. The heading keeps
 * easing either way. */
int daMenbo_c::St_WaterRest_Main() {
    ApproachLinear(mHorzSpeed, 0, FX32_ONE);
    if (mHorzSpeed > 0) return 1;
    if (mOnWater == 0) {
        mAnchorPos.x = mPos.x;
        mAnchorPos.y = mPos.y;
        mAnchorPos.z = mPos.z;
        mTargetAngleY = (u16)(((unsigned int)RandomIntInternal(&gActorRng.value) >> 8) << 0xd);
        this->SetState(sIdleState);
    }
    ApproachAngle(&mPrevAngle.y, mTargetAngleY, 1, DEG(1.40625), DEG(1.40625));
    if (mStateTimer == 0)
        this->SetState(sWaterChaseState);
    return 1;
}

/* Water-rest entry. Two random draws jitter the heading, a third sets how
 * long the rest lasts, then the rest anim starts. */
int daMenbo_c::St_WaterRest_Init() {
    unsigned int r;
    short *s;
    r = RandomIntInternal(&gActorRng.value);
    s = &mTargetAngleY;
    *s = (*s + ((int)(((r >> 8) & MENBO_WATER_JITTER_A_MASK) << 0x1e) >> 16));
    r = RandomIntInternal(&gActorRng.value);
    s = &mTargetAngleY;
    *s = (*s + ((int)(((r >> 8) & MENBO_WATER_JITTER_B_MASK) << 0x1d) >> 16));
    r = RandomIntInternal(&gActorRng.value);
    mStateTimer = (short)(((r >> 8) & MENBO_WATER_STATE_RAND_MASK) + MENBO_WATER_STATE_MIN_FRAMES);
    mAnimSpeed = FX32_CONST(1.0);
    mAnmModel.SetAnim((BCA_File *)gMenboWait1AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

/* Water chase. Full speed after a few frames, and a wall close to the
 * heading kicks the target by a quarter turn. When the anim has looped
 * enough, go back to water rest. Off the water, drop the anchor and idle. */
int daMenbo_c::St_WaterChase_Main() {
    if ((((unsigned)mAnmModel.currFrame) << 4) >> 16 >= MENBO_WATER_SWIM_FRAME)
        mHorzSpeed = FX32_CONST(25);

    if ((((unsigned)mAnmModel.currFrame) << 4) >> 16 == MENBO_WATER_SWIM_FRAME)
        PlayBank3SoundAtPosition(NCS_SE_SCT_AME_WALK_W, &mCamSpacePos);

    if (mTurnTimer == 0 && mWithMeshClsn.IsOnWall() &&
        AngleDiff(mPrevAngle.y, mTargetAngleY) < DEG(2.8125)) {
        mTargetAngleY += DEG(90);
        mTurnTimer = MENBO_ST_WATER_CHASE_MAIN_TURN_TIMER_FRAMES;
    }

    if (mTurnTimer != 0) {
        ApproachAngle(&mPrevAngle.y, mTargetAngleY, 1, DEG(22.5), DEG(22.5));
    } else {
        if (mAnmModel.Finished()) {
            mAnimLoops++;
            if (mAnimLoops > MENBO_WATER_MAX_LOOPS)
                this->SetState(sWaterRestState);
        }
    }

    if (mOnWater == 0) {
        mAnchorPos.x = mPos.x;
        mAnchorPos.y = mPos.y;
        mAnchorPos.z = mPos.z;
        mTargetAngleY = (u16)(((unsigned)RandomIntInternal(&gActorRng.value) >> 8) << 13);
        this->SetState(sIdleState);
    }

    return 1;
}

/* Water-chase entry. The 0x40000000 flag is passed straight through. */
int daMenbo_c::St_WaterChase_Init() {
    mAnmModel.SetAnim((BCA_File *)gMenboMove1AnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mAnimSpeed = FX32_CONST(1.0);
    mAnimLoops = 0;
    return 1;
}

/* Install a state and run its entry. A null entry PMF means there is none. */
int daMenbo_c::SetState(StateFn *state) {
    mState = state;
    if (*mState == 0)
        return 1;
    return (this->**mState)();
}

/* dExtSimpleModel_c matrix from position (shifted down 3, the renderer's scale) and
 * the three rotation halfwords. */
void daMenbo_c::UpdateModelMatrix() {
    int src[3];
    int dst[3];
    src[0] = mPos.x;
    src[1] = mPos.y;
    src[2] = mPos.z;
    Vec3_Asr(dst, src, MENBO_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, dst[0], dst[1], dst[2]);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mAnmModel.mat4x3 = gScratchMtx;
}

/* The model and the four anims, released in this order. */
int daMenbo_c::CleanupResources()
{
    gMenboModelFile.Release();
    gMenboMove1AnimationFile.Release();
    gMenboMove2AnimationFile.Release();
    gMenboWait1AnimationFile.Release();
    gMenboWait2AnimationFile.Release();
    return 1;
}

/* Empty. The override is what keeps the base from running. */
void daMenbo_c::OnPendingDestroy()
{
}

/* Skip the frame while the Yoshi-mouth flag is set. */
int daMenbo_c::Render()
{
    if (IsInYoshiMouth(this))
        return 1;
    mAnmModel.Render(&mScale);
    return 1;
}

/* Yoshi's mouth, a killing blow, the death tumble, or one ordinary frame.
 * Course 0x15 area 1 treats a water hit on the mesh as a knock into the
 * water: motion zeroed, mDeathState = 1. Dying at or below the water line
 * pays the coins out. The cylinder stays quiet while the closest player
 * is vanished. */
int daMenbo_c::Behavior()
{
    if (UpdateYoshiEat(mWithMeshClsn)) {
        mdCcAcPos_c.Clear();
        if (mEatenByYoshi != 0 && mSpitOutTimer == 0)
            mdCcAcPos_c.Update();
        UpdateModelMatrix();
        return 1;
    }

    if (UpdateKillByInvincibleChar(mWithMeshClsn, mAnmModel, MENBO_KILL_MODE))
        return 1;

    if (mDeathState != ENEMY_DEATH_NONE) {
        mWithMeshClsn.SetHeight(FX32_CONST(210));
        UpdateWMClsn(mWithMeshClsn, 0);
        if (UpdateDeath(mWithMeshClsn))
            return 1;
        UpdateSurfaceY();
        UpdateModelMatrix();
        if (mDeathState == ENEMY_DEATH_NONE)
            PoofDust();
        if (mDeathTumble == MENBO_TUMBLE_KICKED) {
            ApproachLinear(mAngle.x, -32767 /* DEG(180) - 1 */, DEG(7.03125));
            if (AngleDiff(mAngle.x, -DEG(179.995)) < DEG(22.5)) {
                mAngle.y += DEG(22.5);
            }
        }
        if (mDeathState != ENEMY_DEATH_STOMP && mPos.y <= mSurfaceY) {
            Vector3 v;
            v.x = mPos.x;
            v.y = mPos.y;
            v.z = mPos.z;
            SpawnCoins(v, mExtraCoinCount + 1, FX32_CONST(10), 0);
            PoofDust();
            KillAndTrackInDeathTable();
        }
        return 1;
    }

    {
    int flag = (mFlags & MFLAG_OFF_SCREEN) != 0;
    if (flag) {
        mHorzSpeed = 0;
        UpdatePos(&mdCcAcPos_c);
        UpdateSurfaceY();
        if (gCurrentSublevel == SUBLEVEL_WATER_CITY && mAreaId == 1) {
            UpdateWMClsn(mWithMeshClsn, MENBO_WMCLSN_MODE);
            if (dBgCh_Actr_IsOnCeiling(&mWithMeshClsn)) {
                mVertAccel = 0;
                mSpeed.x = 0;
                mSpeed.y = 0;
                mSpeed.z = 0;
                mDeathState = ENEMY_DEATH_STOMP;
                KillByAttack(ClosestPlayer(), 0);
                return 1;
            }
        }
        return 1;
    }
    }

    UpdatePos(&mdCcAcPos_c);
    UpdateSurfaceY();
    DecIfAbove0_Short(&mStateTimer);
    DecIfAbove0_Short(&mTurnTimer);
    DecIfAbove0_Short(&mSpeedHoldTimer);
    DecIfAbove0_Short(&mWanderTimer);
    UpdateWMClsn(mWithMeshClsn, MENBO_WMCLSN_MODE);
    if (mPos.y <= mSurfaceY)
        mPos.y = mSurfaceY;
    if (gCurrentSublevel == SUBLEVEL_WATER_CITY && mAreaId == 1 && dBgCh_Actr_IsOnCeiling(&mWithMeshClsn)) {
        mVertAccel = 0;
        mSpeed.x = 0;
        mSpeed.y = 0;
        mSpeed.z = 0;
        mDeathState = ENEMY_DEATH_STOMP;
        KillByAttack(ClosestPlayer(), 0);
        return 1;
    }

    if (mState[1])
        (this->*mState[1])();
    mAngle.y = mPrevAngle.y;
    mAnmModel.speed = mAnimSpeed;
    mAnmModel.Advance();
    UpdateModelMatrix();
    HandleContact();
    mdCcAcPos_c.Clear();
    {
        daPly_c *p = ClosestPlayer();
        if (p != 0 && p->mIsVanish == 0)
            mdCcAcPos_c.Update();
    }
    return 1;
}

/* dExtSimpleModel_c, four anims, both collision volumes, then the water line.
 * Mode 2 on course 0x12 skips the raycast and starts at water chase with
 * the line equal to the spawn height. A surface whose 0x20 flag is set
 * records the hit as the line only and also starts at water chase. Anything
 * else snaps Y to the line, randomises the heading and starts idle. */
int daMenbo_c::InitResources()
{
    BMD_File *f;
    u32 r;
    Vector3 pos;
    Vector3 v;

    f = dExtSimpleModel_c::LoadFile(gMenboModelFile);
    mAnmModel.SetFile(f, 1, -1);
    dExtFrameCtrl_c::LoadFile(gMenboMove1AnimationFile);
    dExtFrameCtrl_c::LoadFile(gMenboMove2AnimationFile);
    dExtFrameCtrl_c::LoadFile(gMenboWait1AnimationFile);
    dExtFrameCtrl_c::LoadFile(gMenboWait2AnimationFile);

    mTerminalVelocity = -FX32_CONST(60);

    v.x = sMenboCylinderOffset.x;
    v.y = sMenboCylinderOffset.y;
    v.z = sMenboCylinderOffset.z;
    mdCcAcPos_c.Init(this, v, FX32_CONST(90), FX32_CONST(90), DCC_ENEMY, MENBO_VULN_FLAGS);

    mAngle.y = mPrevAngle.y;
    mAnimSpeed = FX32_CONST(1.0);
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mWithMeshClsn.Init(this, FX32_CONST(200), 0, 0, 0);
    mWithMeshClsn.SetNoUpdatePosYFlag();

    mCoinType = ENEMY_COIN_PLAIN;
    mExtraCoinCount = MENBO_EXTRA_COIN_COUNT;
    mVertAccel = -FX32_CONST(3);

    if (IsGameMode(GAME_MODE_CASTLE_FALL) && gCurrentSublevel == SUBLEVEL_WATER_LAND) {
        mSurfaceY = mPos.y;
        mAnchorPos.x = mPos.x;
        mAnchorPos.y = mPos.y;
        mAnchorPos.z = mPos.z;
        this->SetState(sWaterChaseState);
        return 1;
    }

    {
        dBgCh_Gnd ground;
        ground.mProbeHeight = FX32_CONST(3000);
        ground.StartDetectingWater();
        {
            int py = mPos.y;
            int pz = mPos.z;
            int px = mPos.x;
            int ip = py + FX32_CONST(50);
            pos.x = px;
            pos.y = ip;
            pos.z = pz;
        }
        ground.SetObjAndPos(pos, this);
        mFloorY = gLevelMinY;
        if (ground.DetectClsn() != 0) {
            if (SurfaceInfo_TestFlag0x20((int *)&ground.surface) != 0) {
                mOnWater = 1;
                mSurfaceY = ground.clsnY;
            } else {
                mFloorY = ground.clsnY;
                mSurfaceY = ground.clsnY;
            }
        }

        mPos.y = mSurfaceY;
        mAnchorPos.x = mPos.x;
        mAnchorPos.y = mPos.y;
        mAnchorPos.z = mPos.z;

        if (mOnWater != 0) {
            this->SetState(sWaterChaseState);
            return 1;
        }

        {
            r = RandomIntInternal(&gActorRng.value);
            short ang = (short)(((r >> 8) & MENBO_SPAWN_HEADING_MASK) << 12);
            mTargetAngleY = ang;
            mPrevAngle.y = mTargetAngleY;
            mAngle.y = mPrevAngle.y;
        }
        this->SetState(sIdleState);
    }

    return 1;
}

/* How far Yoshi's aim leads this target. */
s32 daMenbo_c::OnAimedAtWithEgg()
{
    return FX32_CONST(32);
}

void daMenbo_c::OnTurnIntoEgg(daPly_c &player) {
    GivePlayerCoins(player, (mExtraCoinCount + 1), 0);
    KillAndTrackInDeathTable();
}

/* What Yoshi turns this into when he swallows it. */
s32 daMenbo_c::OnYoshiTryEat()
{
    return YOSHI_EAT_SWALLOW;
}

/* The five file handles and the four state nodes. mwccarm emits
   __sinit_d_a_menbo.cpp from these definitions: construct+register for each
   handle, then the eight PMF descriptor copies. */
/* Runtime asset handles resolved through the overlay 0 file table. */
enum daMenbo_c_AssetId {
    ASSET_MENBO_BMD = 0x039f,
    ASSET_MENBO_MOVE1_BCA = 0x03a0,
    ASSET_MENBO_MOVE2_BCA = 0x03a1,
    ASSET_MENBO_WAIT1_BCA = 0x03a2,
    ASSET_MENBO_WAIT2_BCA = 0x03a3
};

ModelFile gMenboModelFile(ASSET_MENBO_BMD);
AnimFile gMenboMove1AnimationFile(ASSET_MENBO_MOVE1_BCA);
AnimFile gMenboMove2AnimationFile(ASSET_MENBO_MOVE2_BCA);
AnimFile gMenboWait1AnimationFile(ASSET_MENBO_WAIT1_BCA);
AnimFile gMenboWait2AnimationFile(ASSET_MENBO_WAIT2_BCA);
daMenbo_c::StateFn sWaterChaseState[2] = {
    &daMenbo_c::St_WaterChase_Init,
    &daMenbo_c::St_WaterChase_Main,
};
daMenbo_c::StateFn sWaterRestState[2] = {
    &daMenbo_c::St_WaterRest_Init,
    &daMenbo_c::St_WaterRest_Main,
};
daMenbo_c::StateFn sPatrolState[2] = {
    &daMenbo_c::St_Patrol_Init,
    &daMenbo_c::St_Patrol_Main,
};
daMenbo_c::StateFn sIdleState[2] = {
    &daMenbo_c::St_Idle_Init,
    &daMenbo_c::St_Idle_Main,
};

MenboCylinderOffset sMenboCylinderOffset = {0, 0x1e000, 0};

/* `new daMenbo_c` is the whole sequence the loose factory spelled by hand:
 * fBase_c::operator new(0x3b0), dEnemyBase_c's base constructor, the vptr
 * store, then the dCcAcPos_c, dBgCh_Actr and dExtAnmModel_c member constructors. */
daMenbo_c *daMenbo_c_classInit(void) {
    return new daMenbo_c;
}
