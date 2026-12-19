enum daObjBlockS_c_AssetId {
    ASSET_BROKEN_BLOCK_S_BMD = 0x0458,
    ASSET_BROKEN_BLOCK_S_KCL = 0x0459
};

#include "game/actor/actor_decls.h"
#include "msl/msl_core.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "game/game_decls.h"
#include "game/actors/object/crate.h"
#include "engine/model/model_animated.h"
#include "game/actor/game_actor.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/file/resource_spec.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/collision/surface_attributes.h"
#include "engine/collision/hitbox.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"

#define OBJ_BLOCK_S_HANDLE_HITS_BREAK_TIMER_FRAMES 60
#define OBJ_BLOCK_S_HANDLE_WALL_HIT_WALL_COOLDOWN_FRAMES 3

#define OBJ_BLOCK_S_CLSN_SCALE 0x199
#define OBJ_BLOCK_S_SLIDE_DECEL 0x555
#define OBJ_BLOCK_S_NUM_BOUNCES 3
#define OBJ_BLOCK_S_NUM_COINS 3
#define OBJ_BLOCK_S_THROW_TABLE_LAST 4
#define OBJ_BLOCK_S_BREAK_PTCL 0xe
#define OBJ_BLOCK_S_LEVEL_ANGLE 0x10
#define OBJ_BLOCK_S_ROLL_TURN_DIV 4
#define OBJ_BLOCK_S_CARRY_FRAME 0xe
#define OBJ_BLOCK_S_CARRY_WARIO_ROWS 2
#define OBJ_BLOCK_S_CARRY_INDEX_MASK 0xff
#define OBJ_BLOCK_S_CARRY_MIN_STEP 4

enum {
    ACTOR_BLOCK_L   = 15,
    ACTOR_DOSUN     = 161,
    ACTOR_DONKAKU   = 162,
    ACTOR_DONGURU   = 163,
    ACTOR_BATAN     = 164,
    ACTOR_PLAYER    = 191,
    ACTOR_BLOCK_S   = 194,
    ACTOR_ONIMASU   = 309
};

enum {
    ACTOR_FLAG_OFF_SCREEN     = 0x8,
    ACTOR_FLAG_YOSHI_MOUTH_A  = 0x20000,
    ACTOR_FLAG_YOSHI_MOUTH_B  = 0x40000
};

enum {
    CC_HIT_MEGA_CHAR  = 0x10,
    CC_HIT_KICKS      = 0x380,
    CC_HIT_GRAB       = 0x1000,
    CC_HIT_EXPLOSION  = 0x4000,
    CC_HIT_FIRE       = 0x40000
};

extern u32 gNextActorUpdateMask;
extern CLPS_Block gBlockSClps;
extern ResourceDescriptor sBlockSResources;
namespace Particle {
void RunningSlidingDustAt(s32, s32, s32);
}
int SurfaceInfo_TestFlag0x20(int *p);
#include "engine/collision/terrain_event.h"
#include "audio/sound_ids.h"

#define OBJ_BLOCK_S_VULN_FLAGS (DCC_MEGA_CHARACTER | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_GRAB | DCC_EXPLOSION | DCC_YOSHI_TONGUE | DCC_FIRE)

#define OBJ_BLOCK_S_SHADOW_ALPHA 15

int Slope_GetSlideLossFactor(int x);

extern "C" int ApproachAsymptoticMinStep(int *dst, int a, int b, int c, int d);

typedef void (daObjBlockS_c::*BlockSStateFn)();
struct BlockSStateEntry {
    BlockSStateFn enter;
    BlockSStateFn update;
};
extern BlockSStateEntry sBlockSStates[];

extern ModelFile gBrokenBlockSModelFile;
extern ClsnFile gBrokenBlockSCollisionFile;

struct BlockSW4 { u32 w[4]; };
BlockSW4 sBlockSThrowHorzSpeeds = {{0x28000, 0x28000, 0x50000, 0x1e000}};
BlockSW4 sBlockSThrowVertSpeeds = {{0x14000, 0x14000, 0x14000, 0xf000}};

#pragma defer_codegen off

daObjBlockS_c::~daObjBlockS_c()
{
}

void daObjBlockS_c::UpdateBroken() {
    ResetToHome();
    unsigned b = ((mFlags & ACTOR_FLAG_OFF_SCREEN) != 0);
    if (b != 0 && DistToCPlayer() > FX32_CONST(2000)) {
        SetState(STATE_IDLE);
        return;
    }
    mdCcAcPos_c1.Clear();
    mdCcAcPos_c2.Clear();
    UpdateModelMatrix();
    UpdateMeshCollider();
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
}

