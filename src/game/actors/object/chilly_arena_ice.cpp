enum daObjEwbIce_c_AssetId {
    ASSET_EWB_ICE_A_BMD = 0x05e7,
    ASSET_EWB_ICE_A_KCL = 0x05e8,
    ASSET_EWB_ICE_B_BMD = 0x05e9,
    ASSET_EWB_ICE_B_KCL = 0x05ea,
    ASSET_EWB_ICE_C_BMD = 0x05eb,
    ASSET_EWB_ICE_C_KCL = 0x05ec
};

#pragma defer_codegen off

#include "game/actors/object/chilly_arena_ice.h"
#include "game/actors/boss/chief_chilly.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/approach_helpers.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define EWB_ICE_VARIANT_A 0
#define EWB_ICE_VARIANT_B 1
#define EWB_ICE_VARIANT_C 2
#define EWB_ICE_SLOT_STRIDE 0xc

struct CLPS_Block;

struct EwbIceFileSlot {
    SharedFilePtr *file;
    u8 pad[8];
};
struct EwbIceClpsSlot {
    CLPS_Block *clps;
    u8 pad[8];
};
typedef char EwbIceFileSlot_must_be_0xc[sizeof(EwbIceFileSlot) == 0xc ? 1 : -1];
typedef char EwbIceClpsSlot_must_be_0xc[sizeof(EwbIceClpsSlot) == 0xc ? 1 : -1];

struct daObjEwbIce_State {
    int (daObjEwbIce_c::*enter)();
    int (daObjEwbIce_c::*update)();
};
typedef char daObjEwbIce_State_must_be_0x10[sizeof(daObjEwbIce_State) == 0x10 ? 1 : -1];

extern ModelFile gEwbIceAModelFile;
extern ModelFile gEwbIceBModelFile;
extern ModelFile gEwbIceCModelFile;
extern ClsnFile gEwbIceACollisionFile;
extern ClsnFile gEwbIceBCollisionFile;
extern ClsnFile gEwbIceCCollisionFile;

extern daObjEwbIce_State sEwbIceReportState;
extern daObjEwbIce_State sEwbIceSinkState;
extern daObjEwbIce_State sEwbIceArenaState;

enum {
    ACTOR_EWB_ICE_A = 0xaa,
    ACTOR_EWB_ICE_B = 0xab,
    ACTOR_EWB_ICE_C = 0xac,
    ACTOR_KING_DONKETU = 0xda,

    kReportFrames = 3,
    kArenaFrames = 100,
    kSinkFrames = 400,
    kSinkQuietBelow = 397,
    kSinkSoundAt = 387,

    kWobbleAmp = 0x400,
    kWobbleStep = 0x800,
    kWobbleApproach = 0x40000,
    kSplashDrop = 0x12c000,
    kKillRise = 0x32000,
    kSurfaceAboveVoid = 0x96000,
    kDeathBelowVoid = 0xc8000,
    kFallAccel = 0xa000,
    kSinkSpeed = 0x14000,
    kTiltTarget = 0x2000,
    kTiltStep = 0x80
};

extern "C" {
}
void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *pos);

extern int gLevelMinY;

u8 sEwbIceCSpawnCount[4];
u8 sEwbIceBSpawnCount[4];
extern char sEwbIceModelColumn[];
extern char sEwbIceCollisionColumn[];
extern char sEwbIceClpsColumn[];
extern daObjEwbIce_State sEwbIceSettledState;

daObjEwbIce_c::~daObjEwbIce_c() {}

int daObjEwbIce_c::StateSettled_Update() {
    return 1;
}

int daObjEwbIce_c::StateSettled_Enter() {
    Vector3 pos;
    int y;

    mWobblePhase = 0;

    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    pos.x = mPos.x;
    y = mPos.y;
    pos.y = y;
    pos.z = mPos.z;
    pos.y = y - kSplashDrop;
    Particle::System::NewSimple(kPtclEwbIceSettleA, pos.x, pos.y, pos.z);
    Particle::System::NewSimple(kPtclEwbIceSettleB, pos.x, pos.y, pos.z);
    PlayBank3SoundAtPosition(NCS_SE_SCT_KID_STAGE_FALL, &mCamSpacePos);
    return 1;
}

