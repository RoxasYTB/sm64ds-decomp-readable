//cpp
/**
 * daWanwan_c -- Bob-omb Battlefield Chain Chomp. Seven links, the stump it
 * spawns (STUMP 0x1b, daObjPile_c) and the fence it finds
 * (CHAIN_CHOMP_FENCE 0x29, daObjWanwanShutter_c).
 */
/* leftovers: the rows of sWanwanStates reach the twelve state members
 * through 8-byte PMF descriptors that stay ROM-supplied data; the table copies
 * them by value. g_profile_WANWAN is not this file's data. The factory
 * constructs the real class, including its two Vector3[7] arrays. The four
 * resource handles keep address names;
 * their definitions drive this file's static initializer.
 */

#include "common.h"
#include "daWanwan_c.h"
#include "daBmb_c.h"
#include "daObjPile_c.h"
#include "daObjWanwanShutter_c.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "dCamera_c.h"
#include "Sound.h"
#include "dCc_c.h"
#include "dExtFrameCtrl_c.h"
#include "nitro/fx/fx.h"
#include "math/Approach.h"
#include "math/MtxStack.h"
#include "math/CalcLib.h"
#include "nitro/fx/fx_cp.h"
#include "nitro/fx/fx_trig.h"
#include "sound_data.h"

/* daWanwan_c::mReleaseStep in the fence-break cutscene (state 3). */
#define ESCAPE_STEP_FACE_PLAYER 0
#define ESCAPE_STEP_HOP_1 1
#define ESCAPE_STEP_HOP_2 2
#define ESCAPE_STEP_HOP_3 3
#define ESCAPE_STEP_HOP_4 4
#define ESCAPE_STEP_HOP_TO_ANCHOR 5
#define ESCAPE_STEP_LUNGE_AT_FENCE 6
#define ESCAPE_STEP_LAND 7
#define ESCAPE_STEP_WAIT_EVENT_END 8
#define ESCAPE_STEP_WAIT_DESPAWN 9

/* daWanwan_c::mState, the index into sWanwanStates that SetState takes; the names are the table's own strings. */
#define WANWAN_NUM_LINKS 7                /* chain links: mLinkPos / mLinkModels / mLinkShadows entries */
#define WANWAN_VULN_FLAGS 0x26ff0         /* mdCcAcPos_c hit mask */
#define WANWAN_SHADOW_ALPHA 15
#define WANWAN_SHADOW_DEPTH_SCALE FX32_CONST(0.09375) /* shadow radius lost per unit of height above ground */
#define WANWAN_LINK_SCALE 0xb68           /* fx32 scale of the chain links and of the link positions' spread */
#define WANWAN_BROKEN_CHAIN_SCALE_BONUS 0x190 /* extra link scale while attacking with a broken chain */
#define WANWAN_TURN_STEP 0x190            /* angle step toward mTargetAngY per frame */
#define WANWAN_AIM_STEP 0x320             /* angle step toward the player per frame */
#define WANWAN_STUMP_SPAWN_PARAM 0x11     /* param1 of the stump (daObjPile_c) it spawns */
#define WANWAN_SHADOW_MIN_HEIGHT FX32_ONE /* the shadow's height above the ground never goes below one unit */
#define WANWAN_HURT_DAMAGE 3              /* Hurt's second argument when the chomp hits a player */
#define WANWAN_WAIT_FRAMES 120            /* frames it pauses when waiting or when it starts walking */
#define WANWAN_ATTACK_HOLD_FRAMES 60      /* frames it stays lunging before it returns to walking */
#define WANWAN_PITCH_DIVISOR 4            /* ApproachAngle divisor of its pitch back to level */
#define WANWAN_CHAIN_STRETCH_RATE FX32_CONST(0.5) /* ApproachAsymptoticMinStep rate and step of the leash stretch */
#define WANWAN_ESCAPE_STEP_FRAMES 60      /* frames it holds between steps of the fence-break cutscene */
#define WANWAN_DAMAGE_FRAMES 60           /* frames of the giant-damage launch */
#define STATE_WAIT 0
#define STATE_WALK 1
#define STATE_ATTACK 2
#define STATE_ESCAPE_DEMO 3
#define STATE_BOMB_DAMAGE 4
#define STATE_GIANT_DAMAGE 5

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_CLIP_RENDER 0x2

enum {
    kYoshiEggId = 9,
    kStumpActorId = 0x1b,
    kFenceActorId = 0x29,
    kPlayerActorId = 0xbf,
    kBobOmbActorId = 0xce,
    kRestLift = 0xc8000,   /* 200.0, spawn offset and rest height */
    kChainSlack = 0x50000, /* idle leash */
    kChainMax = 0x64000    /* fully extended lunge */
};

/* This int-returning predicate is what makes the ROM materialize 0/1
   before testing it. */
static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

