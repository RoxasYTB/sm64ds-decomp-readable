#include "game/game_common.h"
#include "game/actors/enemy/mr_i_projectile.h"
#include "game/actor/spawn_params.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/player/player_actor.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_types.h"

#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191

#define EYBM_LIFE_FRAMES 150
#define EYBM_SHADOW_ALPHA 0xf

extern Vector3 sEyBmColliderOffset;

static inline int IsBeingEaten(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_A) != 0;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

daEyBm_c *daEyBm_c_classInit() {
    return new daEyBm_c();
}

extern "C" SpawnInfo<daEyBm_c> g_profile_EYEKUN_BEAM = {
    daEyBm_c_classInit, 0x0108, 0x007a, 0x00000002, 0, 0x00019000, 0x01000000, 0x01000000};

int daEyBm_c::InitResources() {
    if (!mShadowModel.InitCylinder())
        return 0;

    mdCcAcPos_c.Init(this, sEyBmColliderOffset, FX32_CONST(35), FX32_CONST(60), DCC_CHAR_MOVEMENT | DCC_ENEMY, DCC_YOSHI_TONGUE);
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mWithMeshClsn.Init(this, FX32_CONST(25), FX32_CONST(25), 0, 0);
    mVertAccel = 0;
    mTerminalVelocity = 0;
    mHorzSpeed = FX32_CONST(10);
    mLifeTimer = EYBM_LIFE_FRAMES;
    mMatrix = IDENTITY_MATRIX4X3;
    UpdateShadow();
    return 1;
}

int daEyBm_c::Behavior() {
    Vector3 offset;
    Vector3 velocity;
    if (IsInYoshiMouth(this))
        return 1;

    if (!IsBeingEaten(this)) {
        offset.x = sEyBmColliderOffset.x;
        offset.y = sEyBmColliderOffset.y;
        offset.z = sEyBmColliderOffset.z;
        mdCcAcPos_c.SetPosRelativeToActor(offset);

        velocity.z = mHorzSpeed;
        velocity.x = 0;
        velocity.y = 0;
        Matrix4x3_FromRotationY(&gScratchMtx, mPrevAngle.y);
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mPrevAngle.x);
        MTX_MultVec43(&velocity, &gScratchMtx, &mSpeed);

        mSpeed = mSpeed;

        UpdatePosWithOnlySpeed(&mdCcAcPos_c);
        UpdateCollision(mWithMeshClsn);
        HurtPlayer();
        UpdateShadow();
        mdCcAcPos_c.Clear();
        mdCcAcPos_c.Update();
        if (DecIfAbove0_Short(&mLifeTimer) == 0)
            SpawnDestroyEffect();
    } else {
        UpdateShadow();
    }
    return 1;
}

int daEyBm_c::Render() {
    mParticle1 =
        Particle::System::NewCleanParticle(mParticle1, kPtclMrIBeamA, mPos.x, mPos.y, mPos.z, 0);
    mParticle2 =
        Particle::System::NewCleanParticle(mParticle2, kPtclMrIBeamB, mPos.x, mPos.y, mPos.z, 0);
    return 1;
}
void daEyBm_c::OnPendingDestroy() {}

int daEyBm_c::CleanupResources() {
    return 1;
}

void daEyBm_c::UpdateShadow() {
    mMatrix.t.x = mPos.x >> 3;
    mMatrix.t.y = mPos.y >> 3;
    mMatrix.t.z = mPos.z >> 3;

    dBgCh_Gnd ground;
    ground.SetObjAndPos(mPos, this);
    fx32 depth;
    if (ground.DetectClsn())
        depth = (mPos.y - ground.clsnY) + FX32_CONST(30);
    else
        depth = FX32_CONST(500);
    DropShadowRadHeight(mShadowModel, mMatrix, FX32_CONST(80), depth, EYBM_SHADOW_ALPHA);
}

void daEyBm_c::HurtPlayer() {
    u32 ownerID = mdCcAcPos_c.otherOwner;
    if (!ownerID)
        return;
    dActor_c *found = dActor_c::FindWithID(ownerID);
    if (!found)
        return;
    if (!IsPlayerActor(found))
        return;
    if (mdCcAcPos_c.hitFlags & DCC_YOSHI_TONGUE)
        return;

    daPly_c *player = (daPly_c *)found;
    if (player->mIsVanish)
        return;

    Vector3 position;
    position.x = mPos.x;
    position.y = mPos.y;
    position.z = mPos.z;
    player->Hurt(position, 1, FX32_CONST(12), 1, 0, 1);
    SpawnDestroyEffect();
}

void daEyBm_c::UpdateCollision(dBgCh_Actr &collision) {
    dBgCh_Actr_UpdateDiscreteNoLava_veneer(&collision);
    if (collision.IsOnGround() || collision.IsOnWall())
        SpawnDestroyEffect();
}

void daEyBm_c::SpawnDestroyEffect() {
    mParticle1 = Particle::System::New(0, kPtclMrIBeamBurst, mPos.x, mPos.y, mPos.z, 0, 0);
    MarkForDestruction();
}

int daEyBm_c::OnYoshiTryEat() {
    return YOSHI_EAT_SWALLOW;
}

Vector3 sEyBmColliderOffset(0, -0x19000, 0);