int daObjEwbIce_c::StateArena_Update() {
    mWobbleAmp = kWobbleAmp;
    if (DecIfAbove0_Short(&mTimer) != 0) {
        s16 angle;
        s32 amp;
        int sine;

        mWobblePhase += kWobbleStep;
        angle = mWobblePhase;
        amp = mWobbleAmp;
        sine = FX_SinIdx(((int)((unsigned)(angle << 16) >> 16)) >> 4);
        mAngle.x = (s16)(amp + FX_MUL(amp, sine));
        ApproachLinear(mWobbleAmp, 0, kWobbleApproach);
        return 1;
    }
    mAngle.x = 0;
    mVertAccel = -kFallAccel;
    UpdatePos(0);
    if (mVariant == EWB_ICE_VARIANT_A) {
        int surface = gLevelMinY + kSurfaceAboveVoid;
        if (surface > mPos.y) {
            mPos.y = surface;
            mTimer = 0;
            mVertAccel = 0;
            mSpeed.y = 0;
            SetState(&sEwbIceSettledState);
        }
    }
    return 1;
}

int daObjEwbIce_c::StateArena_Enter() {
    mTimer = kArenaFrames;
    mTerminalVelocity = -kDeathBelowVoid;
    return 1;
}

int daObjEwbIce_c::StateSink_Update() {
    UpdatePos(0);
    if (mTimer < kSinkQuietBelow) {
        mVertAccel = 0;
        mSpeed.y = 0;
        if (mTimer == kSinkSoundAt)
            PlayBank3SoundAtPosition(NCS_SE_SCT_KID_STAGE_CRUMBLE, &mCamSpacePos);
        if (mTimer < kSinkSoundAt) {
            mVertAccel = -kFallAccel;
            ApproachLinear(mAngle.x, kTiltTarget, kTiltStep);
        }
    }
    if (DecIfAbove0_Short(&mTimer) == 0 || gLevelMinY - kDeathBelowVoid > mPos.y) {
        MarkForDestruction();
    }
    return 1;
}

int daObjEwbIce_c::StateSink_Enter() {
    int neg = -kSinkSpeed;
    mTimer = kSinkFrames;
    mVertAccel = neg;
    mTerminalVelocity = neg;
    return 1;
}

int daObjEwbIce_c::StateReport_Update() {
    if (DecIfAbove0_Short(&mTimer) == 1) {
        char *boss = (char *)dActor_c::FindWithActorID(ACTOR_KING_DONKETU, 0);
        if (boss != 0) {
            switch (actorID) {
            case ACTOR_EWB_ICE_A:
                mBossID = ((dActor_c *)boss)->uniqueID;
                break;
            case ACTOR_EWB_ICE_B: {
                char *slot = boss + mSpawnIndex * EWB_ICE_SLOT_STRIDE;
                ((daKing_Donketu_c *)slot)->mWaypointsA[0].x = mPos.x;
                ((daKing_Donketu_c *)slot)->mWaypointsA[0].y = mPos.y;
                ((daKing_Donketu_c *)slot)->mWaypointsA[0].z = mPos.z;
                break;
            }
            case ACTOR_EWB_ICE_C: {
                char *slot = boss + mSpawnIndex * EWB_ICE_SLOT_STRIDE;
                ((daKing_Donketu_c *)slot)->mWaypointsB[0].x = mPos.x;
                ((daKing_Donketu_c *)slot)->mWaypointsB[0].y = mPos.y;
                ((daKing_Donketu_c *)slot)->mWaypointsB[0].z = mPos.z;
                break;
            }
            }
        }
    }
    return 1;
}

int daObjEwbIce_c::StateReport_Enter() {
    return 1;
}

int daObjEwbIce_c::SetState(daObjEwbIce_State *state) {
    mState = state;
    if (mState->enter == 0)
        return 1;
    return (this->*(mState->enter))();
}

void daObjEwbIce_c::Kill() {
    Vector3 pos;
    Vector3 dust;

    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    pos.y += kKillRise;
    Particle::System::NewSimple(kPtclBgActorBreak, pos.x, pos.y, pos.z);
    dust = pos;
    PoofDustAt(dust);
    Sound::PlayBank3(NCS_SE_SCT_BLOCK_BURST, mCamSpacePos);
}

int daObjEwbIce_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    ((EwbIceFileSlot *)sEwbIceModelColumn)[mVariant].file->Release();
    ((EwbIceFileSlot *)sEwbIceCollisionColumn)[mVariant].file->Release();
    return 1;
}

