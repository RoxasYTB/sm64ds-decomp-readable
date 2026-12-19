#include "engine/math/vector3_s16.h"
#include "game/game_mode.h"
#include "engine/math/approach_helpers.h"

#pragma defer_codegen off

#include "game/actors/enemy/unchained_chomp.h"
#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "game/game_common.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "engine/path/path_cursor.h"
#include "engine/collision/terrain_query_ray.h"
#include "game/player/player_actor.h"
#include "game/actors/item/power_star.h"
#include "game/actor/game_actor.h"
#include "engine/collision/hitbox.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"

namespace cstd {
s16 atan2(s32, s32);
}

#define WANWAN2_HALT_FRAMES 90
#define WANWAN2_SHADOW_ALPHA 15
#define WANWAN2_NUM_LINKS 6
#define WANWAN2_CHAIN_END (WANWAN2_NUM_LINKS - 1)
#define WANWAN2_HURT_DAMAGE 2
#define WANWAN2_VS_STAR_PARAM 0x30
#define WANWAN2_LINK_DAMPING 0xbb8
#define WANWAN2_COIN_SPAWN_BEHAVIOR 2
#define WANWAN2_COIN_LAUNCH_SPEED_Y 4
#define WANWAN2_COIN_INTERVAL_FRAMES 200
#define WANWAN2_TURN_DIVISOR 0x10
#define WANWAN2_TURN_BAND 0x20
#define WANWAN2_PATH_PARAM_MASK 0xff
#define WANWAN2_SPAWN_PARAM_SHIFT 8
#define WANWAN2_SPAWN_PARAM_MASK 0xf
#define WANWAN2_UNUSED_ALPHA 0x1f
#define WANWAN2_UNUSED_COUNT 3

enum {
    daWanwan2_ACTOR_YOSHI_EGG   = 9,
    daWanwan2_ACTOR_STAR        = 0xb2,
    daWanwan2_ACTOR_SILVER_STAR = 0xb3,
    daWanwan2_ACTOR_STARBASE    = 0xb4,
    daWanwan2_ACTOR_PLAYER      = 0xbf,
    daWanwan2_ACTOR_COIN        = 0x120
};

enum {
    daWanwan2_HIT_MEGA      = 0x10,
    daWanwan2_HIT_EGG       = 0x2000,
    daWanwan2_HIT_EXPLOSION = 0x4000
};

enum {
    daWanwan2_SND_FLOOR_HIT   = 0x39,
    daWanwan2_SND_COIN_SPAWN  = 0x3a
};

struct ChompPmfSelf;
typedef int (ChompPmfSelf::*ChompPmf)();
struct ChompState {
    ChompPmf enter;
    ChompPmf execute;
};
struct ChompPmfSelf {
    char pad[0x668];
    ChompState *state;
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

daWanwan2_c::~daWanwan2_c()
{
}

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
        this->mScale.x = FX32_CONST(2);
        this->mScale.y = this->mScale.x;
        this->mScale.z = this->mScale.y;
        return;
    }
    if (flags & daWanwan2_HIT_MEGA) {
        this->mHaltTimer = WANWAN2_HALT_FRAMES;
        this->mScale.x = FX32_CONST(2);
        this->mScale.y = this->mScale.x;
        this->mScale.z = this->mScale.y;
        return;
    }

    {
        enum Bool b = (enum Bool)(other->actorID == daWanwan2_ACTOR_YOSHI_EGG);
        if (b != FALSE && (flags & daWanwan2_HIT_EGG)) {
            this->mHaltTimer = WANWAN2_HALT_FRAMES;
            this->mScale.x = FX32_CONST(2);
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

    in.z = -FX32_CONST(250); in.x = 0; in.y = 0;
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
            zin = 0x32000;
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
        val = (pos->y + vel->y) - FX32_CONST(2)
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
        *heights = this->mPos.y - FX32_CONST(200);
        if (*heights - pos->y > FX32_CONST(200)) *heights = pos->y;
        angOff += DEG(45);
        vel++;
        pos++;
        loop++;
        heights = heights + 1;
    }
}

int Wanwan2_ExecuteWalk(daWanwan2_c *c) {
    c->mAnmModel.speed = FX32_ONE;
    c->mAnmModel.Advance();
    c->UpdateChain();
    c->CheckChompContact();
    c->UpdateChainEndActor();
    return 1;
}

int Wanwan2_EnterWalk(daWanwan2_c *c) {
    c->mAnmModel.SetAnim((BCA_File *)gWanwan2WaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daWanwan2_c::SetState(ChompState *p) {
    ChompPmfSelf *c = (ChompPmfSelf *)this;
    c->state = p;
    ChompState *q = c->state;
    if (q->enter == 0) return 1;
    return (c->*(q->enter))();
}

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

void daWanwan2_c::OnPendingDestroy()
{
}

int daWanwan2_c::Render()
{
    mAnmModel.Render(&mScale);
    for (int i = 0; i < WANWAN2_NUM_LINKS - 1; i++)
        mModels[i].Render(0);
    return 1;
}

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

    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);

    {
        Vector3 offset;
        offset.x = sContactBodyOffset[0];
        offset.y = sContactBodyOffset[1];
        offset.z = sContactBodyOffset[2];
        mdCcAcPos_c.Init(this, offset, FX32_CONST(170), FX32_CONST(320), DCC_CHAR_PROJECTILE | DCC_ENEMY,
                         DCC_MEGA_CHARACTER | DCC_EGG | DCC_EXPLOSION);
    }

    mUnusedAlpha = WANWAN2_UNUSED_ALPHA;
    mUnusedCount = WANWAN2_UNUSED_COUNT;

    mAngle.y = mPrevAngle.y;
    mTargetAngle = mAngle.y;

    mChainEndActorID = 0;
    mUnusedWord = 0;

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

    {
        PathPtr path;
        path.FromID(mPathID);
        mPathNodeIndex = 1;
        path.GetNode(mPos, mPathNodeIndex);
    }

    mPos.y += FX32_CONST(100);
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;

    this->SetState(&sWanwan2WalkState);
    return 1;
}

s32 daWanwan2_c::OnAimedAtWithEgg()
{
    return 0;
}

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
    *(ChompPmf *)&sWalkEnterPmf,
    *(ChompPmf *)&sWalkExecutePmf,
};