void daObjBlockS_c::EnterBroken() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    ResetToHome();
    UpdateModelMatrix();
    UpdateMeshCollider();
    mFlags &= ~(ACTOR_FLAG_YOSHI_MOUTH_A | ACTOR_FLAG_YOSHI_MOUTH_B | ACTOR_FLAG_SPAT_OUT);
}

void daObjBlockS_c::UpdateInMouth() {
    unsigned int flags = mFlags;
    int t1;
    t1 = flags & ACTOR_FLAG_SPAT_OUT;
    t1 = t1 != 0;

    if (t1 != 0) {
        SetState(STATE_SPIT_OUT);
    } else {
        int t2;
        t2 = flags & ACTOR_FLAG_YOSHI_MOUTH_A;
        t2 = t2 != 0;
        if (t2 == 0) {
            int t3;
            t3 = flags & ACTOR_FLAG_YOSHI_MOUTH_B;
            t3 = t3 != 0;
            if (t3 == 0) {
                SetState(STATE_BOUNCING);
            }
        }
    }

    {
        unsigned int flags2 = mFlags;
        int t4;
        t4 = flags2 & ACTOR_FLAG_YOSHI_MOUTH_A;
        t4 = t4 != 0;
        if (t4 == 0) {
            if (mEatingPlayer != 0) {
                mPos = mEatingPlayer->mPos;
            }
        }
    }

    mdCcAcPos_c1.Clear();
    UpdateModelMatrix();
    if (!mMeshCollider.IsEnabled())
        return;
    mMeshCollider.Disable();
}

void daObjBlockS_c::EnterInMouth() {
    mClsnYOffsetTarget = 0;
    mClsnYOffset = 0;
    mHorzSpeed = 0;
    mdCcAcPos_c1.flags &= ~DCC_EGG;
}

void daObjBlockS_c::UpdateBouncing() {
    UpdatePos(&mdCcAcPos_c1);
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
    ApproachLinear(mHorzSpeed, 0, OBJ_BLOCK_S_SLIDE_DECEL);
    if (mWithMeshClsn.IsOnGround() != 0) {
        Sound::PlayBank3(NCS_SE_SCT_BOX_BOUND, mCamSpacePos);
        DecIfAbove0_Byte(&mBounceCount);
        mSpeed.y = mBounceCount * FX32_CONST(10);
        mHorzSpeed = mBounceCount * FX32_CONST(5);
    }
    if (mHorzSpeed == 0 && mBounceCount == 0) {
        SetState(STATE_IDLE);
    }
    UpdateFloorContact();
    HandleHits();
    HandleWallHit();
    if (IsOnWaterFloor() != 0) {
        Kill();
    }
    mdCcAcPos_c1.Clear();
    mdCcAcPos_c1.Update();
    UpdateModelMatrix();
    if (mWithMeshClsn.IsOnGround() == 0) {
        UpdateDropShadow();
    }
    if (IsClsnInRangeOnScreen(0, 0) != 0) {
        UpdateMeshCollider();
    }
}

void daObjBlockS_c::EnterBouncing() {
    mClsnYOffsetTarget = 0;
    mClsnYOffset = 0;
    mFlags &= ~ACTOR_FLAG_SPAT_OUT;
    mBounceCount = OBJ_BLOCK_S_NUM_BOUNCES;
    mSpeed.y = mBounceCount * FX32_CONST(10);
    mHorzSpeed = mBounceCount * FX32_CONST(5);
    mEatingPlayer = 0;
    mHoldingPlayer = 0;
    mdCcAcPos_c1.flags &= ~DCC_EGG;
}

void daObjBlockS_c::UpdateSpitOut() {
    UpdatePos(&mdCcAcPos_c1);
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
    if (UpdateFloorContact()) {
        SetState(STATE_IDLE);
        return;
    }
    ApproachLinear(mHorzSpeed, 0, OBJ_BLOCK_S_SLIDE_DECEL);
    HandleHits();
    HandleWallHit();
    if (IsOnWaterFloor()) {
        Kill();
    }
    mdCcAcPos_c1.Clear();
    mdCcAcPos_c1.Update();
    UpdateModelMatrix();
    if (!mWithMeshClsn.IsOnGround()) {
        UpdateDropShadow();
    }
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
}

