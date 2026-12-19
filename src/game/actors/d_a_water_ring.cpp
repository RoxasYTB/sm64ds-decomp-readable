//cpp
/* Two states, each a daWater_Ring_c::State of member-function pointers:
 * active (InitStateActive / StateActive, sActiveState), installed by
 * InitResources, and passed (InitStatePassed / StatePassed,
 * sPassedState), installed by CheckPlayerPass once the player swims
 * through. SetState installs a state; UpdateModel poses the model each frame.
 *
 * What stays:
 * - The data_ov064_* tables keep address names. The four .data member-pointer
 *   constants are owned here. The collider offset stays an extern Vector3.
 */

#pragma defer_codegen off

#include "common.h"
#include "daWater_Ring_c.h"
#include "SharedFilePtr.h"
#include "dExtAnmTexSRT_c.h"
#include "daPly_c.h"
#include "math/Approach.h"
#include "nitro/fx/fx_trig.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "daManta_c.h"
#include "daWater_Hakidasi_c.h"

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191
#define WATER_RING_HEAL_AMOUNT 0x100 /* Heal amount when the player swims through (the same as one coin) */
#define WATER_RING_ALPHA_FULL 0x1f   /* mOpacity is a 5-bit alpha */
#define WATER_RING_ALPHA_MIN 2       /* the faintest alpha the ring keeps while it fades */
#define WATER_RING_PASSED_FADE_STEP 2 /* alpha lost per frame once passed */
#define WATER_RING_PASSED_GROW_STEP 0x199 /* scale gained per frame once passed (~0.1) */
#define WATER_RING_PASSED_MAX_SCALE 0x2ffd /* the passed ring is removed at this scale (~3.0) */
#define WATER_RING_PASSED_FRAMES 100 /* mStateTimer of the passed state */
#define WATER_RING_ACTIVE_FRAMES 200 /* mStateTimer of the active state: the ring lasts this long */
#define WATER_RING_FADE_START_FRAMES 30 /* the active ring starts to fade when its timer is below this */
#define WATER_RING_TYPE_MANTA 1      /* mRingType: the ring is a daManta_c's */
#define WATER_RING_TYPE_HAKIDASI 2   /* ... a daWater_Hakidasi_c's */
#define WATER_RING_TYPE_PARAM_MASK 0xff /* param1 low byte; 0xff means the plain ring */
#define WATER_RING_BASE_SCALE_STEP_MANTA 0x333 /* ApproachLinear step of mScaleBase toward 2.0 for the manta ring (~0.2) */
#define WATER_RING_BASE_SCALE_STEP 0x199
#define WATER_RING_WOBBLE_PHASE_STEP 0x1000 /* mWobblePhase advance per frame, angle units */
#define WATER_RING_WOBBLE_AMPLITUDE 0x400 /* scale wobble, 20.12: 0.25 */
#define WATER_RING_SPIN_PHASE_STEP 0x800 /* mSpinPhase advance per frame */
#define WATER_RING_SPIN_AMPLITUDE 0x100 /* mPrevAngle.x swing per frame, angle units */

/* The two state tables, ov064 .bss; the definitions at the end of this
   file fill them from .data rows holding these methods' addresses. Each
   table is one State (init + execute); the descriptors below are the
   single-handler constants it copies. */
extern daWater_Ring_c::State sPassedState; /* passed */
extern daWater_Ring_c::State sActiveState; /* active */
extern Vector3 sWaterRingColliderOffset; /* the collider offset */
extern BTA_File gWRingBta; /* the ring's BTA */

/* local extern: no shared header declares these. */
extern "C" {
int AngleDiff(int a, int b);
}

extern ModelFile gWRingModelFile; /* the ring's BMD */

daWater_Ring_c::~daWater_Ring_c() {}

/* Checks whether the player swam through the ring this frame. */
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
    /* `otherPos = other->mPos` is 4 bytes short: the ROM materializes
       &other->mPos before the three copies. */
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

/* Fading out: grows and fades until it is gone. */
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

/* Init of the passed state: tells the spawner which ring was hit. */
int daWater_Ring_c::InitStatePassed() {
    mOpacity = WATER_RING_ALPHA_FULL;
    mStateTimer = WATER_RING_PASSED_FRAMES;
    int type = mRingType;
    if (type == WATER_RING_TYPE_MANTA || type == WATER_RING_TYPE_HAKIDASI) {
        dActor_c *spawner = mSpawner;
        if (spawner != 0) {
            /* The spawner's passed-ring slot: type 1 rings come from
               daManta_c, type 2 from daWater_Hakidasi_c. */
            if (type == WATER_RING_TYPE_MANTA) {
                static_cast<daManta_c *>(spawner)->mHitRing = this;
            } else {
                static_cast<daWater_Hakidasi_c *>(spawner)->mPassedRing = this;
            }
        }
    }
    return 1;
}

/* Main of the active state: wobbles, spins and waits for the player. */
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

/* Init of the active state. */
s32 daWater_Ring_c::InitStateActive() {
    mStateTimer = WATER_RING_ACTIVE_FRAMES;
    mPrevPlayerAngle = HorzAngleToCPlayer();
    return 1;
}

/* Installs a state and runs its init. */
int daWater_Ring_c::SetState(const State *state) {
    mState = state;
    if (mState->init == 0)
        return 1;
    return (this->*mState->init)();
}

/* Poses the model: position, rotation and opacity. */
void daWater_Ring_c::UpdateModel() {
    Vector3 v;
    Vec3_Asr(&v, &mPos, 3); /* matrix units are position >> 3 */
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

/* Static-init globals (was the handwritten __sinit_ov064_0211b518 shard):
 * active, then passed. Retail stores the constants in a different order;
 * the manifest reorders those equal-sized .data sections. */
daWater_Ring_c::State sActiveState = {
    &daWater_Ring_c::InitStateActive,
    &daWater_Ring_c::StateActive,
};
daWater_Ring_c::State sPassedState = {
    &daWater_Ring_c::InitStatePassed,
    &daWater_Ring_c::StatePassed,
};