/* The four file handles, defined at the end of this file. filePtr is the
 * BMD or BCA the load just filled in.
 *   gWanwanModelFile  body BMD   sinit 0x9c02, dExtSimpleModel_c::LoadFile, mAnmModel
 *   gWanwanChainModelFile  link BMD   sinit 0x9c01, dExtSimpleModel_c::LoadFile, mLinkModels
 *   gWanwanWaitAnimationFile  idle BCA   sinit 0x9c04, dExtFrameCtrl_c::LoadFile
 *   gWanwanAttackAnimationFile  lunge BCA  sinit 0x9c03, dExtFrameCtrl_c::LoadFile
 */

extern "C" {
extern ModelFile gWanwanModelFile;
extern ModelFile gWanwanChainModelFile;
extern AnimFile gWanwanWaitAnimationFile;
extern AnimFile gWanwanAttackAnimationFile;
extern int sWanwanContactOffset[]; /* collision offset (0, -200, 0) */
extern dCamera_c *gCamera;  /* CAMERA */

int AngleDiff(int a, int b);
int ApproachAsymptoticMinStep(void *p, int a, int b, int c, int d);
}

namespace cstd {
s16 atan2(s32, s32);
}

#define SetChompAnim(self, bca) \
    (self)->mAnmModel.SetAnim((BCA_File *)(bca).filePtr, ANIM_LOOP, FX32_ONE, 0)

daWanwan_c *daWanwan_c_classInit() {
    return new daWanwan_c();
}

int daWanwan_c::InitResources() {
    BMD_File *f = dExtSimpleModel_c::LoadFile(gWanwanModelFile);
    mAnmModel.SetFile(f, 1, 1);
    dExtSimpleModel_c::LoadFile(gWanwanChainModelFile);
    dExtFrameCtrl_c::LoadFile(gWanwanWaitAnimationFile);
    dExtFrameCtrl_c::LoadFile(gWanwanAttackAnimationFile);

    for (int i = 0; i < WANWAN_NUM_LINKS; i++)
        mLinkModels[i].SetFile((BMD_File *)gWanwanChainModelFile.filePtr, 1, 1);

    mShadowModel.InitCylinder();
    for (int i = 0; i < WANWAN_NUM_LINKS; i++)
        mLinkShadows[i].InitCylinder();

    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);

    {
        Vector3 v;
        v.x = sWanwanContactOffset[0];
        v.y = sWanwanContactOffset[1];
        v.z = sWanwanContactOffset[2];
        mdCcAcPos_c.Init(this, v, FX32_CONST(150), FX32_CONST(300), DCC_CHAR_PROJECTILE | DCC_ENEMY, WANWAN_VULN_FLAGS);
    }

    SetState(STATE_WALK);

    {
        /* dst is the actor address advanced by one Vector3 per link, so
           dst->mLinkPos[0] is link cnt's position. A pointer that already
           points at the array is two instructions longer. */
        int cnt = 0;
        daWanwan_c *dst = this;
        do {
            dst->mLinkPos[0].x = mPos.x;
            cnt = cnt + 1;
            dst->mLinkPos[0].y = mPos.y;
            dst->mLinkPos[0].z = mPos.z;
            dst = (daWanwan_c *)((char *)dst + sizeof(Vector3));
        } while (cnt < WANWAN_NUM_LINKS);
    }

    mSpawnPos.x = mPos.x;
    mSpawnPos.y = mPos.y;
    mSpawnPos.z = mPos.z;

    dActor_c *spawned = dActor_c::Spawn(kStumpActorId, WANWAN_STUMP_SPAWN_PARAM, mPos, 0, mAreaId, -1);
    mStumpUniqueID = spawned->uniqueID;
    ((daObjPile_c *)spawned)->mBusy = 1;
    mFenceUniqueID = 0;

    mPos.x += kRestLift;
    mPos.y += kRestLift;
    mPos.z += kRestLift;

    mChainExtension = kChainSlack;
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    return 1;
}

int daWanwan_c::Behavior() {
    mIsOnGround = 0;
    {
        int rest = mSpawnPos.y + kRestLift;
        if (mPos.y <= rest) {
            mPos.y = rest;
            if (mWasOnGround == 0)
                PlayLandingEffects();
            mIsOnGround = 1;
        }
    }
    mWasOnGround = mIsOnGround;
    if (mFenceUniqueID == 0) {
        dActor_c *fence = dActor_c::FindWithActorID(kFenceActorId, 0);
        mFenceUniqueID = fence->uniqueID;
    }
    UpdateState();
    UpdatePos(&mdCcAcPos_c);
    HandleCylinderHit();
    if (mChainBroken == 0)
        RestrictToChain();
    UpdateChainSegments();
    if (mChainBroken == 0) {
        CapChainToPivot();
        PinChainToHead();
    }
    UpdateModelTransform();
    {
        Vector3 v;
        v.x = sWanwanContactOffset[0];
        v.y = sWanwanContactOffset[1];
        v.z = sWanwanContactOffset[2];
        mdCcAcPos_c.SetPosRelativeToActor(v);
    }
    mdCcAcPos_c.Clear();
    if (ClosestPlayer()->mIsVanish == 0)
        mdCcAcPos_c.Update();
    return 1;
}

