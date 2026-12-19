#include "game/game_common.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/actors/item/koopa_shell.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_query_ground.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/calc.h"
#include "audio/sound_player.h"
#include "engine/math/matrix_stack.h"

#define SHL_INIT_RESOURCES_STATE_TIMER_FRAMES 20
#define SHL_ST_RIDDEN_INIT_DESPAWN_TIMER_FRAMES 100

#define SHL_VULN_FLAGS (DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_YOSHI_TONGUE | DCC_ENEMY | DCC_PLAYER_INTERACT)

#define SHL_SHADOW_ALPHA 15
#define SHL_DEATH_FLAGS_COIN_AND_TRACK 3
#define SHL_BLINK_FRAMES 45
#define SHL_RIDE_BLOCK_FLAGS 0x26fe0
#define SHL_SLIP_SOUND_ICE_TYPE 7

#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_CLIP_RENDER 0x2
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191

typedef int (daShl_c::*ShlStateFn)();
struct ShlState {
    ShlStateFn enter;
    ShlStateFn tick;
};
struct ShlStateEnd {
    ShlState rec;
    ShlStateFn tail[3];
};

extern "C" {
extern ShlState sShellRiddenState;
extern ShlState sShellHeldState;
extern ShlState sShellIdleState;
extern ShlStateEnd sShellSlidingState;
extern ModelFile gShellGreenModelFile;
extern ModelFile gShellRedModelFile;
extern SharedFilePtr *const sShlModelFiles[2] = {
    &gShellGreenModelFile,
    &gShellRedModelFile,
};
}

int SurfaceInfo_TestFlag0x20(int *si);

daShl_c *daShl_c_classInit() {
    return new daShl_c();
}

s32 daShl_c::OnYoshiTryEat()
{
    return mModelIndex == 0 ? YOSHI_EAT_HOLD : YOSHI_EAT_FIRE;
}

s32 daShl_c::InitResources()
{
    mModelIndex = param1 & 1;
    mVariant = (param1 >> 4) & 1;
    BMD_File *bmd = dExtSimpleModel_c::LoadFile(*sShlModelFiles[mModelIndex]);
    if (mModel.SetFile(bmd, 1, 1) == 0)
        return 0;
    if (mShadowModel.InitCylinder() == 0)
        return 0;
    mdCc_c.Init(this, FX32_CONST(60), FX32_CONST(70), DCC_CHAR_PROJECTILE | DCC_COLLECTABLE, SHL_VULN_FLAGS);
    mSpawnPos.x = mPos.x;
    mSpawnPos.y = mPos.y;
    mSpawnPos.z = mPos.z;
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(50);
    mStateTimer = SHL_INIT_RESOURCES_STATE_TIMER_FRAMES;
    mCarrier = 0;
    mMeshClsn.Init(this, FX32_CONST(40), FX32_CONST(40), 0, 0);
    mMeshClsn.StartDetectingWater();
    SetState(&sShellIdleState);
    mParticleHandle_3d4 = 0;
    mParticleHandle_3d0 = mParticleHandle_3d4;
    mParticleHandle_3cc = mParticleHandle_3d0;
    mParticleHandle_3c8 = mParticleHandle_3cc;
    return 1;
}

