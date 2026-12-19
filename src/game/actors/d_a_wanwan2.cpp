//cpp
#include "Vector3s.h"
#include "GameMode.h"
#include "math/Approach.h"
/* daWanwan2_c -- the unchained Chain Chomp (registry profile WANWAN2).
 *
 * The chomp walks a path (param1's low byte is the path ID, mPathID) and
 * drags a six-link chain behind it: UpdateChain steps the links
 * (mLinkPos), UpdateBodyAndLinkMatrices builds the per-frame model and shadow
 * matrices, CheckChompContact handles contact (some hits start the
 * mHaltTimer and double the chomp's scale, a player it touches gets hurt) and
 * UpdateChainEndActor keeps the actor it spawned at the chain's last link
 * in step. ProbeFloorBelow is the floor probe. Behavior runs a state
 * through the pointer-to-member pair mStatePair (+0x668): SetState
 * enters a state and calls its first member, Behavior calls the second each
 * frame.
 *
 * Units, for the numbers below: positions, speeds and scales are 20.12 fixed
 * point (0x1000 = 1 unit, or 1.0 for a scale; a speed of 0x1000 is 1 unit per
 * frame); angles are 16 bit (0x10000 = a full turn, 0x4000 = a quarter turn);
 * model and shadow matrices take a position >> 3.
 * The only state table, sWanwan2WalkState, is seeded by the module's
 * static initializer from the constants at sWalkEnterPmf
 * (Wanwan2_EnterWalk, the enter) and sWalkExecutePmf
 * (Wanwan2_ExecuteWalk, the execute).
 *
 * Those two constants sit straight after daIbl_c's 31-slot vtable, which is why a vtable scan read three extra
 * slots into daIbl_c and once labelled Wanwan2_ExecuteWalk a daIbl_c
 * "Kill". Neither is a virtual function of either class: both run on this
 * class's fields.
 *
 * `#pragma defer_codegen off` keeps this file in ROM order.
 *
 * leftovers:
 * - The eight helpers keep their C-ABI cartridge names (their original
 *   method names are not recovered). Five take the chomp as a
 *   daWanwan2_c * and SetState takes the ChompPmfSelf stand-in;
 *   ProbeFloorBelow and UpdateBodyAndLinkMatrices stay `char *` because
 *   include/decl_common.h declares them that way and check_decl_agreement
 *   compares the two. Wanwan2_ExecuteWalk and Wanwan2_EnterWalk are the
 *   state pair's members, called through ChompPmfSelf rather than as methods.
 *   They stay free functions taking the chomp: the two PMF constants
 *   (sWalkExecutePmf, sWalkEnterPmf) are defined here as static
 *   {address, 0} pairs, and only a free function's address can initialize
 *   one. A real `&daWanwan2_c::...` constant, here or in the state record,
 *   makes mwcc copy it at run time (a 0x12c static initializer, not 0xf4).
 * - UpdateBodyAndLinkMatrices reaches the link positions and the link models'
 *   translations through two raw char pointers that start at the chomp,
 *   and InitResources' link seeding loop does the same. Written as
 *   Vector3 * / dExtSimpleModel_c * walking the member arrays, both forms measure
 *   different from the ROM here, so those reads keep their offsets,
 *   commented.
 * - gGameMode is the game-mode byte (CURRENT_GAMEMODE in
 *   symbols/verified.tsv); this class tests it for 1 in two places
 *   (UpdateChainEndActor and Behavior) and no name for that mode is
 *   recovered here. The sound IDs 0x39 and 0x3a are named by when they
 *   play, not by what they sound like.
 * - mMuteSoundTimer is counted down and tested by Behavior but nothing in this
 *   class's source sets it; mUnusedAlpha, mUnusedCount and mUnusedWord are set by
 *   InitResources and never read here; mUnusedLinkAngles is only constructed and
 *   destroyed. The only state in the state table is the walking one, and
 *   the word at +0x440 of the star UpdateChainEndActor spawns is only
 *   known to be tested for 5.
 */

#pragma defer_codegen off

#include "daWanwan2_c.h"
#include "types.h"
#include "nitro/fx/fx.h"
#include "common.h"
#include "SpawnInfo.h"
#include "SharedFilePtr.h"
#include "PathPtr.h"
#include "dBgCh_Lin.h"
#include "daPly_c.h"
#include "daStar_c.h"
#include "dActor_c.h"
#include "dCc_c.h"
#include "nitro/fx/fx_trig.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"

namespace cstd {
s16 atan2(s32, s32);
}