int daWanwan_c::Render() {
    mAnmModel.Render(&mScale);

    int j = 0;
    dExtSimpleModel_c *p = mLinkModels;
    for (;;) {
        p->Render(0);
        j++;
        p = p + 1;
        if (j >= WANWAN_NUM_LINKS)
            break;
    }
    return 1;
}

int daWanwan_c::CleanupResources() {
    gWanwanModelFile.Release();
    gWanwanChainModelFile.Release();
    gWanwanWaitAnimationFile.Release();
    gWanwanAttackAnimationFile.Release();
    return 1;
}

/* Place the head and each link, then drop a cylinder shadow under them. */
void daWanwan_c::UpdateModelTransform() {
    /* Each matrix's translation is position >> 3.
       m and sm walk mLinkModels and mLinkShadows. e and o are the actor
       address advanced by one Vector3 and one dExtSimpleModel_c per link, so
       e->mLinkPos[0] is link i's position and o->mLinkModels[0] is the model
       m points at. Storing the translation through m, or walking mLinkPos
       with a Vector3 pointer, changes the emitted loop. */
    Matrix4x3 identity;
    int i;
    int t;
    dExtSimpleModel_c *m;
    daWanwan_c *e;
    daWanwan_c *o;
    dExtShadowModel_c *sm;
    Matrix4x3_FromRotationXYZExt(&mAnmModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;
    t = mPos.y - mSpawnPos.y;
    if (t <= FX32_CONST(1))
        t = FX32_CONST(1);
    DropShadowRadHeight(mShadowModel, mAnmModel.mat4x3, FX32_CONST(350) - FX_MUL(t, WANWAN_SHADOW_DEPTH_SCALE), t + FX32_CONST(40),
                        WANWAN_SHADOW_ALPHA);
    identity = IDENTITY_MATRIX4X3;
    sm = mLinkShadows;
    i = 0;
    m = mLinkModels;
    e = this;
    o = this;
    for (; i < WANWAN_NUM_LINKS; i++) {
        m->mat4x3 = identity;
        o->mLinkModels[0].mat4x3.t.x = e->mLinkPos[0].x >> 3;
        o->mLinkModels[0].mat4x3.t.y = e->mLinkPos[0].y >> 3;
        o->mLinkModels[0].mat4x3.t.z = e->mLinkPos[0].z >> 3;
        t = e->mLinkPos[0].y - mSpawnPos.y;
        if (t <= WANWAN_SHADOW_MIN_HEIGHT)
            t = WANWAN_SHADOW_MIN_HEIGHT;
        DropShadowRadHeight(*sm, m->mat4x3, FX32_CONST(120) - FX_MUL(t, WANWAN_SHADOW_DEPTH_SCALE), t + FX32_CONST(40), WANWAN_SHADOW_ALPHA);
        m++;
        e = (daWanwan_c *)((char *)e + sizeof(Vector3));
        o = (daWanwan_c *)((char *)o + sizeof(dExtSimpleModel_c));
        sm++;
    }
}

/* Forward chain: head at the actor, then links 1..6, carrying mLinkDelta. */
void daWanwan_c::UpdateChainSegments() {
    int yoff;
    Vector3 dvec;
    Vector3 head;
    Vector3 rotated;
    Vector3 saved;
    Vector3 linkPos;
    Vector3 sum;
    Vector3 diff;
    Vector3 mul;
    int scale;
    Vector3 *seg;
    Vector3 *dst;
    int *bound;
    int state;
    short angY;
    short angX;
    Vector3 *prev;
    int i;

    head.x = 0;
    head.y = 0;
    rotated.x = 0;
    rotated.y = 0;
    rotated.z = 0;
    head.z = -kRestLift;

    /* setup order is load-bearing: seg before state so add/cmp schedule matches */
    seg = &mLinkPos[1];
    dst = &mLinkDelta[1];
    state = mState;
    bound = mLinkFloorY;
    scale = WANWAN_LINK_SCALE;
    yoff = -FX32_CONST(5);

    if (state == STATE_ATTACK || state == STATE_BOMB_DAMAGE) {
        if (mChainBroken == 0) {
            scale += FX32_CONST(7.5);
            yoff = 0;
        } else {
            scale += WANWAN_BROKEN_CHAIN_SCALE_BONUS;
        }
    }

    Matrix4x3_FromRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    MTX_MultVec43(&head, &gScratchMtx, &rotated);
    Vec3_Add(&linkPos, &mPos, &rotated);
    saved.x = linkPos.x;
    saved.y = linkPos.y;
    saved.z = linkPos.z;
    mLinkPos[0].x = linkPos.x;
    mLinkPos[0].y = saved.y;
    mLinkPos[0].z = saved.z;

    head.z = mChainExtension;
    head.x = 0;
    head.y = 0;
    rotated.x = 0;
    rotated.y = 0;
    rotated.z = 0;
    i = 1;

    for (; i < WANWAN_NUM_LINKS; i++, bound++) {
        if (i == 0)
            prev = &saved;
        else
            prev = seg - 1;

        dvec.x = (seg->x - prev->x) + dst->x;
        dvec.z = (seg->z - prev->z) + dst->z;
        {
            int t = (seg->y + dst->y) + yoff;
            if (t <= *bound)
                t = *bound;
            dvec.y = t - prev->y;
        }

        angY = cstd::atan2(dvec.x, dvec.z);
        angX = (short)(-cstd::atan2(dvec.y, Vec3_HorzLen(&dvec)));
        Matrix4x3_FromRotationY(&gScratchMtx, angY);
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, angX);
        MTX_MultVec43(&head, &gScratchMtx, &rotated);

        dst->x = seg->x;
        dst->y = seg->y;
        dst->z = seg->z;
        Vec3_Add(&sum, prev, &rotated);
        seg->x = sum.x;
        seg->y = sum.y;
        seg->z = sum.z;
        Vec3_Sub(&diff, seg, dst);
        Vec3_MulScalar(&mul, &diff, scale);
        dst->x = mul.x;
        dst->y = mul.y;
        dst->z = mul.z;

        if (*bound <= mSpawnPos.y)
            *bound = mSpawnPos.y + FX32_CONST(40);

        seg++;
        dst++;
    }
}

