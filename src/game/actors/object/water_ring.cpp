#pragma defer_codegen off

#include "game/game_common.h"
#include "game/actors/object/water_ring.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_texture_srt.h"
#include "game/player/player_actor.h"
#include "engine/math/approach_helpers.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "game/actors/object/manta_ray.h"
#include "game/actors/object/jet_stream.h"

#define ACTOR_PLAYER 191
#define WATER_RING_HEAL_AMOUNT 0x100
#define WATER_RING_ALPHA_FULL 0x1f
#define WATER_RING_ALPHA_MIN 2
#define WATER_RING_PASSED_FADE_STEP 2
#define WATER_RING_PASSED_GROW_STEP 0x199
#define WATER_RING_PASSED_MAX_SCALE 0x2ffd
#define WATER_RING_PASSED_FRAMES 100
#define WATER_RING_ACTIVE_FRAMES 200
#define WATER_RING_FADE_START_FRAMES 30
#define WATER_RING_TYPE_MANTA 1
#define WATER_RING_TYPE_HAKIDASI 2
#define WATER_RING_TYPE_PARAM_MASK 0xff
#define WATER_RING_BASE_SCALE_STEP_MANTA 0x333
#define WATER_RING_BASE_SCALE_STEP 0x199
#define WATER_RING_WOBBLE_PHASE_STEP 0x1000
#define WATER_RING_WOBBLE_AMPLITUDE 0x400
#define WATER_RING_SPIN_PHASE_STEP 0x800
#define WATER_RING_SPIN_AMPLITUDE 0x100

extern daWater_Ring_c::State sPassedState;
extern daWater_Ring_c::State sActiveState;
extern Vector3 sWaterRingColliderOffset;
extern BTA_File gWRingBta;

extern "C" {
int AngleDiff(int a, int b);
}

extern ModelFile gWRingModelFile;

daWater_Ring_c::~daWater_Ring_c() {}

void daWater_Ring_c::CheckPlayerPass() {
    Vector3 otherPos;
    Vector3 offset;
    dActor_c *other;
    int isPlayer;
    u32 id;

    mTextureTransformer.speed = FX32_ONE;
    offset = sWaterRingColliderOffset;
    mdCcAcPos_c.SetPosRelativeToActor(offset);
    id = mdCcAcPos_c.otherOwner;
    if (id == 0)
        return;
    other = dActor_c::FindWithID(id);
    if (other == 0)
        return;
    isPlayer = (other->actorID == ACTOR_PLAYER);
    if (isPlayer == 0)
        return;

    {
        const Vector3 &pos = other->mPos;
        otherPos.x = pos.x;
        otherPos.y = pos.y;
        otherPos.z = pos.z;
    }
    if (AngleDiff(mAngle.x, Vec3_VertAngle(&mPos, &otherPos)) >= DEG(67.5))
        return;
    if ((mRingType == 1 && ((mPrevPlayerAngle >> 16) & 1) != ((HorzAngleToCPlayer() >> 16) & 1)) ||
        mRingType != 1) {
        if (mRingType == 1)
            static_cast<daPly_c *>(other)->Heal(WATER_RING_HEAL_AMOUNT);
        mTextureTransformer.speed = FX32_CONST(4);
        SetState(&sPassedState);
    } else {
        mPrevPlayerAngle = HorzAngleToCPlayer();
    }
}

int daWater_Ring_c::StatePassed() {
    mOpacity -= WATER_RING_PASSED_FADE_STEP;
    if (mOpacity < WATER_RING_ALPHA_MIN)
        mOpacity = WATER_RING_ALPHA_MIN;
    ApproachLinear(mScale.x, FX32_CONST(3), WATER_RING_PASSED_GROW_STEP);
    mScale.z = mScale.x;
    mScale.y = mScale.z;
    if (mStateTimer == 0 || mScale.x >= WATER_RING_PASSED_MAX_SCALE)
        MarkForDestruction();
    return 1;
}

int daWater_Ring_c::InitStatePassed() {
    mOpacity = WATER_RING_ALPHA_FULL;
    mStateTimer = WATER_RING_PASSED_FRAMES;
    int type = mRingType;
    if (type == WATER_RING_TYPE_MANTA || type == WATER_RING_TYPE_HAKIDASI) {
        dActor_c *spawner = mSpawner;
        if (spawner != 0) {
            if (type == WATER_RING_TYPE_MANTA) {
                static_cast<daManta_c *>(spawner)->mHitRing = this;
            } else {
                static_cast<daWater_Hakidasi_c *>(spawner)->mPassedRing = this;
            }
        }
    }
    return 1;
}