/* Actor IDs from symbols/actor_debug_names.tsv. */
#define WANWAN2_HALT_FRAMES 90  /* mHaltTimer set by an explosion, mega or egg hit */
#define WANWAN2_SHADOW_ALPHA 15
#define WANWAN2_NUM_LINKS 6              /* chain links: mModels / mLinkPos entries (the head is separate) */
#define WANWAN2_CHAIN_END (WANWAN2_NUM_LINKS - 1) /* the last link, where the chain-end star / silver star sits */
#define WANWAN2_HURT_DAMAGE 2            /* Hurt's second argument when the chomp hits another player */
#define WANWAN2_VS_STAR_PARAM 0x30       /* star param1 kind 3 (bits 4..5), ORed with the star id in mSpawnParam */
#define WANWAN2_LINK_DAMPING 0xbb8       /* each link keeps this fraction (0.73) of its position correction as velocity */
#define WANWAN2_COIN_SPAWN_BEHAVIOR 2    /* param1 of the VS coin: coin behavior 2 */
#define WANWAN2_COIN_LAUNCH_SPEED_Y 4    /* initial upward speed of a VS coin, units per frame */
#define WANWAN2_COIN_INTERVAL_FRAMES 200 /* VS coins drop this often (mCoinTimer reload) */
#define WANWAN2_TURN_DIVISOR 0x10        /* ApproachAngle divisor: a sixteenth of the remaining angle per frame */
#define WANWAN2_TURN_BAND 0x20           /* ... ApproachAngle band */
#define WANWAN2_PATH_PARAM_MASK 0xff     /* param1 low byte: path id; 0xff means path 0 */
#define WANWAN2_SPAWN_PARAM_SHIFT 8      /* param1 bits 8..11: mSpawnParam */
#define WANWAN2_SPAWN_PARAM_MASK 0xf
#define WANWAN2_UNUSED_ALPHA 0x1f        /* mUnusedAlpha, never read */
#define WANWAN2_UNUSED_COUNT 3           /* mUnusedCount, never read */

enum {
    daWanwan2_ACTOR_YOSHI_EGG   = 9,
    daWanwan2_ACTOR_STAR        = 0xb2,   /* 178, a daStar_c profile */
    daWanwan2_ACTOR_SILVER_STAR = 0xb3,   /* 179, a daStar_c profile too */
    daWanwan2_ACTOR_STARBASE    = 0xb4,   /* 180 */
    daWanwan2_ACTOR_PLAYER      = 0xbf,   /* 191 */
    daWanwan2_ACTOR_COIN        = 0x120   /* 288 */
};

/* Bits of the chomp's dCc_c hitFlags (mdCcAcPos_c.hitFlags). dCc_c.h says its
   bit table is a best-effort reading, and proves only the explosion and egg
   bits; these name the table's entries. */
enum {
    daWanwan2_HIT_MEGA      = 0x10,     /* the table's "mega character" */
    daWanwan2_HIT_EGG       = 0x2000,   /* proven: dActor_c::FindEgg's mask */
    daWanwan2_HIT_EXPLOSION = 0x4000    /* proven: FindExplosionActor's mask */
};

/* Sound IDs, as the callers pass them to PlayBank3SoundAtPosition (with the chomp's
   camera-space position); named by when they play, not by what they are. */
enum {
    daWanwan2_SND_FLOOR_HIT   = 0x39,   /* the floor probe hit, in Behavior's walking path */
    daWanwan2_SND_COIN_SPAWN  = 0x3a    /* Behavior's COIN spawn (played whether or not Spawn returned an actor) */
};

/* The daPly_c::Hurt call and chain-link arithmetic below use NitroSDK
   VecFx32; the collision offset uses the real Vector3 interface. */

/* The state machine's pointer-to-member pair. The `self` type is a stand-in,
   NOT the real dActor_c: a pointer-to-member on a non-polymorphic,
   single-base class is laid out differently from one on the real class, so
   the shape here is codegen, not decoration, and binding it to the real
   dActor_c makes mwccarm abort with an internal compiler error. */
struct ChompPmfSelf;
typedef int (ChompPmfSelf::*ChompPmf)();
struct ChompState {
    ChompPmf enter;     /* SetState calls it on entry */
    ChompPmf execute;   /* Behavior calls it every frame */
};
struct ChompPmfSelf {
    char pad[0x668];
    ChompState *state;  /* 0x668, daWanwan2_c::mStatePair */
};

extern ModelFile gWanwan2ModelFile;
extern ModelFile gWanwan2ChainModelFile;
extern AnimFile gWanwan2WaitAnimationFile;
extern AnimFile gWanwan2AttackAnimationFile;

struct Vector3_16;
struct dCc_c;

void PlayBank3SoundAtPosition(unsigned int, const Vector3 *);
void LoadSilverStarAndNumber();
void UnloadSilverStarAndNumber();