/* Backward chain, from the stump end (link 6) toward the head: each link is
 * pulled to mChainExtension from the one behind it, link 6 from a point
 * 0x1e000 above the stump. */
void daWanwan_c::CapChainToPivot() {
    Vector3 dir;
    Vector3 head;
    Vector3 rotated;
    Vector3 sum;
    Vector3 prevpos;
    Vector3 diff;
    Vector3 delta;
    Vector3 scaled;
    Vector3 mul;
    short angY;
    Vector3 *target;
    Vector3 *cur;
    u32 cursor;
    short angX;
    int i;
    int z;

    /* This setup runs twice. Without the first copy the body is 28 bytes
       shorter. */
    z = mChainExtension;
    head.x = 0;
    head.y = 0;
    head.z = z;
    rotated.x = 0;
    rotated.y = 0;
    rotated.z = 0;

    prevpos.x = mSpawnPos.x;
    {
        int py = mSpawnPos.y;
        prevpos.y = py;
        prevpos.z = mSpawnPos.z;
        prevpos.y = py + FX32_CONST(30);
    }

    z = mChainExtension;
    head.x = 0;
    head.y = 0;
    head.z = z;
    rotated.x = 0;
    rotated.y = 0;
    rotated.z = 0;

    cursor = (u32)&mLinkPos[WANWAN_NUM_LINKS - 1];
    i = WANWAN_NUM_LINKS - 1;
    do {
        cur = (Vector3 *)cursor;
        target = (i == WANWAN_NUM_LINKS - 1) ? &prevpos : cur + 1;
        Vec3_Sub(&diff, cur, target);
        dir.x = diff.x;
        dir.y = diff.y;
        dir.z = diff.z;
        angY = cstd::atan2(dir.x, dir.z);
        angX = (short)(-cstd::atan2(dir.y, Vec3_HorzLen(&dir)));
        Matrix4x3_FromRotationY(&gScratchMtx, angY);
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, angX);
        MTX_MultVec43(&head, &gScratchMtx, &rotated);
        sum.x = cur->x;
        sum.y = cur->y;
        sum.z = cur->z;
        Vec3_Add(&delta, target, &rotated);
        cur->x = delta.x;
        cur->y = delta.y;
        cur->z = delta.z;
        Vec3_Sub(&scaled, cur, &sum);
        Vec3_MulScalar(&mul, &scaled, WANWAN_LINK_SCALE);
        sum.x = mul.x;
        sum.y = mul.y;
        sum.z = mul.z;
        --i;
        /* Advance a target address; convert only valid elements above. */
        cursor -= sizeof(*cur);
    } while (i >= 0);
}

/* Blend the actor position into the chain. Integer (7-i)/7 is 1 only for i == 0. */
void daWanwan_c::PinChainToHead() {
    Vector3 *p;
    int i;
    Vector3 diff;
    Vector3 scaled;

    Vec3_Sub(&diff, &mPos, &mLinkPos[0]);
    p = &mLinkPos[0];
    i = 0;
    do {
        Vec3_MulScalar(&scaled, &diff, (WANWAN_NUM_LINKS - i) / WANWAN_NUM_LINKS);
        VEC_Add(p, &scaled, p);
        i++;
        p++;
    } while (i < WANWAN_NUM_LINKS);
}

/* Hit response. Egg (actor 9, hit 0x2000) pops the scale into state 0.
 * Explosion (0x4000) and a Bob-omb (0xce) go to state 4. A mega hit from
 * the player (0xbf, hit 0x10) starts the bite (state 5) and hurts when facing. */
