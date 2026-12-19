//cpp
/* BATTA_BLOCK crate. Drops onto the ground, falls and bounces, then rides a
 * carrier. A Mega Mario hit, or the flag test in state 1, breaks it into
 * dust and five coins.
 */
// Notes:
// - States: 0 fall (bounce on landing), 1 carried, 2 in Yoshi's mouth (mFlags
//   0x20000 / 0x40000). Each row of sBttBkStates is an Init/Main pair.
// - StateYoshiMouthMain clears mEatingPlayer once Yoshi lets go.

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daBttBk_c_AssetId { ASSET_BATTA_BLOCK_BMD = 0x02ac };

#include "decl_common.h"
#include "daBttBk_c.h"
#include "dBgCh_Gnd.h"
#include "SharedFilePtr.h"
#include "Sound.h"
#include "daPly_c.h"
#include "nitro/fx/fx.h"
#include "Particle__System.h"
#include "ParticleIds.h"

#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "nitro/fx/fx_trig.h"
#include "sound_data.h"

/* sBttBkStates indices: the state SetState installs. */
#define STATE_FALL 0
#define STATE_CARRIED 1
#define STATE_YOSHI_MOUTH 2

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_CLIP_RENDER 0x2
#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000


/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191

#define BTTBK_COIN_COUNT 5
#define BTTBK_POS_SHIFT 3
#define BTTBK_SHADOW_ALPHA 15
#define BTTBK_SHADOW_STRETCH 0x28000 /* 40.0 as an fx32, in FX_MUL */
#define BTTBK_BOUNCE_PERCENT 60 /* the fall speed that is kept, reversed */

typedef daBttBk_c::StateRow daBttBk_StateRow;

extern ModelFile gBattaBlockModelFile;
extern daBttBk_StateRow sBttBkStates[3];

#pragma defer_codegen off

/* Empty on purpose. mwccarm destroys the members, then ~dActor_c, and
 * emits retail D1 followed by D0. */
daBttBk_c::~daBttBk_c() {}

s32 daBttBk_c::OnYoshiTryEat() {
    return YOSHI_EAT_PLAYER;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

static inline int IsBeingEaten(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_A) != 0;
}

/* Collision reaction, run from state 0's update: a carrier found by
 * GetGrabbingPlayer is stored in mCarrier and enters state 1; otherwise, against
 * actor id 0xbf, mFlags bit 17 enters state 2 and a hitFlags bit 4 contact
 * breaks the crate (daPly_c::IncMegaKillCount, dust, five coins). */
void daBttBk_c::HandleCollision() {
    if (mdCcAc_c.otherOwner == 0)
        return;
    void *p = GetGrabbingPlayer(&mdCcAc_c);
    if (p != 0) {
        mCarrier = (dActor_c *)p;
        SetState(STATE_CARRIED);
        return;
    }
    dActor_c *other = dActor_c::FindWithID(mdCcAc_c.otherOwner);
    if (other == 0)
        return;
    if (!IsPlayerActor(other))
        return;
    if (IsBeingEaten(this)) {
        SetState(STATE_YOSHI_MOUTH);
        return;
    }
    if ((mdCcAc_c.hitFlags & DCC_MEGA_CHARACTER) == 0)
        return;
    ((daPly_c *)other)->IncMegaKillCount();
    Vector3 v;
    Vector3 v2;
    Vector3 v3;
    int y0 = mPos.y;
    int z = mPos.z;
    int x = mPos.x;
    int y = y0 + FX32_CONST(50);
    v.x = x;
    v.y = y;
    v.z = z;
    Particle::System::NewSimple(kPtclBattaBlockBreak, v.x, v.y, v.z);
    v2.x = v.x;
    v2.y = v.y;
    v2.z = v.z;
    PoofDustAt(v2);
    int t = mPos.y + FX32_CONST(100);
    v3.x = v.x;
    v.y = t;
    v3.y = t;
    v3.z = v.z;
    SpawnCoins(v3, BTTBK_COIN_COUNT, FX32_CONST(15), 0);
    Sound::PlayBank3(NCS_SE_SCT_BLOCK_BURST, mCamSpacePos);
    MarkForDestruction();
}

/* dExtSimpleModel_c and shadow matrices: follows the carrier's matrix while carried,
 * then rebuilds the model matrix (mModel.mat4x3) and the drop shadow
 * matrix (mShadowMtx). */