s32 daShl_c::Behavior()
{
    if (this->UpdateKillByWallOrGround(&mMeshClsn, &mModel, SHL_DEATH_FLAGS_COIN_AND_TRACK) != 0)
        return 1;

    if (UpdateYoshiEat(mMeshClsn) != 0) {
        if (mEatenByYoshi != 0) {
            mSpawnAngleY = mPrevAngle.y;
            SetState(&sShellSlidingState.rec);
            mFlags &= ~ACTOR_FLAG_SPAT_OUT;
            mEatenByYoshi = 0;
        }
        UpdateModelAndShadow();
        mdCc_c.Clear();
        return 1;
    }

    if (mDespawnTimer != 0 && mState == &sShellIdleState) {
        if (DecIfAbove0_Byte(&mDespawnTimer) == 0) {
            MarkForDestruction();
            return 1;
        }
    } else {
        mDespawnTimer = 0;
    }

    DecIfAbove0_Short(&mStateTimer);

    {
        ShlState *st = mState;
        int res;
        if (st->tick == 0)
            res = 1;
        else
            res = (this->*st->tick)();
        if (res == 0)
            return 1;
    }

    HandlePlayerTouch();

    if (mVertAccel != 0) {
        UpdatePos(&mdCc_c);
        UpdateWMClsn(mMeshClsn, 0);
        if (mMeshClsn.IsOnGround() != 0 || mMeshClsn.IsOnWall() != 0) {
            if (mMeshClsn.IsOnWall() != 0) {
                if (mState == &sShellSlidingState.rec) {
                    PoofDust();
                    MarkForDestruction();
                    return 0;
                }
            }
            if (mMeshClsn.IsOnGround() != 0) {
                if (mState == &sShellIdleState) {
                    mVertAccel = 0;
                    mSpeed.y = 0;
                }
                if (mState != &sShellRiddenState &&
                    mState != &sShellHeldState)
                    VanishOnWater();
            }
        }
    }

    if (mModelIndex == 0)
        UpdateRideTrail();
    UpdateModelAndShadow();
    mdCc_c.Clear();
    if (mState != &sShellRiddenState)
        mdCc_c.Update();
    return 1;
}