void daWanwan_c::HandleCylinderHit() {
    dActor_c *other;
    unsigned id;
    int ang;

    if ((unsigned)(mState - STATE_ESCAPE_DEMO) <= STATE_BOMB_DAMAGE - STATE_ESCAPE_DEMO)
        return;
    id = mdCcAcPos_c.otherOwner;
    if (id == 0)
        return;
    other = dActor_c::FindWithID(id);
    if (other == 0)
        return;

    if (IsActorID(other, kYoshiEggId)) {
        if (mdCcAcPos_c.hitFlags & DCC_EGG) {
            mScale.x = FX32_CONST(2);
            mScale.y = mScale.x;
            mScale.z = mScale.y;
            SetState(STATE_WAIT);
            return;
        }
    }

    if (mdCcAcPos_c.hitFlags & DCC_EXPLOSION) {
        mScale.x = FX32_CONST(2);
        mScale.y = mScale.x;
        mScale.z = mScale.y;
        SetState(STATE_BOMB_DAMAGE);
        return;
    }

    if (IsActorID(other, kPlayerActorId)) {
        ang = Vec3_HorzAngle(&mPos, &other->mPos);
        if (mdCcAcPos_c.hitFlags & DCC_MEGA_CHARACTER) {
            SetState(STATE_GIANT_DAMAGE);
            mPrevAngle.y = other->mAngle.y;
        }
        if (AngleDiff(ang, mAngle.y) < DEG(90)) {
            Vector3 v;
            v.x = mPos.x;
            v.y = mPos.y;
            v.z = mPos.z;
            ((daPly_c *)other)->Hurt(v, WANWAN_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
        }
    }

    if (mState == STATE_BOMB_DAMAGE)
        return;
    if (IsActorID(other, kBobOmbActorId)) {
        ((daBmb_c *)other)->Explode();
        SetState(STATE_BOMB_DAMAGE);
    }
}

/* Pull the chomp back inside chainExtension * 7 + 200 of the spawn point.
 * A fully extended lunge (state 2, extension 0x64000) also kills both speeds. */
void daWanwan_c::RestrictToChain() {
    Vector3 v;
    Vector3 out;
    int len;
    int lim;
    Vec3_Sub(&v, &mPos, &mSpawnPos);
    len = VEC_Mag(&v);
    lim = mChainExtension * WANWAN_NUM_LINKS + kRestLift;
    if (len <= lim)
        return;
    v.x = FX_MUL(v.x, FX_Div(lim, len));
    v.y = FX_MUL(v.y, FX_Div(lim, len));
    v.z = FX_MUL(v.z, FX_Div(lim, len));
    Vec3_Add(&out, &mSpawnPos, &v);
    mPos.x = out.x;
    mPos.y = out.y;
    mPos.z = out.z;
    if (mState != STATE_ATTACK)
        return;
    if (mChainExtension == kChainMax) {
        mHorzSpeed = 0;
        mSpeed.y = 0;
    }
}

/* Landing one-shot. Sound 0x39 at camera-space position, then the dust. */
void daWanwan_c::PlayLandingEffects() {
    PlayBank3SoundAt(NCS_SE_SCT_WANWAN_WALK, &mCamSpacePos);
    HugeLandingDust(true);
}

/* Start the release cutscene when the stump's mStepsLeft is 0 and the player
 * accepts the no-control lock. */
int daWanwan_c::TryStartReleaseCutscene() {
    daObjPile_c *stump = (daObjPile_c *)dActor_c::FindWithID(mStumpUniqueID);
    if (stump->mStepsLeft == 0 && ClosestPlayer()->SetNoControlState(PLAYER_NOCTRL_FACE_CAMERA, -1, 0) != 0) {
        SetState(STATE_ESCAPE_DEMO);
        mChainBroken = 1;
        return 1;
    }
    return 0;
}

typedef void (daWanwan_c::*WanwanPmf)();

/* The descriptor objects the initializer copies into the table. */
extern "C" WanwanPmf sStateWaitInitPmf;
extern "C" WanwanPmf sStateWaitMainPmf;
extern "C" WanwanPmf sStateWalkInitPmf;
extern "C" WanwanPmf sStateWalkMainPmf;
extern "C" WanwanPmf sStateAttackInitPmf;
extern "C" WanwanPmf sStateAttackMainPmf;
extern "C" WanwanPmf sStateEscapeDemoInitPmf;
extern "C" WanwanPmf sStateEscapeDemoMainPmf;
extern "C" WanwanPmf sStateBombDamageInitPmf;
extern "C" WanwanPmf sStateBombDamageMainPmf;
extern "C" WanwanPmf sStateGiantDamageInitPmf;
extern "C" WanwanPmf sStateGiantDamageMainPmf;

/* The state-name strings the table's name pointers reference. */
extern "C" char sWaitStateName[]; /* WAIT */
extern "C" char sWalkStateName[]; /* WALK */
extern "C" char sAttackStateName[]; /* ATTACK */
extern "C" char sEscapeDemoStateName[]; /* ESCAPE_DEMO */
extern "C" char sBombDamageStateName[]; /* BOMB_DAMAGE */
extern "C" char sGiantDamageStateName[]; /* GIANT_DAMAGE */

struct WanwanStateRow {
    WanwanPmf enter;
    WanwanPmf update;
    const char *name;
};
extern "C" WanwanStateRow sWanwanStates[6];

void daWanwan_c::UpdateState() {
    (this->*sWanwanStates[mState].update)();
}

void daWanwan_c::SetState(int i) {
    mState = i;
    (this->*sWanwanStates[mState].enter)();
}

/* State 0 enter: stop, hold for 0x78 frames, play the idle BCA. */
void daWanwan_c::StateWaitInit() {
    mSpeed.y = 0;
    mHorzSpeed = 0;
    mActionTimer = WANWAN_WAIT_FRAMES;
    SetChompAnim(this, gWanwanWaitAnimationFile);
}

/* State 0 update: scale back to 1.0, then idle. */
void daWanwan_c::StateWaitMain() {
    mSpeed.y = 0;
    ApproachLinear(mScale.x, FX32_ONE, FX32_CONST(0.3125));
    mScale.z = mScale.x;
    mScale.y = mScale.z;
    if (DecIfAbove0_Short(&mActionTimer) != 0)
        return;
    SetState(STATE_WALK);
}

/* State 1 enter: gravity back on, idle BCA, 0x78-frame pause. */
void daWanwan_c::StateWalkInit() {
    mSpeed.y = 0;
    mVertAccel = -FX32_CONST(2);
    mActionTimer = WANWAN_WAIT_FRAMES;
    SetChompAnim(this, gWanwanWaitAnimationFile);
}

/* State 1 update. Tries the release, turns toward mTargetAngY, and on the
 * ground lunges (state 2) when the player is close and in front. */
void daWanwan_c::StateWalkMain() {
    if (TryStartReleaseCutscene())
        return;
    ApproachAngle(&mAngle.x, 0, WANWAN_PITCH_DIVISOR, DEG(2.8125), DEG(0.703125));
    DecIfAbove0_Short(&mActionTimer);
    ApproachLinear(mChainExtension, kChainSlack, FX32_ONE);
    ApproachLinear(mAngle.y, mTargetAngY, WANWAN_TURN_STEP);
    ApproachLinear(mHorzSpeed, 0, FX32_CONST(0.25));
    if (mIsOnGround) {
        int d = DistToCPlayer();
        mTargetAngY = HorzAngleToCPlayer();
        mPrevAngle.y = mAngle.y;
        mHorzSpeed = FX32_CONST(10);
        mSpeed.y = FX32_CONST(20);
        mUnusedAngle = 0;
        if (d < FX32_CONST(1280) && AngleDiff(mTargetAngY, mAngle.y) < DEG(11.25) && mActionTimer == 0) {
            SetState(STATE_ATTACK);
        }
    }
    static_cast<dExtFrameCtrl_c &>(mAnmModel).Advance();
}

/* State 2 enter: sound 0x3a, lunge BCA, launch along the vertical angle to
 * the player (raised 0x50000). The third argument of the sound call is real
 * in this body; the two-argument definition ignores it. */
void daWanwan_c::StateAttackInit() {
    Vector3 tgt;
    daPly_c *player;
    int a;
    int v;

    mVertAccel = 0;
    PlayBank3SoundAt(NCS_SE_SCT_WANWAN_ATTACK, &mCamSpacePos);
    SetChompAnim(this, gWanwanAttackAnimationFile);
    player = ClosestPlayer();

    /* ROM load order: y, z, x — then y+0x50000, store x, setup call, store y/z */
    {
        int y = player->mPos.y;
        int z = player->mPos.z;
        int x = player->mPos.x;
        tgt.x = x;
        tgt.y = y + FX32_CONST(80);
        tgt.z = z;
    }

    a = (unsigned short)Vec3_VertAngle(&mPos, &tgt);
    mSpeed.y = -FX_MUL(FX_SinIdx(a >> 4), FX32_CONST(140));
    v = mSpeed.y;
    if (v < FX32_CONST(5))
        v = FX32_CONST(5);
    else if (v > FX32_CONST(45))
        v = FX32_CONST(45);
    mSpeed.y = v;
    mHorzSpeed = FX_MUL(FX_CosIdx(a >> 4), FX32_CONST(140));
    mActionTimer = WANWAN_ATTACK_HOLD_FRAMES;
}

/* State 2 update: stretch the leash to kChainMax, then back to idle. */
void daWanwan_c::StateAttackMain() {
    if (TryStartReleaseCutscene())
        return;
    if (!ApproachAsymptoticMinStep(&mChainExtension, kChainMax, WANWAN_CHAIN_STRETCH_RATE, FX32_CONST(16), WANWAN_CHAIN_STRETCH_RATE) &&
        !DecIfAbove0_Short(&mActionTimer))
        SetState(STATE_WALK);
    static_cast<dExtFrameCtrl_c &>(mAnmModel).Advance();
}

/* State 3 enter: idle BCA, snap back to the rest height, clear clip flags. */
void daWanwan_c::StateEscapeDemoInit() {
    SetChompAnim(this, gWanwanWaitAnimationFile);
    mSpeed.y = 0;
    mHorzSpeed = 0;
    mVertAccel = -FX32_CONST(2);
    mReleaseStep = ESCAPE_STEP_FACE_PLAYER;
    mUnusedAngle = 0;
    mActionTimer = WANWAN_ESCAPE_STEP_FRAMES;
    mFlags &= ~(MFLAG_CLIP_BEHAVIOR | MFLAG_CLIP_RENDER);
    mPos.y = mSpawnPos.y + kRestLift;
}

/* State 3 update: the fence-break cutscene. mReleaseStep is the phase. */
void daWanwan_c::StateEscapeDemoMain() {
    daObjWanwanShutter_c *fence;
    Vector3 partnerPos;
    s16 angleToPlayer;
    s16 angleToAnchor;
    dCamera_c *camera;

    Sound::PlaySecretSound(this, &mSecretSound);
    fence = (daObjWanwanShutter_c *)dActor_c::FindWithID(mFenceUniqueID);
    {
        s32 *src = &fence->mPos.x;
        partnerPos.x = src[0];
        partnerPos.y = src[1];
        partnerPos.z = src[2];
        ApproachAngle(&mAngle.x, 0, WANWAN_PITCH_DIVISOR, DEG(2.8125), DEG(0.703125));
    }
    camera = gCamera;
    angleToPlayer = HorzAngleToCPlayer();
    angleToAnchor = Vec3_HorzAngle(&mPos, &mSpawnPos);
    /* Steps 0-6 make the chomp the camera's mFocusActor. */
    switch (mReleaseStep) {
    case ESCAPE_STEP_FACE_PLAYER:
        camera->mFocusActor = this;
        if (ApproachLinear(mAngle.y, angleToPlayer, WANWAN_AIM_STEP) != 0 &&
            DecIfAbove0_Short(&mActionTimer) == 0)
            mReleaseStep++;
        mPrevAngle.y = mAngle.y;
        break;
    case ESCAPE_STEP_HOP_1:
    case ESCAPE_STEP_HOP_2:
    case ESCAPE_STEP_HOP_3:
    case ESCAPE_STEP_HOP_4:
        camera->mFocusActor = this;
        ApproachLinear(mHorzSpeed, 0, FX32_CONST(0.25));
        if (mIsOnGround != 0) {
            mPrevAngle.y = (s16)(angleToAnchor + DEG(45));
            mAngle.y = mPrevAngle.y;
            mSpeed.y = FX32_CONST(50);
            mHorzSpeed = FX32_CONST(30);
            mReleaseStep++;
        }
        break;
    case ESCAPE_STEP_HOP_TO_ANCHOR:
        camera->mFocusActor = this;
        ApproachLinear(mHorzSpeed, 0, FX32_CONST(0.25));
        if (mIsOnGround != 0) {
            mPrevAngle.y = angleToAnchor;
            mAngle.y = mPrevAngle.y;
            mSpeed.y = FX32_CONST(50);
            mHorzSpeed = FX32_CONST(30);
            mReleaseStep++;
            if (fence->mDisabled != 0)
                mReleaseStep = ESCAPE_STEP_LAND;
        }
        break;
    case ESCAPE_STEP_LUNGE_AT_FENCE: {
        camera->mFocusActor = this;
        ApproachLinear(mReleaseSpeed, FX32_ONE, FX32_CONST(0.25));
        if (mIsOnGround != 0) {
            SetChompAnim(this, gWanwanAttackAnimationFile);
            mAngle.y = Vec3_HorzAngle(&mPos, &partnerPos);
            mPrevAngle.y = mAngle.y;
            mSpeed.y = FX32_CONST(20);
            mReleaseSpeed = kChainMax;
        }
        {
            Vector3 target = partnerPos;
            target.x += FX_MUL(FX_SinIdx((u16)fence->mAngle.y >> 4), FX32_CONST(150));
            target.z += FX_MUL(FX_CosIdx((u16)fence->mAngle.y >> 4), FX32_CONST(150));
            if (Vec3_ApproachHorz(&mPos, &target, mReleaseSpeed) != 0) {
                mReleaseStep++;
                mPrevAngle.y = (s16)(Vec3_HorzAngle(&mPos, &partnerPos) + DEG(180));
                mHorzSpeed = FX32_CONST(40);
                mSpeed.y = FX32_CONST(10);
                fence->Break();
            }
        }
        break;
    }
    case ESCAPE_STEP_LAND:
        if (mIsOnGround != 0) {
            SetChompAnim(this, gWanwanWaitAnimationFile);
            mPrevAngle.y = Vec3_HorzAngle(&mPos, &partnerPos);
            mActionTimer = WANWAN_ESCAPE_STEP_FRAMES;
            mAngle.y = mPrevAngle.y;
            if (fence->mDisabled != 0) {
                mHorzSpeed = FX32_CONST(40);
                mSpeed.y = FX32_CONST(90);
            } else {
                mHorzSpeed = FX32_CONST(30);
                mSpeed.y = kChainSlack;
            }
            camera->SetFlag_3();
            mReleaseStep++;
        }
        break;
    case ESCAPE_STEP_WAIT_EVENT_END:
        if (DecIfAbove0_Short(&mActionTimer) == 0) {
            camera->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
            if (ClosestPlayer()->EndWatchEvent(PLAYER_NOCTRL_FACE_CAMERA) != 0) {
                mReleaseStep++;
                mActionTimer = WANWAN_ESCAPE_STEP_FRAMES;
            }
        } else {
            camera->SetLookAt(mPos);
        }
        break;
    case ESCAPE_STEP_WAIT_DESPAWN:
        if (DecIfAbove0_Short(&mActionTimer) == 0)
            MarkForDestruction();
        break;
    }
    static_cast<dExtFrameCtrl_c &>(mAnmModel).Advance();
}

/* State 4 enter: sound 0x3a and a hard upward speed. */
void daWanwan_c::StateBombDamageInit() {
    PlayBank3SoundAt(NCS_SE_SCT_WANWAN_ATTACK, &mCamSpacePos);
    mSpeed.y = FX32_CONST(300);
    mVertAccel = 0;
}

/* State 4 update. The early exits fall out of the bottom: the ROM leaves r0
 * alone on those paths, and a valueless return is not available to the host. */
void daWanwan_c::StateBombDamageMain() {
    ApproachLinear(mScale.x, FX32_ONE, FX32_CONST(0.3125));
    mScale.z = mScale.x;
    mScale.y = mScale.z;
    ApproachAngle(&mAngle.x, -DEG(90), WANWAN_PITCH_DIVISOR, DEG(22.5), DEG(5.625));
    if (ApproachAsymptoticMinStep(&mChainExtension, kChainMax, WANWAN_CHAIN_STRETCH_RATE, FX32_CONST(16), WANWAN_CHAIN_STRETCH_RATE) == 0) {
        if (DecIfAbove0_Short(&mActionTimer) == 0)
            SetState(STATE_WALK);
    }
}

/* State 5 enter: face mPrevAngle.y and launch. */
void daWanwan_c::StateGiantDamageInit() {
    mAngle.y = mPrevAngle.y;
    mActionTimer = WANWAN_DAMAGE_FRAMES;
    mHorzSpeed = kChainMax;
    mSpeed.y = kRestLift;
    mVertAccel = -FX32_CONST(10);
}

/* State 5 update: back to idle when the timer ends. On the ground the
 * vertical speed copies the horizontal one, which then brakes. */
void daWanwan_c::StateGiantDamageMain() {
    if (DecIfAbove0_Short(&mActionTimer) == 0)
        SetState(STATE_WALK);
    if (mIsOnGround != 0)
        mSpeed.y = mHorzSpeed;
    ApproachLinear(mHorzSpeed, 0, FX32_CONST(2));
}

/* Both variants come from the inline destructor in daWanwan_c.h.
 * That emits D1 then D0 and no D2, which is the ROM order. */

/* Order is the retail initializer: model 0x9c02, model 0x9c01, anim 0x9c04,
 * anim 0x9c03, then the six state rows. mwcc emits __sinit_d_a_wanwan.cpp
 * from these definitions. The table's enter/update fields copy from the ROM
 * PMF descriptors by value; the name pointers are the static part. */
/* Runtime asset handles. IDs below 0x8000 index overlay 0's file table;
   0x9c00 + n is file n of ARCHIVE/ar1.narc. */
enum daWanwan_c_AssetId {
    ASSET_CHAIN_BMD = 0x9c01,
    ASSET_WANWAN_BMD = 0x9c02,
    ASSET_WANWAN_ATTACK_BCA = 0x9c03,
    ASSET_WANWAN_WAIT_BCA = 0x9c04
};

ModelFile gWanwanModelFile(ASSET_WANWAN_BMD);
ModelFile gWanwanChainModelFile(ASSET_CHAIN_BMD);
AnimFile gWanwanWaitAnimationFile(ASSET_WANWAN_WAIT_BCA);
AnimFile gWanwanAttackAnimationFile(ASSET_WANWAN_ATTACK_BCA);

extern "C" WanwanStateRow sWanwanStates[6] = {
    {sStateWaitInitPmf, sStateWaitMainPmf, sWaitStateName},
    {sStateWalkInitPmf, sStateWalkMainPmf, sWalkStateName},
    {sStateAttackInitPmf, sStateAttackMainPmf, sAttackStateName},
    {sStateEscapeDemoInitPmf, sStateEscapeDemoMainPmf, sEscapeDemoStateName},
    {sStateBombDamageInitPmf, sStateBombDamageMainPmf, sBombDamageStateName},
    {sStateGiantDamageInitPmf, sStateGiantDamageMainPmf, sGiantDamageStateName},
};

/* Names and the collision offset. Pointer-to-member descriptors stay ROM
   copies: mwcc puts `&Method` in .bss and copies it from an @ temporary. */
char sWalkStateName[8] = "WALK";
char sWaitStateName[8] = "WAIT";
char sAttackStateName[8] = "ATTACK";
char sEscapeDemoStateName[12] = "ESCAPE_DEMO";
char sBombDamageStateName[12] = "BOMB_DAMAGE";
char sGiantDamageStateName[16] = "GIANT_DAMAGE";
int sWanwanContactOffset[3] = {0, 0xfff38000, 0};