void daBttBk_c::UpdateModelTransform() {
    Vector3 t;
    Vector3 pos;
    int flags = mFlags;
    int inYoshiMouthB = (flags & MFLAG_YOSHI_MOUTH_B) != 0;
    if (inYoshiMouthB != false)
        return;
    dActor_c *carrier = mCarrier;
    if (carrier != 0) {
        int hasBit14 = (flags & ACTOR_FLAG_CARRIED) != 0;
        if (hasBit14 != false) {
            if (carrier->mCarryMatrix != 0) {

                int tx = FX32_CONST(12), ty = FX32_CONST(2), tz = 0;
                t.x = tx;
                t.y = ty;
                t.z = tz;
                carrier = mCarrier;
                gScratchMtx = *carrier->mCarryMatrix;
                Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, t.x, t.y, t.z);

                mPos.x = gScratchMtx.t.x;
                mPos.y = gScratchMtx.t.y;
                mPos.z = gScratchMtx.t.z;
                Vec3_LslInPlace(&mPos, BTTBK_POS_SHIFT);
            }
        }
    }
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    pos.y = pos.y + FX32_CONST(20);
    dBgCh_Gnd rg;
    rg.SetObjAndPos(pos, 0);
    int groundY = pos.y;
    if (rg.DetectClsn()) {
        groundY = rg.clsnY;
    }
    Matrix4x3_FromRotationY(&mShadowMtx, mAngle.y);
    mShadowMtx.t.x = mPos.x >> 3;
    mShadowMtx.t.y = groundY >> 3;
    mShadowMtx.t.z = mPos.z >> 3;
    {
        s16 a = mAngle.x;
        int sv = FX_SinIdx((unsigned short)(short)(a << 1) >> 4);
        if (sv < 0)
            sv = -sv;
        int result = FX_MUL(sv, BTTBK_SHADOW_STRETCH);
        DropShadowScaleXYZ(mShadowModel, mShadowMtx, FX32_CONST(150), FX32_CONST(50), result + FX32_CONST(150), BTTBK_SHADOW_ALPHA);
    }
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

/* State 2 update: once neither flag bit 17 nor 18 is set, forget the eating
 * player and go back to state 0. */
int daBttBk_c::StateYoshiMouthMain() {
    if (!IsBeingEaten(this) && !IsInYoshiMouth(this)) {
        mEatingPlayer = 0;
        SetState(STATE_FALL);
    }
    return 1;
}

/* State 2 enter. */
int daBttBk_c::StateYoshiMouthInit() {
    mHorzSpeed = 0;
    mdCcAc_c.Clear();
    mState = STATE_YOSHI_MOUTH;
    return 1;
}

static inline int IsFlagSet(dActor_c *actor, u32 bit) {
    return (actor->mFlags & bit) != 0;
}

/* State 1 update: copies the carrier's angles; breaks the crate unless
 * mFlags bit 8 is set and bit 13 clear. */
int daBttBk_c::StateCarriedMain() {
    mAngle.x = mCarrier->mAngle.x;
    mAngle.y = mCarrier->mAngle.y;
    mPrevAngle.x = mAngle.x;
    mPrevAngle.y = mAngle.y;
    if (!IsFlagSet(this, ACTOR_FLAG_HELD) || IsFlagSet(this, ACTOR_FLAG_DROPPED)) {
        Vector3 vec;
        Vector3 vec2;
        int x = mPos.x;
        int z = mPos.z;
        int y = mPos.y + FX32_CONST(180);
        vec.x = x;
        vec.y = y;
        vec.z = z;
        vec2.x = vec.x;
        vec2.y = vec.y;
        vec2.z = vec.z;
        PoofDustAt(vec2);
        Particle::System::NewSimple(kPtclBattaBlockBreak, vec.x, vec.y, vec.z);

        {
            int ybase = mPos.y;
            int xx = vec.x;
            int y2 = ybase + FX32_CONST(100);
            int zz = vec.z;
            Vector3 v3;
            v3.x = xx;
            v3.z = zz;
            vec.y = y2;
            v3.y = y2;
            SpawnCoins(v3, BTTBK_COIN_COUNT, FX32_CONST(15), 0);
        }

        Sound::PlayBank3(NCS_SE_SCT_BLOCK_BURST, mCamSpacePos);
        MarkForDestruction();
    }
    mdCcAc_c.Clear();
    return 1;
}

