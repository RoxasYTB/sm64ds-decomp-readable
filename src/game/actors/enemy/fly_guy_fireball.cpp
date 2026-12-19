#pragma defer_codegen off

#include "game/actors/enemy/fly_guy_fireball.h"
#include "audio/sound_ids.h"
#include "base_types.h"
#include "game/game_common.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"

#define PROPELLER_HEYHO_FIRE_INIT_STATE0_STATE_TIMER_FRAMES 200

#define PROPELLER_HEYHO_FIRE_FIRE_VARIANT_PARAM_MASK 0xff

#define PROPELLER_HEYHO_FIRE_POS_SHIFT 3

#define ACTOR_PLAYER 191

struct BMD_File;

extern ModelFile gYureiMuchoBallModelFile;

extern daPropeller_Heyho_Fire_c::State sPropellerHeyhoFireState;

void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *v);

daPropeller_Heyho_Fire_c::~daPropeller_Heyho_Fire_c() {}

void daPropeller_Heyho_Fire_c::CheckPlayerHit() {
    dActor_c *otherActor;
    daPly_c *player;
    int isPlayer;
    int flags;
    Vector3 v;

    if (mdCcAc_c.otherOwner == 0) {
        return;
    }
    otherActor = dActor_c::FindWithID(mdCcAc_c.otherOwner);
    if (otherActor == 0) {
        return;
    }
    isPlayer = (otherActor->actorID == ACTOR_PLAYER);
    if (isPlayer == 0) {
        return;
    }
    player = static_cast<daPly_c *>(otherActor);
    if (player->mIsVanish != 0) {
        return;
    }
    if (player->mIsMetal != 0) {
        mDeflected = 1;
        Sound::Play(NCS_SEQARC_PLAYER, NCS_SE_PT_METAL_REBOUND, mCamSpacePos);
        mPrevAngle.y -= DEG(180);
        mSpeed.x = 0;
        mSpeed.y = FX32_CONST(30);
        mSpeed.z = 0;
        mVertAccel = -FX32_CONST(4);
        return;
    }
    flags = mdCcAc_c.hitFlags;
    SmallPoofDust();
    PlayBank3SoundAtPosition(NCS_SE_SCT_DISAPPEAR, &mCamSpacePos);
    MarkForDestruction();
    if ((flags & DCC_MEGA_CHARACTER) != 0) {
        return;
    }
    v.x = mPos.x;
    v.y = mPos.y;
    v.z = mPos.z;
    player->Hurt(v, 1, FX32_CONST(12), 1, 0, 1);
}

int daPropeller_Heyho_Fire_c::State0() {
    if (mStateTimer == 0 || mWithMeshClsn.IsOnGround() || mWithMeshClsn.IsOnWall()) {
        SmallPoofDust();
        PlayBank3SoundAtPosition(NCS_SE_SCT_DISAPPEAR, &mCamSpacePos);
        MarkForDestruction();
        return 1;
    }
    if (mDeflected == 0)
        CheckPlayerHit();
    return 1;
}

int daPropeller_Heyho_Fire_c::InitState0() {
    mStateTimer = PROPELLER_HEYHO_FIRE_INIT_STATE0_STATE_TIMER_FRAMES;
    return 1;
}

int daPropeller_Heyho_Fire_c::SetState(State *state) {
    mCurrentState = state;
    State *s = mCurrentState;
    if (s->mInit == 0)
        return 1;
    return (this->*(s->mInit))();
}

void daPropeller_Heyho_Fire_c::UpdateModelMatrix() {
    Vector3 v;
    Vec3_Asr(&v, &mPos, PROPELLER_HEYHO_FIRE_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3 = gScratchMtx;
}

int daPropeller_Heyho_Fire_c::CleanupResources() {
    gYureiMuchoBallModelFile.Release();
    return 1;
}

void daPropeller_Heyho_Fire_c::OnPendingDestroy() {}

int daPropeller_Heyho_Fire_c::Render() {
    mModel.Render(0);
    return 1;
}

int daPropeller_Heyho_Fire_c::Behavior() {
    DecIfAbove0_Short(&mStateTimer);
    State *h = mCurrentState;
    if (h->mMain != 0) {
        (this->*(h->mMain))();
    }
    {
        int speed = mSpeed.y;
        int accel = mVertAccel;
        int limit = mTerminalVelocity;
        int keep = mSpeed.z;
        int next = speed + accel;
        if (next >= limit)
            limit = next;
        mSpeed.y = limit;
        mSpeed.z = keep;
        UpdatePosWithOnlySpeed(&mdCcAc_c);
    }
    UpdateWMClsn(mWithMeshClsn, 0);
    mAngle.y = mPrevAngle.y;
    UpdateModelMatrix();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daPropeller_Heyho_Fire_c::InitResources() {
    BMD_File *file = dExtSimpleModel_c::LoadFile(gYureiMuchoBallModelFile);
    if (mModel.SetFile(file, 1, -1) == 0)
        return 0;
    mFireVariant = param1 & PROPELLER_HEYHO_FIRE_FIRE_VARIANT_PARAM_MASK;
    if (mFireVariant > 1)
        mFireVariant = 0;
    mTerminalVelocity = -FX32_CONST(100);
    mdCcAc_c.Init(this, FX32_CONST(10), FX32_CONST(10), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
    mAngle.y = mPrevAngle.y;
    mWithMeshClsn.Init(this, FX32_CONST(10), FX32_CONST(10), 0, 0);
    SetState(&sPropellerHeyhoFireState);
    return 1;
}

daPropeller_Heyho_Fire_c *daPropeller_Heyho_Fire_c_classInit(void) {
    return new daPropeller_Heyho_Fire_c;
}

daPropeller_Heyho_Fire_c::State sPropellerHeyhoFireState = {
    &daPropeller_Heyho_Fire_c::InitState0,
    &daPropeller_Heyho_Fire_c::State0,
};