void daObjBlockS_c::EnterSpitOut() {
    daPly_c *obj;
    short angle;
    int xw, zw;

    mClsnYOffsetTarget = 0;
    mClsnYOffset = 0;

    obj = mEatingPlayer;
    angle = obj->mAngle.y;
    mAngle.y = angle;
    mPrevAngle.y = mAngle.y;

    mPos = mEatingPlayer->mPos;

    xw = FX_SinIdx((unsigned short)mAngle.y >> 4);
    mPos.x += FX_MUL(xw, FX32_CONST(80));

    mPos.y += FX32_CONST(80);

    zw = FX_CosIdx((unsigned short)mAngle.y >> 4);
    mPos.z += FX_MUL(zw, FX32_CONST(80));

    mFlags &= ~ACTOR_FLAG_SPAT_OUT;

    mHorzSpeed = FX32_CONST(30);
    mSpeed.y = FX32_CONST(15);
    mPrevHolder = mEatingPlayer;
    mEatingPlayer = 0;
    mdCcAcPos_c1.flags |= DCC_EGG;
}

void daObjBlockS_c::UpdateThrown() {
    UpdatePos(&mdCcAcPos_c1);
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
    if (UpdateFloorContact()) {
        SetState(STATE_IDLE);
        return;
    }
    ApproachLinear(mHorzSpeed, 0, OBJ_BLOCK_S_SLIDE_DECEL);
    HandleHits();
    HandleWallHit();
    if (IsOnWaterFloor()) {
        Kill();
    }
    mdCcAcPos_c1.Clear();
    mdCcAcPos_c1.Update();
    UpdateModelMatrix();
    if (!mWithMeshClsn.IsOnGround()) {
        UpdateDropShadow();
    }
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
}

void daObjBlockS_c::EnterThrown() {
    BlockSW4 arr1;
    BlockSW4 arr2;
    daPly_c *p;
    u32 idx;

    mClsnYOffsetTarget = 0;
    mClsnYOffset = 0;

    arr1 = sBlockSThrowHorzSpeeds;
    arr2 = sBlockSThrowVertSpeeds;

    p = mHoldingPlayer;
    idx = 0;
    if (p != 0) {
        idx = p->param1;
        if (idx > OBJ_BLOCK_S_THROW_TABLE_LAST) idx = OBJ_BLOCK_S_THROW_TABLE_LAST;
    }

    mHorzSpeed = arr1.w[idx];
    mSpeed.y = arr2.w[idx];

    mPrevHolder = mHoldingPlayer;
    mHoldingPlayer = 0;

    mdCcAcPos_c1.flags |= DCC_EGG;
}

void daObjBlockS_c::UpdateCarried() {
    int flags;
    bool t;

    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
    if (mWithMeshClsn.IsOnGround() != 0) {
        if (SurfaceInfo_TestFlag0x20((int *)&mWithMeshClsn.GetFloorResult()->surface) != 0) {
            daPly_c *p = mHoldingPlayer;
            if (p != 0) {
                p->DropActor();
                Kill();
                return;
            }
        }
    }

    flags = mFlags;
    t = flags & ACTOR_FLAG_THROWN;
    if (t != false) {
        SetState(STATE_THROWN);
    } else {
        t = flags & ACTOR_FLAG_DROPPED;
        if (t != false) {
            SetState(STATE_BOUNCING);
        } else {
            t = flags & ACTOR_FLAG_HELD;
            if (t == false) {
                SetState(STATE_IDLE);
            }
        }
    }

    mdCcAcPos_c1.Clear();
    UpdateModelMatrix();
    UpdateDropShadow();
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
}

void daObjBlockS_c::EnterCarried() {
    mHorzSpeed = 0;
    mdCcAcPos_c1.flags &= ~DCC_EGG;
    mClsnYOffsetTarget = 0;
    mClsnYOffset = 0;
}

void daObjBlockS_c::UpdateIdle() {
    int flag = (mFlags & ACTOR_FLAG_OFF_SCREEN) != 0;
    if (flag) {
        if (mHorzSpeed == 0) {
            if (mSpeed.y == 0) {
                return;
            }
        }
    }
    UpdatePos(&mdCcAcPos_c1);
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
    UpdateFloorContact();
    HandleHits();
    HandleWallHit();
    if (IsOnWaterFloor() || IsTouchingCrusher()) {
        Kill();
    }
    mdCcAcPos_c1.Clear();
    mdCcAcPos_c1.Update();
    mdCcAcPos_c2.Clear();
    mdCcAcPos_c2.Update();
    UpdateModelMatrix();
    if (!mWithMeshClsn.IsOnGround()) {
        UpdateDropShadow();
    }
    if (!IsClsnInRangeOnScreen(FX32_CONST(1536), 0)) {
        return;
    }
    UpdateMeshCollider();
}

void daObjBlockS_c::EnterIdle() {
    mHoldingPlayer = 0;
    mEatingPlayer = 0;
}

void daObjBlockS_c::SetState(int state) {
    mState = state;
    int j = mState;
    (this->*sBlockSStates[j].enter)();
}