int daObjEwbIce_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjEwbIce_c::Behavior() {
    if (mState->update != 0)
        (this->*(mState->update))();
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
    UpdateClsnPosAndRot();
    return 1;
}

int daObjEwbIce_c::InitResources() {
    BMD_File *bmd;
    KCL_File *kcl;

    switch (actorID) {
    case ACTOR_EWB_ICE_A:
        mTimer = kReportFrames;
        mVariant = EWB_ICE_VARIANT_A;
        break;
    case ACTOR_EWB_ICE_B:
        mTimer = kReportFrames;
        mSpawnIndex = sEwbIceBSpawnCount[0];
        sEwbIceBSpawnCount[0]++;
        mVariant = EWB_ICE_VARIANT_B;
        break;
    case ACTOR_EWB_ICE_C:
        mTimer = kReportFrames;
        mSpawnIndex = sEwbIceCSpawnCount[0];
        sEwbIceCSpawnCount[0]++;
        mVariant = EWB_ICE_VARIANT_C;
        break;
    }

    bmd = dExtSimpleModel_c::LoadFile(*((EwbIceFileSlot *)sEwbIceModelColumn)[mVariant].file);
    mModel.SetFile(bmd, 1, -1);
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
    UpdateClsnPosAndRot();

    {
        u8 variant = mVariant;
        kcl = dBgW_Kc::LoadFile(*((EwbIceFileSlot *)sEwbIceCollisionColumn)[variant].file);
        mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.0), mAngle.y,
                              *(((EwbIceClpsSlot *)sEwbIceClpsColumn)[variant].clps));
    }
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mMeshCollider.SetStoodOnCallback((::StoodOnCallback)&StoodOnCallback);
    mMeshCollider.Enable(this);

    mUnusedWord = 0;
    mBossID = 0;
    SetState(&sEwbIceReportState);
    return 1;
}

void daObjEwbIce_c::OnStoodOn(dActor_c *other) {
    daKing_Donketu_c *boss = static_cast<daKing_Donketu_c *>(other);
    int isBoss = other->actorID == ACTOR_KING_DONKETU;
    if (isBoss == 0)
        return;
    if (mState != &sEwbIceReportState)
        return;
    boss->mWaypointCursor = mSpawnIndex;
    if (mSpawnIndex != boss->mLandedWaypoint)
        return;
    if (mVariant != EWB_ICE_VARIANT_A)
        SetState(&sEwbIceSinkState);
    else
        SetState(&sEwbIceArenaState);
}

#pragma push
#pragma long_calls on
void daObjEwbIce_c::StoodOnCallback(dBgW *collider, daObjEwbIce_c *ice, dActor_c *other) {
    ice->OnStoodOn(other);
}
#pragma pop

daObjEwbIce_c *daObjEwbIce_c_classInit_EWB_ICE_C(void) {
    return new daObjEwbIce_c;
}

daObjEwbIce_c *daObjEwbIce_c_classInit_EWB_ICE_B(void) {
    return new daObjEwbIce_c;
}

daObjEwbIce_c *daObjEwbIce_c_classInit_EWB_ICE_A(void) {
    return new daObjEwbIce_c;
}

ModelFile gEwbIceAModelFile(ASSET_EWB_ICE_A_BMD);
ModelFile gEwbIceBModelFile(ASSET_EWB_ICE_B_BMD);
ModelFile gEwbIceCModelFile(ASSET_EWB_ICE_C_BMD);
ClsnFile gEwbIceACollisionFile(ASSET_EWB_ICE_A_KCL);
ClsnFile gEwbIceBCollisionFile(ASSET_EWB_ICE_B_KCL);
ClsnFile gEwbIceCCollisionFile(ASSET_EWB_ICE_C_KCL);

daObjEwbIce_State sEwbIceReportState = {
    &daObjEwbIce_c::StateReport_Enter,
    &daObjEwbIce_c::StateReport_Update,
};
daObjEwbIce_State sEwbIceSinkState = {
    &daObjEwbIce_c::StateSink_Enter,
    &daObjEwbIce_c::StateSink_Update,
};
daObjEwbIce_State sEwbIceArenaState = {
    &daObjEwbIce_c::StateArena_Enter,
    &daObjEwbIce_c::StateArena_Update,
};
daObjEwbIce_State sEwbIceSettledState = {
    &daObjEwbIce_c::StateSettled_Enter,
    &daObjEwbIce_c::StateSettled_Update,
};