s32 daShl_c::Render()
{
    int b = (mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
    if (b != 0)
        return 1;
    {
        unsigned char v = mDespawnTimer;
        if (v < SHL_BLINK_FRAMES) {
            if (v & 1)
                return 1;
        }
    }
    mModel.Render(0);
    return 1;
}

void daShl_c::OnPendingDestroy()
{
}

s32 daShl_c::CleanupResources()
{
    sShlModelFiles[mModelIndex]->Release();
    return 1;
}

int daShl_c::SetState(ShlState *state) {
    mState = state;
    ShlState *st = mState;
    if (st->enter == 0)
        return 1;
    return (this->*st->enter)();
}

int daShl_c::St_Idle_Init() {
    mHorzSpeed = 0;

    if (mVariant != 0) {
        mFlags |= ACTOR_FLAG_GRABBABLE;
        mdCc_c.vulnFlags |= DCC_GRAB;
        mVertAccel = 0;
    }

    return 1;
}

int daShl_c::St_Idle_Main() {
    return 1;
}

int daShl_c::St_Sliding_Init() {
    mPrevAngle.y = mSpawnAngleY;
    mAngle.y = mPrevAngle.y;
    mHorzSpeed = FX32_CONST(30);
    mVertAccel = -FX32_CONST(2);
    mdCc_c2.Init(this, FX32_CONST(40), FX32_CONST(60), DCC_CHAR_MOVEMENT | DCC_EGG | DCC_COLLECTABLE, 0);
    return 1;
}

int daShl_c::St_Sliding_Main() {
    mAngle.y += DEG(22.5);
    mdCc_c2.Clear();
    mdCc_c2.Update();
    return 1;
}

int daShl_c::St_Ridden_Init() {
    mdCc_c.Init(this, 0, 0, DCC_CHAR_MOVEMENT | DCC_COLLECTABLE, 0);
    mFlags &= ~(MFLAG_CLIP_BEHAVIOR | MFLAG_CLIP_RENDER);
    mDespawnTimer = SHL_ST_RIDDEN_INIT_DESPAWN_TIMER_FRAMES;
    return 1;
}

int daShl_c::St_Ridden_Main() {
    if (mCarrier == 0 || mCarrier->IsOnShell() == 0) {
        PoofDust();
        MarkForDestruction();
        return 0;
    }
    mPos = mCarrier->mPos;
    mAngle.y += DEG(22.5);
    return 1;
}

int daShl_c::St_Held_Init() {
    mdCc_c.flags |= DCC_CHAR_MOVEMENT;
    mdCc_c.flags &= ~DCC_CHAR_PROJECTILE;
    return 1;
}

int daShl_c::St_Held_Main() {
    int b = (mFlags & ACTOR_FLAG_HELD) != 0;
    if (!b) {
        PoofDust();
        MarkForDestruction();
    }
    return 1;
}

int daShl_c::OnJumpedOn(dActor_c *player) {
    if (mCarrier != 0)
        return 0;
    mCarrier = static_cast<daPly_c *>(player);
    if (mState != &sShellRiddenState)
        SetState(&sShellRiddenState);
    return 1;
}

int daShl_c::OnKicked(dActor_c *kicker) {
    if (mState == &sShellSlidingState.rec)
        return 0;
    mSpawnAngleY = kicker->mAngle.y;
    SetState(&sShellSlidingState.rec);
    return 1;
}

void daShl_c::UpdateModelAndShadow() {
    int carried = (mFlags & ACTOR_FLAG_CARRIED) != 0;
    if (carried) {
        Vector3 offset;
        offset.x = FX32_CONST(30);
        offset.y = -FX32_CONST(30);
        offset.z = FX32_CONST(50);
        mModel.mat4x3 = *UpdateCarry(*mCarrier, offset);
    } else {
        Matrix4x3_FromRotationY(&mModel.mat4x3, mAngle.y);
        mModel.mat4x3.t.x = mPos.x >> 3;
        mModel.mat4x3.t.y = mPos.y >> 3;
        mModel.mat4x3.t.z = mPos.z >> 3;
    }
    int hidden = (mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
    if (hidden)
        return;
    DropShadowRadHeight(mShadowModel, mModel.mat4x3, FX32_CONST(80), FX32_CONST(80), SHL_SHADOW_ALPHA);
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

void daShl_c::HandlePlayerTouch() {
    daPly_c *player;
    s32 hit;
    u32 id;
    Vector3 v1, v2;

    id = mdCc_c.otherOwner;
    if (id == 0)
        return;
    player = static_cast<daPly_c *>(dActor_c::FindWithID(id));
    if (!player)
        return;

    {
        if (!IsPlayerActor(player))
            return;
    }
    if (mStateTimer != 0)
        return;

    hit = mdCc_c.hitFlags;
    if (hit & DCC_MEGA_CHARACTER) {
        Vector3_16 dir;
        dir.x = FX32_CONST(2);
        dir.y = 0;
        dir.z = 0;
        KillByInvincibleChar(dir, *player, mdCc_c.height >> 1);
        return;
    }

    if (mVariant != 0) {
        if (mState != &sShellIdleState)
            return;
        if (!(hit & DCC_GRAB))
            return;
        if (player->TryGrab(*this) == 0)
            return;
        mCarrier = player;
        SetState(&sShellHeldState);
        return;
    }

    if (mModelIndex != 0) {
        s32 attack = hit & (DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK);
        if (attack) {
            PlayLandingSound(attack);
            OnKicked(player);
            return;
        }
        if (mState != &sShellSlidingState.rec)
            return;
        v1.x = mPos.x;
        v1.y = mPos.y;
        v1.z = mPos.z;
        player->Hurt(v1, 1, FX32_CONST(12), 1, 0, 1);
        return;
    }

    if (mState == &sShellSlidingState.rec) {
        v2.x = mPos.x;
        v2.y = mPos.y;
        v2.z = mPos.z;
        player->Hurt(v2, 1, FX32_CONST(12), 1, 0, 1);
        return;
    }

    if (mState != &sShellIdleState)
        return;
    if (hit & SHL_RIDE_BLOCK_FLAGS)
        return;
    if ((player)->StartShellRide(this) != 1)
        return;
    OnJumpedOn(player);
}

void daShl_c::UpdateRideTrail() {
    Vector3 trail = mPos;

    if (mState == &sShellRiddenState && mCarrier != 0 && mCarrier->mIsAirborne == 0) {
        dBgCh_Gnd ground;
        ground.StartDetectingWater();
        Vector3 probe(mPos.x, mPos.y + FX32_CONST(50), mPos.z);
        ground.SetObjAndPos(probe, this);
        if (ground.DetectClsn())
        {
            if (SurfaceInfo_TestFlag0x20((int *)&ground.surface)) {
                trail.y = ground.clsnY + FX32_CONST(60);
                mParticleHandle_3d4 = 0;
                mParticleHandle_3c8 = mParticleHandle_3d4;
                mParticleHandle_3cc = Particle::System::NewCheckWaterRipple(
                    mParticleHandle_3cc, kPtclShellRideWaterA, trail.x, trail.y, trail.z, 0);
                mParticleHandle_3d0 = Particle::System::New(
                    mParticleHandle_3d0, kPtclShellRideWaterB, trail.x, trail.y, trail.z, 0, 0);
                if (mSoundID != ground.surface.clps.GetSoundType() + NCS_SE_PL_KOURA_SLIP_NOCODE)
                    mSoundHandle = 0;
                mSoundID = ground.surface.clps.GetSoundType() + NCS_SE_PL_KOURA_SLIP_NOCODE;
                mSoundHandle = Sound::PlayLong(mSoundHandle, 0, mSoundID, mCamSpacePos, 0);
                return;
            }
            if (ground.surface.clps.GetSurfaceType() == SURFACE_TYPE_LAVA) {
                if (ground.surface.clps.GetSoundType() == SHL_SLIP_SOUND_ICE_TYPE) {
                    trail.y = ground.clsnY + FX32_CONST(60);
                    mParticleHandle_3d4 = 0;
                    mParticleHandle_3c8 = mParticleHandle_3d4;
                    mParticleHandle_3cc = Particle::System::NewCheckWaterRipple(
                        mParticleHandle_3cc, kPtclShellRideWaterA, trail.x, trail.y, trail.z, 0);
                    mParticleHandle_3d0 = Particle::System::New(
                        mParticleHandle_3d0, kPtclShellRideWaterB, trail.x, trail.y, trail.z, 0, 0);
                    if (mSoundID != ground.surface.clps.GetSoundType() + NCS_SE_PL_KOURA_SLIP_NOCODE)
                        mSoundHandle = 0;
                    mSoundID = ground.surface.clps.GetSoundType() + NCS_SE_PL_KOURA_SLIP_NOCODE;
                    mSoundHandle = Sound::PlayLong(mSoundHandle, 0, mSoundID, mCamSpacePos, 0);
                } else {
                    trail.y = ground.clsnY + FX32_CONST(10);
                    mParticleHandle_3d0 = 0;
                    mParticleHandle_3cc = mParticleHandle_3d0;
                    mParticleHandle_3d4 = mParticleHandle_3cc;
                    mParticleHandle_3c8 = Particle::System::New(
                        mParticleHandle_3c8, kPtclShellRideLava, trail.x, trail.y, trail.z, 0, 0);
                    if (mSoundID != NCS_SE_PL_KOURA_SLIP_MAGMA)
                        mSoundHandle = 0;
                    mSoundID = NCS_SE_PL_KOURA_SLIP_MAGMA;
                    mSoundHandle = Sound::PlayLong(mSoundHandle, 0, mSoundID, mCamSpacePos, 0);
                }
                return;
            }
            if (mSoundID != ground.surface.clps.GetSoundType() + NCS_SE_PL_KOURA_SLIP_NOCODE)
                mSoundHandle = 0;
            mSoundID = ground.surface.clps.GetSoundType() + NCS_SE_PL_KOURA_SLIP_NOCODE;
            mSoundHandle = Sound::PlayLong(mSoundHandle, 0, mSoundID, mCamSpacePos, 0);
        }
        else
        {
            mSoundHandle = 0;
            mSoundID = 0;
        }
    }

    mParticleHandle_3d0 = 0;
    mParticleHandle_3cc = mParticleHandle_3d0;
    mParticleHandle_3c8 = mParticleHandle_3cc;
    trail.y += FX32_CONST(30);
    mParticleHandle_3d4 = Particle::System::New(mParticleHandle_3d4, kPtclShellRideTrail, trail.x,
                                                trail.y, trail.z, 0, 0);
}

void daShl_c::VanishOnWater() {
    if (!mMeshClsn.IsOnGround())
        return;
    dBgPi *floor = mMeshClsn.GetFloorResult();
    if (!SurfaceInfo_TestFlag0x20((int *)&floor->surface))
        return;
    PoofDust();
    MarkForDestruction();
}

extern "C" ShlState sShellIdleState = {
    &daShl_c::St_Idle_Init,
    &daShl_c::St_Idle_Main,
};
extern "C" ShlStateEnd sShellSlidingState = {
    {&daShl_c::St_Sliding_Init, &daShl_c::St_Sliding_Main},
};
extern "C" ShlState sShellRiddenState = {
    &daShl_c::St_Ridden_Init,
    &daShl_c::St_Ridden_Main,
};
extern "C" ShlState sShellHeldState = {
    &daShl_c::St_Held_Init,
    &daShl_c::St_Held_Main,
};