extern ModelFile gStarBoxModelFile;
extern ChompState sWanwan2WalkState;
int Wanwan2_ExecuteWalk(daWanwan2_c *);
int Wanwan2_EnterWalk(daWanwan2_c *);
int sWalkExecutePmf[2] = {(int)&Wanwan2_ExecuteWalk, 0};
int sWalkEnterPmf[2] = {(int)&Wanwan2_EnterWalk, 0};
s32 sContactBodyOffset[3] = {0, -0xa0000, 0};
extern unsigned char gGameMode;

/* -------------------------------------------------------------------------- */
/* The compiler emits the whole body.
 *
 * One vtable store and ten teardowns, every one a consequence of
 * `struct daWanwan2_c : dEnemyBase_c` and the members that declaration
 * types. Five of them are arrays, and the compiler's own loops reproduce the
 * ROM's __cxa_vec_cleanup calls with the same counts and strides -- which is
 * what makes this body the evidence for the header rather than a
 * transcription of it. D0 is the same teardown followed by dEnemyBase_c's
 * inline operator delete. */
daWanwan2_c::~daWanwan2_c()
{
}

/* -------------------------------------------------------------------------- */
/* The floor probe: a vertical line from 10 units above the chomp (0xa000) to
   184 units below it (0xb8000). Returns 1 on a hit. */
int daWanwan2_c::ProbeFloorBelow() {
    Vector3 va;
    Vector3 vb;
    int ya, yb;
    dBgCh_Lin line1;
    dBgCh_Lin line2;
    va.x = 0; va.y = 0; va.z = 0;
    vb.x = 0; vb.y = 0; vb.z = 0;
    va.x = mPos.x;
    ya = mPos.y;
    va.y = ya;
    va.z = mPos.z;
    vb.x = mPos.x;
    yb = mPos.y;
    vb.y = yb;
    vb.z = mPos.z;
    va.y = ya + FX32_CONST(10);
    vb.y = yb - FX32_CONST(184);
    line1.SetObjAndLine(va, vb, (dActor_c *)this);
    if (line1.DetectClsn()) {
        return 1;
    }
    return 0;
}

/* -------------------------------------------------------------------------- */
/* Contact. Moves the collision body to the chomp (the offset in
   sContactBodyOffset is {0, -0xa0000, 0}, i.e. -160 units in Y), then looks
   at the actor whose uniqueID is in mdCcAcPos_c.otherOwner, if it still
   exists. Any of these hits sets mHaltTimer to 90 and the scale to 2.0,
   which Behavior eases back to 1.0: the explosion bit, the mega-character bit,
   or the egg bit when that actor is a YOSHI_EGG. Otherwise, a daPly_c who is
   not vanished (mIsVanish) is hurt from the chomp's position. Was a C
   source; its `enum Bool` comparison temporaries are kept. */
enum Bool { FALSE, TRUE };