int daWater_Ring_c::StateActive() {
    int spd;
    CheckPlayerPass();
    if (mStateTimer < WATER_RING_FADE_START_FRAMES) {
        if (mOpacity >= WATER_RING_ALPHA_MIN)
            mOpacity--;
    }
    spd = (mRingType == WATER_RING_TYPE_MANTA) ? WATER_RING_BASE_SCALE_STEP_MANTA : WATER_RING_BASE_SCALE_STEP;
    mWobblePhase += WATER_RING_WOBBLE_PHASE_STEP;
    {
        s16 phase = mWobblePhase;
        int wobble = FX_MUL(FX_SinIdx((u16)phase >> 4), WATER_RING_WOBBLE_AMPLITUDE);
        int target = wobble + mScaleBase;
        ApproachLinear(mScaleBase, FX32_CONST(2), spd);
        ApproachLinear(mScale.x, target, spd);
    }
    mSpinPhase += WATER_RING_SPIN_PHASE_STEP;
    {
        s16 phase = mSpinPhase;
        mPrevAngle.x += FX_MUL(FX_SinIdx((u16)phase >> 4), WATER_RING_SPIN_AMPLITUDE);
    }
    mScale.z = mScale.x;
    mScale.y = mScale.z;
    if (mStateTimer == 0 || mOpacity <= 1)
        MarkForDestruction();
    return 1;
}

s32 daWater_Ring_c::InitStateActive() {
    mStateTimer = WATER_RING_ACTIVE_FRAMES;
    mPrevPlayerAngle = HorzAngleToCPlayer();
    return 1;
}

int daWater_Ring_c::SetState(const State *state) {
    mState = state;
    if (mState->init == 0)
        return 1;
    return (this->*mState->init)();
}

void daWater_Ring_c::UpdateModel() {
    Vector3 v;
    Vec3_Asr(&v, &mPos, 3);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mModel.ApplyOpacity(mOpacity, 1);
    mModel.mat4x3 = gScratchMtx;
}

int daWater_Ring_c::CleanupResources() {
    gWRingModelFile.Release();
    return 1;
}

void daWater_Ring_c::OnPendingDestroy() {}

int daWater_Ring_c::Render() {
    mTextureTransformer.Update(mModel.data);
    mModel.Render(&mScale);
    return 1;
}

int daWater_Ring_c::Behavior() {
    DecIfAbove0_Short(&mStateTimer);
    if (mState->execute)
        (this->*mState->execute)();
    UpdatePos(&mdCcAcPos_c);
    mAngle.x = mPrevAngle.x;
    mAngle.y = mPrevAngle.y;
    mAngle.z = mPrevAngle.z;
    UpdateModel();
    mdCcAcPos_c.Clear();
    mdCcAcPos_c.Update();
    mTextureTransformer.Advance();
    return 1;
}

int daWater_Ring_c::InitResources() {
    BMD_File *f = dExtSimpleModel_c::LoadFile(gWRingModelFile);
    if (mModel.SetFile(f, 1, -1) == 0)
        return 0;

    mRingType = param1 & WATER_RING_TYPE_PARAM_MASK;
    if (mRingType > WATER_RING_TYPE_HAKIDASI || mRingType == WATER_RING_TYPE_PARAM_MASK) {
        mRingType = 0;
    }

    dExtAnmTexSRT_c::Prepare(*(BMD_File *)gWRingModelFile.filePtr, gWRingBta);
    mTextureTransformer.SetFile(gWRingBta, ANIM_LOOP, FX32_ONE, 0);

    mTextureTransformer.speed = FX32_ONE;
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;

    Vector3 v = sWaterRingColliderOffset;
    mdCcAcPos_c.Init(this, v, FX32_CONST(136), FX32_CONST(232), DCC_CHAR_MOVEMENT | DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);

    mOpacity = WATER_RING_ALPHA_FULL;
    SetState(&sActiveState);
    return 1;
}

daWater_Ring_c *daWater_Ring_c_classInit() {
    return new daWater_Ring_c();
}

daWater_Ring_c::State sActiveState = {
    &daWater_Ring_c::InitStateActive,
    &daWater_Ring_c::StateActive,
};
daWater_Ring_c::State sPassedState = {
    &daWater_Ring_c::InitStatePassed,
    &daWater_Ring_c::StatePassed,
};