void daObjBlockS_c::CallStateUpdate() {
    int j = mState;
    (this->*sBlockSStates[j].update)();
}

int daObjBlockS_c::IsOnWaterFloor() {
    if (mWithMeshClsn.IsOnGround()) {
        if (SurfaceInfo_TestFlag0x20((int *)&mWithMeshClsn.GetFloorResult()->surface))
            return 1;
    }
    return 0;
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

int daObjBlockS_c::IsTouchingCrusher()
{
    dBgPi *r;
    dActor_c *a;
    if (!dBgCh_Actr_IsOnCeiling(&mWithMeshClsn))
        return 0;
    r = mWithMeshClsn.GetSphereResult();
    if (r->GetClsnID() == -1)
        return 0;
    a = dActor_c::FindWithID(r->GetClsnID());
    if (!a) return 0;
    if (!(IsActorID(a, ACTOR_ONIMASU) || IsActorID(a, ACTOR_DONKAKU) ||
          IsActorID(a, ACTOR_DONGURU) || IsActorID(a, ACTOR_DOSUN) || IsActorID(a, ACTOR_BATAN)))
        return 0;
    return 1;
}

void daObjBlockS_c::ResetToHome() {
    struct Vector3 zero, a1, a2;

    mClsnYOffsetTarget = 0;
    mClsnYOffset = 0;
    mParticleHandle1 = 0;
    mParticleHandle2 = 0;
    mBreakTimer = 0;
    mPos.x = mHomePos.x;
    mPos.y = mHomePos.y;
    mPos.z = mHomePos.z;
    mAngle.x = mHomeAngleX;
    mAngle.y = mHomeAngleY;
    mAngle.z = mHomeAngleZ;
    mHorzSpeed = 0;
    mSpeed.x = 0;
    mSpeed.y = 0;
    mSpeed.z = 0;

    ((struct Vector3 *)(((long long)(int)&zero)))->x = 0;
    ((struct Vector3 *)(((long long)(int)&zero)))->y = 0;
    ((struct Vector3 *)(((long long)(int)&zero)))->z = 0;

    a1.x = zero.x;
    a1.y = zero.y;
    a1.z = zero.z;
    mdCcAcPos_c1.Init(this, a1, FX32_CONST(60), FX32_CONST(110), DCC_CHAR_MOVEMENT | DCC_ENEMY, OBJ_BLOCK_S_VULN_FLAGS);

    a2.x = zero.x;
    a2.y = zero.y;
    a2.z = zero.z;
    mdCcAcPos_c2.Init(this, a2, FX32_CONST(60), FX32_CONST(30), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);
}

void daObjBlockS_c::SpawnBreakCoins() {
    Vector3 v;
    if (mCoinsPaid == 1) return;
    v.x = mPos.x;
    v.y = mPos.y;
    v.z = mPos.z;
    SpawnCoins(v, OBJ_BLOCK_S_NUM_COINS, FX32_CONST(15), 0);
    mCoinsPaid = 1;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

static inline int IsBeingEaten(dActor_c *actor) {
    return (actor->mFlags & ACTOR_FLAG_YOSHI_MOUTH_A) != 0;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & ACTOR_FLAG_YOSHI_MOUTH_B) != 0;
}

void daObjBlockS_c::HandleHits() {
    daPly_c *a;
    u32 fl;
    int b;

    if (mBreakTimer != 0) return;

    if (IsBeingEaten(this)) {
        SetState(STATE_IN_MOUTH);
    } else if (IsInYoshiMouth(this)) {
        SetState(STATE_IN_MOUTH);
    }

    if (mdCcAcPos_c1.otherOwner == 0) return;

    if ((mdCcAcPos_c1.hitFlags & CC_HIT_FIRE) != 0) {
        u32 *pp = &mdCcAcPos_c1.flags;
        mBreakTimer = OBJ_BLOCK_S_HANDLE_HITS_BREAK_TIMER_FRAMES;
        *pp = *pp & ~DCC_YOSHI_TONGUE;
    }
    if ((mdCcAcPos_c1.hitFlags & CC_HIT_EXPLOSION) != 0) {
        Kill();
    }

    a = static_cast<daPly_c *>(dActor_c::FindWithID(mdCcAcPos_c1.otherOwner));
    if (a == 0) return;
    {
        if (!IsPlayerActor(a))
            return;
    }

    fl = mdCcAcPos_c1.hitFlags;
    if ((fl & CC_HIT_KICKS) != 0) {
        Kill();
        return;
    }
    if ((fl & CC_HIT_MEGA_CHAR) != 0) {
        Kill();
        return;
    }
    if ((fl & CC_HIT_GRAB) != 0) {
        if (a->TryGrab(*this) == 0)
            return;
        mHoldingPlayer = a;
        SetState(STATE_CARRIED);
        return;
    }

    if (mState != daObjBlockS_c::STATE_THROWN) return;
    b = 1;
    if (mPrevHolder == a) b = 0;
    if (b == 0) return;

    {
        struct Vector3 v;
        v.x = mPos.x;
        v.y = mPos.y;
        v.z = mPos.z;
        a->Hurt(v, 1, FX32_CONST(12), 1, 0, 1);
    }
}

void daObjBlockS_c::Kill()
{
    Vector3 vec;
    Vector3 vec2;
    int x, y, z;
    SpawnBreakCoins();
    x = mPos.x;
    y = mPos.y + FX32_CONST(40);
    z = mPos.z;
    vec.x = x;
    vec.y = y;
    vec.z = z;
    Particle::System::NewSimple(OBJ_BLOCK_S_BREAK_PTCL, vec.x, vec.y, vec.z);
    vec2.x = vec.x;
    vec2.y = vec.y;
    vec2.z = vec.z;
    DisappearPoofDustAt(vec2);
    Sound::PlayBank3(NCS_SE_SCT_BLOCK_BURST, mCamSpacePos);
    SetState(STATE_BROKEN);
}

void daObjBlockS_c::HandleWallHit() {
    if (DecIfAbove0_Byte(&mWallCooldown) != 0)
        return;
    if (mWithMeshClsn.IsOnWall() != 0) {
        dBgPi *wr = mWithMeshClsn.GetWallResult();
        if (wr->GetClsnID() != -1) {
            dActor_c *a = dActor_c::FindWithID(wr->GetClsnID());
            if (a != 0) {
                if (!IsActorID(a, ACTOR_BLOCK_L)) {
                    Kill();
                    return;
                }
            }
        }
    }
    if (((BgChEvt *)&mWithMeshClsn)->NotifyWallAttacked1(this) != 0) {
        mWallCooldown = OBJ_BLOCK_S_HANDLE_WALL_HIT_WALL_COOLDOWN_FRAMES;
        return;
    }
    if (mWithMeshClsn.IsOnWall() == 0)
        return;
    if (mHorzSpeed > FX32_CONST(20)) {
        Kill();
        return;
    }
    Vector3 v;
    mWithMeshClsn.GetWallResult()->surface.CopyNormalTo(v);
    mPrevAngle.y = ReflectAngle(v.x, v.z, mPrevAngle.y);
}

int daObjBlockS_c::UpdateFloorContact() {
    dBgPi *fr;
    int n;
    int ang;
    int newAng;
    int hl;
    int i94, iang;
    Vector3 a1;
    Vector3 a2;
    Vector3 sum;

    if (mWithMeshClsn.IsOnGround() == 0)
        return 0;

    fr = mWithMeshClsn.GetFloorResult();
    switch (fr->surface.clps.GetSurfaceType()) {
    case SURFACE_TYPE_QUICKSAND_SHALLOW:
        mClsnYOffsetTarget = FX32_CONST(30);
        break;
    case SURFACE_TYPE_QUICKSAND_MEDIUM:
        mClsnYOffsetTarget = FX32_CONST(45);
        break;
    case SURFACE_TYPE_QUICKSAND_DEEP:
        mClsnYOffsetTarget = FX32_CONST(60);
        break;
    case SURFACE_TYPE_QUICKSAND_SINK:
        mClsnYOffsetTarget = FX32_CONST(100);
        if (mClsnYOffsetTarget == mClsnYOffset) {
            SetState(STATE_BROKEN);
            return 0;
        }
        break;
    }

    ApproachLinear(mClsnYOffset, mClsnYOffsetTarget, FX32_CONST(0.5));

    if ((mFloorNormal.y | mHorzSpeed) == 0) {
        mdCcAcPos_c1.flags &= ~DCC_EGG;
        return 0;
    }

    if (mSpeed.y < -FX32_CONST(11)) {
        Kill();
    }

    fr->surface.CopyNormalTo(mFloorNormal);
    n = fr->surface.clps.GetFloorClass();
    ang = cstd::atan2(mFloorNormal.x, mFloorNormal.z);
    hl = Slope_GetSlideAccel(n);
    Slope_GetSlideLossFactor(n);

    {
        int sPrev = (u16)mPrevAngle.y >> 4;
        s32 speed = mHorzSpeed;
        a1.x = FX_MUL(speed, FX_SinIdx(sPrev));
        a1.y = 0;
        a1.z = FX_MUL(speed, FX_CosIdx(sPrev));
        a2.x = FX_MUL(hl, FX_SinIdx((u16)ang >> 4));
        a2.y = 0;
        a2.z = FX_MUL(hl, FX_CosIdx((u16)ang >> 4));
    }
    Vec3_MulScalarInPlace(&a2, Vec3_HorzLen(&mFloorNormal));
    Vec3_Add(&sum, &a1, &a2);
    newAng = cstd::atan2(sum.x, sum.z);
    mHorzSpeed = Vec3_HorzLen(&sum);
    if (mHorzSpeed > FX32_CONST(100))
        mHorzSpeed = FX32_CONST(100);
    mPrevAngle.y = newAng;
    AngleDiff(mPrevAngle.y, mAngle.y);

    {
        s32 m0 = FX_MUL(mFloorNormal.x, mSpeed.x);
        s32 m1 = FX_MUL(mFloorNormal.z, mSpeed.z);
        mSpeed.y = -(FX_Div(m0 + m1, mFloorNormal.y) + FX32_CONST(8));
    }

    if (Slope_IsSteep(n, mFloorNormal.y) != 0 && mHorzSpeed > FX32_CONST(5)) {
        int q0 = mAngle.x;
        int q1;
        int sd;
        if (q0 < 0) q0 = ((-q0) << 16) >> 16;
        if (q0 < OBJ_BLOCK_S_LEVEL_ANGLE) {
            q1 = mAngle.z;
            if (q1 < 0) q1 = ((-q1) << 16) >> 16;
            if (q1 < OBJ_BLOCK_S_LEVEL_ANGLE) {
                sd = FX_Div(FX_MUL(mHorzSpeed, 8), 0xa);
                if (sd < 0) sd = -sd;
                if (mSpeed.y > FX32_CONST(10))
                    Sound::PlayBank3(NCS_SE_SCT_BOX_BOUND, mCamSpacePos);
                if (mSpeed.y > sd)
                    mSpeed.y = sd;
            }
        }
    }

    if (ApproachLinear(mHorzSpeed, 0, FX32_CONST(0.5)) == 0 && mClsnYOffsetTarget != 0xa0 &&
        mHorzSpeed > FX32_CONST(10)) {
        Particle::RunningSlidingDustAt(mPos.x, mPos.y, mPos.z);
        mSlideSoundHandle = Sound::PlayLong(mSlideSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_BOXSLIDE_S, mCamSpacePos, 0);
    }

    {
        s16 r5 = GetPitchAlongHeading(&mFloorNormal, mAngle.y);
        s16 r4 = GetPitchAlongHeading(&mFloorNormal, (s16)(mAngle.y - DEG(90)));
        UpdateAngle(mAngle.x, r5, OBJ_BLOCK_S_ROLL_TURN_DIV, DEG(22.5));
        UpdateAngle(mAngle.z, r4, OBJ_BLOCK_S_ROLL_TURN_DIV, DEG(22.5));
    }
    return 1;
}

void daObjBlockS_c::UpdateDropShadow() {
    struct Vector3 v;
    int r5;
    int r4;

    v.x = mPos.x;
    v.y = mPos.y;
    v.z = mPos.z;
    v.y -= FX32_CONST(10);
    dBgCh_Gnd rg;
    rg.SetObjAndPos(v, 0);
    mGroundY = v.y;
    if (rg.DetectClsn()) {
        mGroundY = rg.clsnY;
    }
    r5 = mPos.y - mGroundY;
    if (r5 <= FX32_CONST(1)) r5 = FX32_CONST(1);
    r4 = FX32_CONST(100) - FX_MUL(r5, FX32_CONST(0.09375));
    if (r4 < FX32_CONST(10)) r4 = FX32_CONST(10);
    Matrix4x3_FromRotationY(&mShadowMtx, mAngle.y);
    mShadowMtx.t.x = mPos.x >> 3;
    mShadowMtx.t.y = (mPos.y - FX32_CONST(20)) >> 3;
    mShadowMtx.t.z = mPos.z >> 3;
    DropShadowScaleXYZ(mShadowModel, mShadowMtx, r4, r5 + FX32_CONST(40), r4, OBJ_BLOCK_S_SHADOW_ALPHA);
}

void daObjBlockS_c::UpdateMeshCollider() {
    Vector3 pos = mPos;
    pos.y -= mClsnYOffset;
    mClsnMat = mModel.mat4x3;
    mClsnMat.t.x = pos.x;
    mClsnMat.t.y = pos.y;
    mClsnMat.t.z = pos.z;
    mMeshCollider.Transform(mClsnMat, mAngle.y);
}

void daObjBlockS_c::UpdateModelMatrix() {
    daPly_c *obj = mHoldingPlayer;
    int b;

    if (obj != 0) {
        b = ((mFlags & ACTOR_FLAG_CARRIED) != 0);
        if (b != 0 && obj->mCarryMatrix != 0) {
            dExtAnmModel_c *body = (dExtAnmModel_c *)obj->GetBodyModel();
            int r5 = 0;
            if (mHoldingPlayer->IsFrontSliding() != 0)
                r5 = 1;
            if (mHoldingPlayer->LostGrabbedObject() != 0) {
                if ((unsigned int)(body->currFrame << 4) >> 0x10 < OBJ_BLOCK_S_CARRY_FRAME)
                    r5 = 1;
            }
            if (mHoldingPlayer->param1 == PLAYER_CHAR_WARIO) {
                r5 = (r5 + OBJ_BLOCK_S_CARRY_WARIO_ROWS) & OBJ_BLOCK_S_CARRY_INDEX_MASK;
            }
            ApproachAsymptoticMinStep(&mCarryOffset.x, sWbmCarryOffsets[r5].x, FX32_CONST(0.5), FX32_CONST(1000), OBJ_BLOCK_S_CARRY_MIN_STEP);
            ApproachAsymptoticMinStep(&mCarryOffset.y, sWbmCarryOffsets[r5].y, FX32_CONST(0.5), FX32_CONST(1000), OBJ_BLOCK_S_CARRY_MIN_STEP);
            ApproachAsymptoticMinStep(&mCarryOffset.z, sWbmCarryOffsets[r5].z, FX32_CONST(0.5), FX32_CONST(1000), OBJ_BLOCK_S_CARRY_MIN_STEP);
            {
                Matrix4x3 *carry = UpdateCarry(*mHoldingPlayer, mCarryOffset);
                mModel.mat4x3 = *carry;
            }
            mFlags |= ACTOR_UPDATE_MASK_STAR_CUTSCENE;
            return;
        }
    }
    {
        Vector3 pos = mPos;
        pos.y -= mClsnYOffset;
        Matrix4x3_FromRotationZXYExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
        mModel.mat4x3.t.x = pos.x >> 3;
        mModel.mat4x3.t.y = pos.y >> 3;
        mModel.mat4x3.t.z = pos.z >> 3;
        mCarryOffset.x = 0;
        mCarryOffset.y = 0;
        mCarryOffset.z = 0;
        if (mWithMeshClsn.IsOnGround() != 0) {
            mFlags &= ~ACTOR_UPDATE_MASK_STAR_CUTSCENE;
        }
    }
}

int daObjBlockS_c::CleanupResources()
{
    ResourceDescriptor *res;
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    res = 0;
    if (actorID == ACTOR_BLOCK_S)
        res = &sBlockSResources;
    if (res) {
        res->model->Release();
        res->collision->Release();
    }
    return 1;
}

int daObjBlockS_c::Render()
{
    if (mState == STATE_BROKEN)
        return 1;
    {
        if (IsInYoshiMouth(this))
            return 1;
    }
    mModel.Render(0);
    return 1;
}

int daObjBlockS_c::Behavior()
{
    struct Vector3 v;
    struct Vector3 vec;
    struct Vector3 t;
    struct Vector3 vec2;
    int b1, b2;
    int x, y, z;

    b1 = ((mFlags & ACTOR_UPDATE_MASK_STAR_CUTSCENE) != 0);
    if (b1 != 0 && (gNextActorUpdateMask & ACTOR_UPDATE_MASK_STAR_CUTSCENE) && mHoldingPlayer) {
        mHoldingPlayer->DropActor();
    }

    b2 = ((mFlags & ACTOR_FLAG_OFF_SCREEN) != 0);
    if (b2 != 0 && Vec3_HorzDist(&mPos, &mHomePos) && DistToCPlayer() > FX32_CONST(2000)) {
        SetState(STATE_BROKEN);
        return 1;
    }

    if (mBreakTimer != 0) {
        x = mPos.x;
        z = mPos.z;
        y = mPos.y + FX32_CONST(80);
        v.x = x;
        v.y = y;
        v.z = z;
        if (DecIfAbove0_Byte(&mBreakTimer)) {
            mParticleHandle1 =
                Particle::System::New(mParticleHandle1, kPtclDeathA, v.x, v.y, v.z, 0, 0);
            mParticleHandle2 =
                Particle::System::NewCleanParticle(mParticleHandle2, kPtclDeathB, v.x, v.y, v.z, 0);
        } else {
            SpawnBreakCoins();
            x = mPos.x;
            z = mPos.z;
            y = mPos.y + FX32_CONST(40);
            vec.x = x;
            vec.y = y;
            vec.z = z;
            vec2.x = vec.x;
            vec2.y = vec.y;
            vec2.z = vec.z;
            DisappearPoofDustAt(vec2);
            SetState(STATE_BROKEN);
            return 1;
        }
    }

    t.x = mPos.x;
    t.y = mPos.y;
    t.z = mPos.z;
    t.y = t.y - mClsnYOffset;
    mdCcAcPos_c1.pos.x = t.x;
    mdCcAcPos_c1.pos.y = t.y;
    mdCcAcPos_c1.pos.z = t.z;
    mdCcAcPos_c2.pos.x = t.x;
    mdCcAcPos_c2.pos.y = t.y;
    mdCcAcPos_c2.pos.z = t.z;
    CallStateUpdate();
    return 1;
}

int daObjBlockS_c::InitResources()
{
    ResourceDescriptor *res = 0;
    if (actorID == ACTOR_BLOCK_S)
        res = &sBlockSResources;
    if (res == 0)
        return 0;
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mHomeAngleX = mAngle.x;
    mHomeAngleY = mAngle.y;
    mHomeAngleZ = mAngle.z;
    mModel.SetFile(dExtSimpleModel_c::LoadFile(*res->model), 1, -1);
    mShadowModel.InitCuboid();
    mMeshCollider.SetFile((KCL_File *)dBgW_Kc::LoadFile(*res->collision), mClsnMat, OBJ_BLOCK_S_CLSN_SCALE, mAngle.y,
                          *res->clps);
    mWithMeshClsn.Init(this, FX32_CONST(40), FX32_CONST(40), 0, 0);
    mWithMeshClsn.StartDetectingWater();
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    SetState(STATE_IDLE);
    mEatingPlayer = 0;
    ResetToHome();
    return 1;
}

void daObjBlockS_c::OnGroundPounded(dActor_c &other)
{
    Kill();
}

int daObjBlockS_c::OnYoshiTryEat()
{
    unsigned char v = mBreakTimer;
    if (v != 0)
        return YOSHI_EAT_NONE;
    return YOSHI_EAT_HOLD;
}

void daObjBlockS_c::OnTurnIntoEgg(daPly_c &player) {
    if (player.IsCollectingCap()) {
        if (mCoinsPaid != 1) {
            GivePlayerCoins(player, OBJ_BLOCK_S_NUM_COINS, 0);
            mCoinsPaid = 1;
        }
    } else {
        unsigned int count = 0;
        if (mCoinsPaid != 1) {
            mCoinsPaid = 1;
            count = OBJ_BLOCK_S_NUM_COINS;
        }
        player.RegisterEggCoinCount(count, 0, 0);
    }
    SetState(STATE_BROKEN);
}

daObjBlockS_c *daObjBlockS_c_classInit() {
    return new daObjBlockS_c();
}

ModelFile gBrokenBlockSModelFile(ASSET_BROKEN_BLOCK_S_BMD);
ClsnFile gBrokenBlockSCollisionFile(ASSET_BROKEN_BLOCK_S_KCL);

ResourceDescriptor sBlockSResources = {
    &gBrokenBlockSModelFile,
    &gBrokenBlockSCollisionFile,
    &gBlockSClps,
};

extern BlockSStateFn sBlockSEnterIdlePmf;
extern BlockSStateFn sBlockSUpdateIdlePmf;
extern BlockSStateFn sBlockSEnterCarriedPmf;
extern BlockSStateFn sBlockSUpdateCarriedPmf;
extern BlockSStateFn sBlockSEnterThrownPmf;
extern BlockSStateFn sBlockSUpdateThrownPmf;
extern BlockSStateFn sBlockSEnterSpitOutPmf;
extern BlockSStateFn sBlockSUpdateSpitOutPmf;
extern BlockSStateFn sBlockSEnterBouncingPmf;
extern BlockSStateFn sBlockSUpdateBouncingPmf;
extern BlockSStateFn sBlockSEnterInMouthPmf;
extern BlockSStateFn sBlockSUpdateInMouthPmf;
extern BlockSStateFn sBlockSEnterBrokenPmf;
extern BlockSStateFn sBlockSUpdateBrokenPmf;

BlockSStateEntry sBlockSStates[7] = {
    { sBlockSEnterIdlePmf, sBlockSUpdateIdlePmf },
    { sBlockSEnterCarriedPmf, sBlockSUpdateCarriedPmf },
    { sBlockSEnterThrownPmf, sBlockSUpdateThrownPmf },
    { sBlockSEnterSpitOutPmf, sBlockSUpdateSpitOutPmf },
    { sBlockSEnterBouncingPmf, sBlockSUpdateBouncingPmf },
    { sBlockSEnterInMouthPmf, sBlockSUpdateInMouthPmf },
    { sBlockSEnterBrokenPmf, sBlockSUpdateBrokenPmf },
};