void daWanwan2_c::CheckChompContact() {
    Vector3 v;
    daPly_c *other;

    int flags;
    u32 id;

    v.x = sContactBodyOffset[0];
    v.y = sContactBodyOffset[1];
    v.z = sContactBodyOffset[2];
    this->mdCcAcPos_c.SetPosRelativeToActor(v);
    id = this->mdCcAcPos_c.otherOwner;
    if (id == 0) return;
    other = static_cast<daPly_c *>(dActor_c::FindWithID(id));
    if (other == 0) return;
    flags = this->mdCcAcPos_c.hitFlags;
    if (flags & daWanwan2_HIT_EXPLOSION) {
        this->mHaltTimer = WANWAN2_HALT_FRAMES;
        this->mScale.x = FX32_CONST(2); /* 2.0 */
        this->mScale.y = this->mScale.x;
        this->mScale.z = this->mScale.y;
        return;
    }
    if (flags & daWanwan2_HIT_MEGA) {
        this->mHaltTimer = WANWAN2_HALT_FRAMES;
        this->mScale.x = FX32_CONST(2); /* 2.0 */
        this->mScale.y = this->mScale.x;
        this->mScale.z = this->mScale.y;
        return;
    }

    {
        enum Bool b = (enum Bool)(other->actorID == daWanwan2_ACTOR_YOSHI_EGG);
        if (b != FALSE && (flags & daWanwan2_HIT_EGG)) {
            this->mHaltTimer = WANWAN2_HALT_FRAMES;
            this->mScale.x = FX32_CONST(2); /* 2.0 */
            this->mScale.y = this->mScale.x;
            this->mScale.z = this->mScale.y;
            return;
        }
    }
    {
        enum Bool b = (enum Bool)(other->actorID == daWanwan2_ACTOR_PLAYER);
        if (b == FALSE) return;
    }
    if (other->mIsVanish != 0)
        return;
    {
        Vector3 pos;
        pos.x = this->mPos.x;
        pos.y = this->mPos.y;
        pos.z = this->mPos.z;
        other->Hurt(pos, WANWAN2_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
    }
}

static inline int IsVsMode(void) {
    return gGameMode == GAME_MODE_VS;
}

/* -------------------------------------------------------------------------- */
/* The actor kept at the chain's last link (mLinkPos[WANWAN2_CHAIN_END]). While
   mChainEndActorID is 0 it is spawned (once Spawn succeeds): SILVER_STAR (0xb3) normally, or
   when gGameMode is 1 a STAR (0xb2, param mSpawnParam | 0x30) plus a
   STARBASE (0xb4) whose ID is not kept. Its uniqueID goes into
   mChainEndActorID, and afterwards the actor is pinned to the link every
   frame until it is gone or its +0x440 word (daStar_c's mState) reads 5;
   either latches mChainEndDone, clears mChainEndActorID and stops the
   updates. */
void daWanwan2_c::UpdateChainEndActor() {
    if (this->mChainEndDone != 0)
        return;

    if (!IsVsMode()) {
        if (this->mChainEndActorID == 0) {
            dActor_c *a = dActor_c::Spawn(daWanwan2_ACTOR_SILVER_STAR, 0, this->mLinkPos[WANWAN2_CHAIN_END], 0,
                                          this->mAreaId, -1);
            if (a != 0)
                this->mChainEndActorID = a->uniqueID;
        } else {
            dActor_c *a = dActor_c::FindWithID(this->mChainEndActorID);
            if (a != 0) {
                if (((daStar_c *)a)->mState == daStar_c::STATE_COLLECT_BEGIN) {
                    this->mChainEndDone = 1;
                    this->mChainEndActorID = 0;
                    return;
                }
                a->mPos.x = this->mLinkPos[WANWAN2_CHAIN_END].x;
                a->mPos.y = this->mLinkPos[WANWAN2_CHAIN_END].y;
                a->mPos.z = this->mLinkPos[WANWAN2_CHAIN_END].z;
                return;
            }
            this->mChainEndDone = 1;
            this->mChainEndActorID = 0;
        }
    } else {
        if (this->mChainEndActorID == 0) {
            dActor_c *a = dActor_c::Spawn(daWanwan2_ACTOR_STAR, this->mSpawnParam | WANWAN2_VS_STAR_PARAM,
                                          this->mLinkPos[WANWAN2_CHAIN_END], 0, this->mAreaId, -1);
            if (a != 0)
                this->mChainEndActorID = a->uniqueID;
            dActor_c::Spawn(daWanwan2_ACTOR_STARBASE, this->mSpawnParam | WANWAN2_VS_STAR_PARAM, this->mLinkPos[WANWAN2_CHAIN_END],
                            0, this->mAreaId, -1);
        } else {
            dActor_c *a = dActor_c::FindWithID(this->mChainEndActorID);
            if (a != 0) {
                if (((daStar_c *)a)->mState == daStar_c::STATE_COLLECT_BEGIN) {
                    this->mChainEndDone = 1;
                    this->mChainEndActorID = 0;
                    return;
                }
                a->mPos.x = this->mLinkPos[WANWAN2_CHAIN_END].x;
                a->mPos.y = this->mLinkPos[WANWAN2_CHAIN_END].y;
                a->mPos.z = this->mLinkPos[WANWAN2_CHAIN_END].z;
                return;
            }
            this->mChainEndDone = 1;
            this->mChainEndActorID = 0;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* The chain. It is anchored 250 units (0xfa000) behind the chomp along its
   rotation (gScratchMtx, MATRIX_SCRATCH_PAPER in symbols/verified.tsv, is
   built from mAngle.x/.y/.z). The anchor is kept in a local; it is also written
   into mLinkPos[0], but the loop overwrites that. mChainTimer is then
   stepped, and each of the six links (positions mLinkPos, velocities
   mLinkVel, lower Y bounds mLinkMinY) is placed in turn 50 units (0x32000)
   from the point before it (the anchor for link 0, else the previous link's
   new position), in the direction from that point to where the link would
   drift to: its position plus its velocity, with Y lowered by 2 units
   (0x2000) and then moved by -SINE_TABLE[idx * 2] scaled by 10 units
   (0xa000, rounded, >> 12). idx is angle16 >> 4, with angle16 =
   (mChainTimer << 12) + 0x2000 * link: each step advances the phase 1/16 of a
   turn and each link is offset 1/8 of a turn from the one before. The
   drifted Y is not allowed below mLinkMinY[link]. The link's velocity then
   becomes its movement times 3000/4096 (0xbb8); for link 0 that is the
   movement from the anchor, not from its old position. mLinkMinY[link] becomes
   the chomp's Y minus 200 units (0xc8000), or the link's own new Y if that
   bound ended up more than 200 units above it. Was a C source; the
   materialised mChainTimer address and the `added` copy are the shapes the ROM
   carries. */
void daWanwan2_c::UpdateChain() {
    Vector3 in, out, cur, delta, added, v48, v54, v60;
    Vector3 *pos, *vel, *src;
    int *heights;
    int loop;
    int angOff;
    int idx, val, ang, hlen;
    s16 angz;

    pos = this->mLinkPos;
    vel = this->mLinkVel;
    heights = this->mLinkMinY;

    in.z = -FX32_CONST(250); in.x = 0; in.y = 0;    /* 250 units behind */
    out.x = 0; out.y = 0; out.z = 0;

    Matrix4x3_FromRotationXYZExt(&gScratchMtx, this->mAngle.x, this->mAngle.y, this->mAngle.z);
    MTX_MultVec43(&in, &gScratchMtx, &out);
    Vec3_Add(&added, &this->mPos, &out);

    {
        int ax = added.x, ay = added.y, az = added.z;
        int *p6a0;
        int zin;
        loop = 0;
        cur.x = ax; cur.y = ay; cur.z = az;
        this->mLinkPos[0].x = ax;
        ay = cur.y;
        p6a0 = &this->mChainTimer;
        this->mLinkPos[0].y = ay;
        {
            int cz = cur.z;
            zin = 0x32000;     /* 50 units between links */
            this->mLinkPos[0].z = cz;
            {
                int c = *p6a0;
                *p6a0 = c + 1;
            }
        }
        in.z = zin;
        angOff = loop;
        in.x = 0;
        in.y = 0;
    }

    for (; loop < WANWAN2_NUM_LINKS; ) {
        if (loop != 0)
            src = pos - 1;
        else
            src = &cur;
        delta.x = vel->x + (pos->x - src->x);
        delta.z = vel->z + (pos->z - src->z);
        val = (pos->y + vel->y) - FX32_CONST(2) /* 2 units down */
              + FX_MUL(FX_SinIdx((u16)(s16)(angOff + (this->mChainTimer << 12)) >> 4), -FX32_CONST(10));
        if (val <= *heights) val = *heights;
        delta.y = val - src->y;
        ang = cstd::atan2(delta.x, delta.z);
        hlen = Vec3_HorzLen(&delta);
        angz = -cstd::atan2(delta.y, hlen);
        Matrix4x3_FromRotationY(&gScratchMtx, ang);
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, angz);
        MTX_MultVec43(&in, &gScratchMtx, &out);
        vel->x = pos->x; vel->y = pos->y; vel->z = pos->z;
        Vec3_Add(&v48, src, &out);
        pos->x = v48.x; pos->y = v48.y; pos->z = v48.z;
        Vec3_Sub(&v54, pos, vel);
        Vec3_MulScalar(&v60, &v54, WANWAN2_LINK_DAMPING);
        vel->x = v60.x; vel->y = v60.y; vel->z = v60.z;
        *heights = this->mPos.y - FX32_CONST(200); /* 200 units below the chomp */
        if (*heights - pos->y > FX32_CONST(200)) *heights = pos->y;
        angOff += DEG(45);
        vel++;
        pos++;
        loop++;
        heights = heights + 1;
    }
}

/* -------------------------------------------------------------------------- */
/* The walking state's execute member (sWalkExecutePmf, copied into
   sWanwan2WalkState.execute): advance the walk animation at full speed,
   then step the chain, the contact check and the chain-end actor. Formerly
   recovered as "RollingIronBall_Kill" / "daIbl_c::Kill, from vtable slot
   identity": the pointer-to-member constant that holds it follows daIbl_c's
   vtable directly, and that is the whole of the old claim. Was a C source. */
// leftover: member form DIFFs
int Wanwan2_ExecuteWalk(daWanwan2_c *c) {
    c->mAnmModel.speed = FX32_ONE; /* 1.0 */
    c->mAnmModel.Advance();
    c->UpdateChain();
    c->CheckChompContact();
    c->UpdateChainEndActor();
    return 1;
}

/* -------------------------------------------------------------------------- */
/* The walking state's enter member (sWalkEnterPmf): start the walk
   animation from gWanwan2WaitAnimationFile. Was a C source. */
// leftover: member form DIFFs
int Wanwan2_EnterWalk(daWanwan2_c *c) {
    c->mAnmModel.SetAnim((BCA_File *)gWanwan2WaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

/* -------------------------------------------------------------------------- */
/* Enter a state: store the pair in mStatePair (+0x668) and call its enter
   member, if it has one. */
int daWanwan2_c::SetState(ChompState *p) {
    ChompPmfSelf *c = (ChompPmfSelf *)this;
    c->state = p;
    ChompState *q = c->state;
    if (q->enter == 0) return 1;
    return (c->*(q->enter))();
}

/* -------------------------------------------------------------------------- */
/* The per-frame matrices: the body model's rotation (from mAngle.x/.y/.z) and
   position (mPos >> 3), its drop shadow (radius 350 units, depth 500 units,
   opacity 0xf), then for each of the six links an identity matrix at the
   link's position (mLinkPos >> 3) and a smaller drop shadow (radius 120
   units, depth 500 units). */
void daWanwan2_c::UpdateBodyAndLinkMatrices() {
    Matrix4x3 identity;
    int i;
    dExtSimpleModel_c *mdst;
    Matrix4x3_FromRotationXYZExt(&mAnmModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;
    DropShadowRadHeight(mShadowModel, mAnmModel.mat4x3, FX32_CONST(350), FX32_CONST(500), WANWAN2_SHADOW_ALPHA);
    identity = IDENTITY_MATRIX4X3;
    i = 0;
    mdst = mModels;
    for (; i < daWanwan2_NUM_LINKS; i++) {
        mdst->mat4x3 = identity;
        mModels[i].mat4x3.t.x = mLinkPos[i].x >> 3;
        mModels[i].mat4x3.t.y = mLinkPos[i].y >> 3;
        mModels[i].mat4x3.t.z = mLinkPos[i].z >> 3;
        DropShadowRadHeight(mShadowModels[i], mdst->mat4x3, FX32_CONST(120), FX32_CONST(500), WANWAN2_SHADOW_ALPHA);
        mdst++;
    }
}

/* -------------------------------------------------------------------------- */
/* Releases the five shared files InitResources loaded and unloads the silver
   star and number resources. */
int daWanwan2_c::CleanupResources()
{
    gStarBoxModelFile.Release();
    gWanwan2ModelFile.Release();
    gWanwan2ChainModelFile.Release();
    gWanwan2WaitAnimationFile.Release();
    gWanwan2AttackAnimationFile.Release();
    UnloadSilverStarAndNumber();
    return 1;
}

/* -------------------------------------------------------------------------- */
void daWanwan2_c::OnPendingDestroy()
{
}

/* -------------------------------------------------------------------------- */
/* The body is drawn with the actor's own scale (mScale) and five of
   the six link models are drawn. */
int daWanwan2_c::Render()
{
    mAnmModel.Render(&mScale);
    for (int i = 0; i < WANWAN2_NUM_LINKS - 1; i++)
        mModels[i].Render(0);
    return 1;
}

/* -------------------------------------------------------------------------- */
/* While mHaltTimer is nonzero after its count-down (set to 90 by contact, so
   89 frames) the state's execute member is not run, the chomp's scale eases
   back to 1.0 (0x500 a frame), its horizontal speed is 0, and when the floor
   probe hits its fall limit (mTerminalVelocity) is set to 0, and the collision
   body is cleared and updated. Otherwise it sets the fall limit to
   -60 units/frame (-0x3c000), runs the current state's execute member, moves
   at 23 units/frame (0x17000), and when the floor probe hits plays
   SND_FLOOR_HIT (unless mMuteSoundTimer is nonzero), sets its vertical speed to 20
   units/frame (0x14000) and kicks up landing dust. Every 200 frames
   (mCoinTimer) in game mode 1 (gGameMode is 1) it spawns a COIN at its
   position, its mPrevAngle.y set to 0x10000 / mPathNodeIndex (truncated to 16
   bits; this divides by zero if the index has wrapped to 0), its mSpeed.y to
   4 units/frame and its mSpeed.x and mSpeed.z to 0, playing SND_COIN_SPAWN
   (unless mMuteSoundTimer is nonzero; played even if Spawn returned no actor). It then turns
   toward the path node mPathNodeIndex: when it is closer than 400 units
   (0x190000) the index advances (back to 0 at mNumPathNodes) and the next
   node is fetched; mTargetAngle is the horizontal angle to the node,
   mPrevAngle.y eases toward it and mAngle.y copies mPrevAngle.y. The model
   matrices are rebuilt, and the collision body is updated only when a daPly_c
   exists and is not vanished. */
int daWanwan2_c::Behavior()
{
    DecIfAbove0_Short(&mCoinTimer);
    DecIfAbove0_Short(&mMuteSoundTimer);
    if (DecIfAbove0_Short(&mHaltTimer) != 0) {
        ApproachLinear(mScale.x, FX32_ONE, FX32_CONST(0.3125));
        mScale.z = mScale.x;
        mScale.y = mScale.z;
        UpdateBodyAndLinkMatrices();
        mHorzSpeed = 0;
        UpdatePos(&mdCcAcPos_c);
        if (ProbeFloorBelow() != 0) {
            mTerminalVelocity = 0;
        }
        mdCcAcPos_c.Clear();
        mdCcAcPos_c.Update();
        return 1;
    }

    mTerminalVelocity = -FX32_CONST(60);

    {
        ChompState *q = (ChompState *)mStatePair;
        if (q->execute != 0) {
            (((ChompPmfSelf *)this)->*(q->execute))();
        }
    }

    mHorzSpeed = FX32_CONST(23);
    UpdatePos(&mdCcAcPos_c);

    if (ProbeFloorBelow() != 0) {
        if (mMuteSoundTimer == 0) {
            PlayBank3SoundAtPosition(daWanwan2_SND_FLOOR_HIT, &mCamSpacePos);
        }
        mSpeed.y = FX32_CONST(20);
        HugeLandingDust(true);
    }

    if (IsVsMode() && mCoinTimer == 0) {
        int q16 = DEG(360) / mPathNodeIndex;
        short spd = (short)q16;
        ClosestPlayer();

        Vector3 v(0, WANWAN2_COIN_LAUNCH_SPEED_Y, 0);

        dActor_c *sp =
            dActor_c::Spawn(daWanwan2_ACTOR_COIN, WANWAN2_COIN_SPAWN_BEHAVIOR, mPos, (const Vector3_16 *)0, mAreaId, -1);
        if (mMuteSoundTimer == 0) {
            PlayBank3SoundAtPosition(daWanwan2_SND_COIN_SPAWN, &mCamSpacePos);
        }
        if (sp != 0) {
            sp->mPrevAngle.x = 0;
            sp->mPrevAngle.y = spd;
            sp->mPrevAngle.z = 0;
            int vx = v.x;
            int vy = v.y;
            sp->mSpeed.x = vx << 12;
            sp->mSpeed.y = vy << 12;
            sp->mSpeed.z = vx << 12;
        }
        mCoinTimer = WANWAN2_COIN_INTERVAL_FRAMES;
    }

    {
        Vector3 node;
        Vector3 diff;
        PathPtr path;
        path.FromID(mPathID);
        path.GetNode(node, mPathNodeIndex);

        Vec3_Sub(&diff, &mPos, &node);

        if (VEC_Mag(&diff) < FX32_CONST(400)) {
            mPathNodeIndex += 1;
            if (mPathNodeIndex >= mNumPathNodes) {
                mPathNodeIndex = 0;
            }
            path.GetNode(node, mPathNodeIndex);
        }

        short ang = Vec3_HorzAngle(&mPos, &node);
        mTargetAngle = ang;

        ApproachAngle(&mPrevAngle.y, mTargetAngle, WANWAN2_TURN_DIVISOR, WANWAN2_TURN_BAND, DEG(7.03125));

        mAngle.y = mPrevAngle.y;

        UpdateBodyAndLinkMatrices();
        mdCcAcPos_c.Clear();

        daPly_c *p = ClosestPlayer();
        if (p != 0 && p->mIsVanish == 0) {
            mdCcAcPos_c.Update();
        }
        return 1;
    }
}

/* -------------------------------------------------------------------------- */
/* Loads the files (gWanwan2ModelFile is the body model, loaded into
   mAnmModel; gWanwan2ChainModelFile the link model, set on each mModels[i];
   gWanwan2WaitAnimationFile the walk animation the enter member plays;
   gWanwan2AttackAnimationFile is loaded and released here and used nowhere else in
   this source; gStarBoxModelFile is not identified), sets up the shadows,
   reads the path ID and spawn parameter out of param1, sets gravity and the
   collision cylinder, seeds the links, the coin timer and the path, and
   enters the walking state. */
int daWanwan2_c::InitResources()
{
    dExtSimpleModel_c::LoadFile(gStarBoxModelFile);
    mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gWanwan2ModelFile), 1, -1);
    dExtSimpleModel_c::LoadFile(gWanwan2ChainModelFile);
    dExtFrameCtrl_c::LoadFile(gWanwan2WaitAnimationFile);
    dExtFrameCtrl_c::LoadFile(gWanwan2AttackAnimationFile);
    LoadSilverStarAndNumber();

    for (int i = 0; i < daWanwan2_NUM_LINKS; i++)
        mModels[i].SetFile((BMD_File *)gWanwan2ChainModelFile.filePtr, 1, -1);

    /* The body's drop shadow, then one per link. */
    mShadowModel.InitCylinder();
    for (int i = 0; i < daWanwan2_NUM_LINKS; i++)
        mShadowModels[i].InitCylinder();

    mPathID = param1 & WANWAN2_PATH_PARAM_MASK;
    mSpawnParam = (param1 >> WANWAN2_SPAWN_PARAM_SHIFT) & WANWAN2_SPAWN_PARAM_MASK;
    if (mPathID == WANWAN2_PATH_PARAM_MASK)
        mPathID = 0;

    {
        PathPtr path;
        path.FromID(mPathID);
        mNumPathNodes = path.NumNodes();
    }

    mVertAccel = -FX32_CONST(2);           /* gravity: -2 units/frame per frame */
    mTerminalVelocity = -FX32_CONST(60);   /* -60 units/frame */

    {
        Vector3 offset;
        offset.x = sContactBodyOffset[0];
        offset.y = sContactBodyOffset[1];
        offset.z = sContactBodyOffset[2];
        mdCcAcPos_c.Init(this, offset, FX32_CONST(170), FX32_CONST(320), DCC_CHAR_PROJECTILE | DCC_ENEMY,
                         DCC_MEGA_CHARACTER | DCC_EGG | DCC_EXPLOSION); /* radius 170, height 320 units */
    }

    mUnusedAlpha = WANWAN2_UNUSED_ALPHA;
    mUnusedCount = WANWAN2_UNUSED_COUNT;

    mAngle.y = mPrevAngle.y;
    mTargetAngle = mAngle.y;

    mChainEndActorID = 0;
    mUnusedWord = 0;

    /* Every link starts at the position it was placed at. */
    {
        int i = 0;
        do {
            mLinkPos[i].x = mPos.x;
            mLinkPos[i].y = mPos.y;
            mLinkPos[i].z = mPos.z;
            i++;
        } while (i < daWanwan2_NUM_LINKS);
    }

    mCoinTimer = WANWAN2_COIN_INTERVAL_FRAMES;

    /* Start at node 1: GetNode writes that node's position over mPos.x/.y/.z,
       after the links were seeded above from the placed position. */
    {
        PathPtr path;
        path.FromID(mPathID);
        mPathNodeIndex = 1;
        path.GetNode(mPos, mPathNodeIndex);
    }

    /* Raise it 100 units (0x64000). */
    mPos.y += FX32_CONST(100);
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;

    /* Start in the walking state. */
    this->SetState(&sWanwan2WalkState);
    return 1;
}

/* -------------------------------------------------------------------------- */
s32 daWanwan2_c::OnAimedAtWithEgg()
{
    return 0;
}

/* -------------------------------------------------------------------------- */
/* Native construction follows the header's member order. The two Vector3[6]
 * arrays at +0x6d8/+0x720 and the Vector3s[6] array at +0x768 retain their
 * retail constructor and destructor callback pairs through the manifest's
 * canonical constructor records. Vector3s.h supplies the real short-vector
 * default constructor. The compiler emits the vptr store and array calls. */
daWanwan2_c *daWanwan2_c_classInit() {
    return new daWanwan2_c();
}

extern "C" SpawnInfo<daWanwan2_c> g_profile_WANWAN2 = {
    daWanwan2_c_classInit,
    0x0151,
    0x0151,
    0x10000002,
    0x00190000,
    0x00190000,
    0x01f40000,
    0x01f40000,
};

/* Static-init globals (was the handwritten __sinit_ov100_021475a4 shard).
 * Handles first, in construction order, then the state record. That is
 * what emits __sinit_d_a_wanwan2.cpp. */
/* Runtime asset handles. IDs below 0x8000 index overlay 0's file table;
   0x9c00 + n is file n of ARCHIVE/ar1.narc. */
enum daWanwan2_c_AssetId {
    ASSET_CHAIN_BMD = 0x9c01,
    ASSET_WANWAN_BMD = 0x9c02,
    ASSET_WANWAN_ATTACK_BCA = 0x9c03,
    ASSET_WANWAN_WAIT_BCA = 0x9c04
};

ModelFile gWanwan2ModelFile(ASSET_WANWAN_BMD);
ModelFile gWanwan2ChainModelFile(ASSET_CHAIN_BMD);
AnimFile gWanwan2WaitAnimationFile(ASSET_WANWAN_WAIT_BCA);
AnimFile gWanwan2AttackAnimationFile(ASSET_WANWAN_ATTACK_BCA);
ChompState sWanwan2WalkState = {
    /* Kept: a real &daWanwan2_c:: constant makes the sinit 0x12c, not 0xf4 (r68); no
       r72-r75 lever applies. */
    *(ChompPmf *)&sWalkEnterPmf,
    *(ChompPmf *)&sWalkExecutePmf,
};