/* State 1 enter. */
int daBttBk_c::StateCarriedInit() {
    mState = STATE_CARRIED;
    mFlags &= ~(MFLAG_CLIP_BEHAVIOR | MFLAG_CLIP_RENDER);
    return 1;
}

/* State 0 update: fall, bounce at 60% on landing, collide. */
int daBttBk_c::StateFallMain() {
    dBgCh_Actr_UpdateDiscreteNoLava_veneer(&mWithMeshClsn);
    if (mWithMeshClsn.JustHitGround()) {
        int v = mSpeed.y * -BTTBK_BOUNCE_PERCENT;
        mSpeed.y = v / 100 /* percent */;
    } else if (mWithMeshClsn.IsOnGround()) {
        mSpeed.y = FX32_CONST(12);
    }
    UpdatePos(&mdCcAc_c);
    HandleCollision();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

/* State 0 enter. */
int daBttBk_c::StateFallInit() {
    mSpeed.y = FX32_CONST(12);
    mWithMeshClsn.SetLimMovFlag();
    mState = STATE_FALL;
    return 1;
}

/* Runs the current state row's update function (second PMF). */
void daBttBk_c::UpdateState() {
    StateFunc *p = &mStateRow->update;
    (this->**p)();
}

/* Runs the current state row's enter function (first PMF). */
void daBttBk_c::EnterState() {
    StateFunc *p = &mStateRow->enter;
    (this->**p)();
}

/* Changes state: points mStateRow at row i of the state table, then enters it. */
void daBttBk_c::SetState(int i) {
    mStateRow = &sBttBkStates[i];
    EnterState();
}

/* Slot 3: one shared model file handle to give back. */
s32 daBttBk_c::CleanupResources() {
    gBattaBlockModelFile.Release();
    return 1;
}

/* Slot 12: empty override. */
void daBttBk_c::OnPendingDestroy() {}

int daBttBk_c::Render() {
    if (IsInYoshiMouth(this))
        return 1;
    mModel.Render(0);
    return 1;
}

int daBttBk_c::Behavior() {
    UpdateState();
    UpdateModelTransform();
    return 1;
}

int daBttBk_c::InitResources() {
    Vector3 pos;
    BMD_File *file = dExtSimpleModel_c::LoadFile(gBattaBlockModelFile);
    mModel.SetFile(file, 1, 1);
    mShadowModel.InitCuboid();
    mdCcAc_c.Init(this, FX32_CONST(100), FX32_CONST(120), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, DCC_MEGA_CHARACTER | DCC_GRAB | DCC_YOSHI_TONGUE);
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    {
        int spawnY;
        pos.x = mPos.x;
        spawnY = mPos.y;
        pos.y = spawnY;
        pos.z = mPos.z;
        pos.y = spawnY + FX32_CONST(200);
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
    mWithMeshClsn.Init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
    mCarrier = 0;
    SetState(STATE_FALL);
    UpdateModelTransform();
    return 1;
}

void daBttBk_c::OnTurnIntoEgg(daPly_c &player) {
    if (player.IsCollectingCap()) {
        GivePlayerCoins(player, BTTBK_COIN_COUNT, 0);
    }
    Vector3 vec;
    Vector3 vec2;
    int x = mPos.x;
    int z = mPos.z;
    int y = mPos.y + FX32_CONST(180);
    vec.x = x;
    vec.y = y;
    vec.z = z;
    vec2.x = vec.x;
    vec2.y = vec.y;
    vec2.z = vec.z;
    PoofDustAt(vec2);
    Particle::System::NewSimple(kPtclBattaBlockBreak, vec.x, vec.y, vec.z);
    Sound::PlayBank3(NCS_SE_SCT_BLOCK_BURST, mCamSpacePos);
    MarkForDestruction();
}

daBttBk_c *daBttBk_c_classInit() {
    return new daBttBk_c();
}

/* __sinit_d_a_btt_bk.cpp constructs the model handle, then copies the six
 * anonymous pointer-to-member descriptors into this table. */
ModelFile gBattaBlockModelFile(ASSET_BATTA_BLOCK_BMD);
daBttBk_StateRow sBttBkStates[3] = {
    {&daBttBk_c::StateFallInit, &daBttBk_c::StateFallMain},
    {&daBttBk_c::StateCarriedInit, &daBttBk_c::StateCarriedMain},
    {&daBttBk_c::StateYoshiMouthInit, &daBttBk_c::StateYoshiMouthMain},
};
