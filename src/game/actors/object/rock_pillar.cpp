enum daObjKi_Hasira_c_AssetId { ASSET_KI_HASIRA_BMD = 0x063d, ASSET_KI_HASIRA_KCL = 0x063e };

#include "game/actors/object/rock_pillar.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "game/camera/camera.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/particle/particle_engine.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define OBJ_KI_HASIRA_BEHAVIOR_TURN_TIMER_FRAMES 10

#define OBJ_KI_HASIRA_CLSN_SCALE 0x199

#define OBJ_KI_HASIRA_FALL_ACCEL_STEP 4
#define OBJ_KI_HASIRA_CRASH_ANGLE 0x3900
#define OBJ_KI_HASIRA_CRASH_REACH FX32_CONST(900)
#define OBJ_KI_HASIRA_CRASH_PTCL 0x107
#define MFLAG_OFF_SCREEN 0x8

#define ACTOR_KI_HASIRA_DAI 59

#define STATE_WAIT_PLAYER 0
#define STATE_TURN 1
#define STATE_TOPPLE 2

extern ModelFile RockPillar_ModelFile;
extern ClsnFile RockPillar_ClsnFile;

extern struct CLPS_Block sObjKiHasiraClps;

extern "C" {
extern dCamera_c *gCamera;
}

daObjKi_Hasira_c *daObjKi_Hasira_c_classInit() {
    return new daObjKi_Hasira_c();
}

s32 daObjKi_Hasira_c::InitResources() {
    BMD_File *f = dExtSimpleModel_c::LoadFile(RockPillar_ModelFile);
    mModel.SetFile(f, 1, -1);
    UpdateModelMatrix();
    UpdateClsnPosAndRot();

    KCL_File *k = dBgW_Kc::LoadFile(RockPillar_ClsnFile);
    mMeshCollider.SetFile(k, mClsnMat, OBJ_KI_HASIRA_CLSN_SCALE, mAngle.y, sObjKiHasiraClps);

    Spawn(ACTOR_KI_HASIRA_DAI, 0, mPos, 0, mAreaId, -1);
    return 1;
}

s32 daObjKi_Hasira_c::Behavior() {
    Vector3 targetPos;
    Vector3 crashPos;
    Vector3 dustPos;

    int offScreen = (mFlags & MFLAG_OFF_SCREEN) != 0;
    if (offScreen)
        return 1;

    daPly_c *target = mTarget;
    if (target != 0) {
        const Vector3 &p = target->mPos;
        targetPos = p;
    }

    switch (mState) {
    case STATE_WAIT_PLAYER:
        mTarget = ClosestPlayer();
        if (mTarget != 0) {
            if (Vec3_Dist(&mPos, &targetPos) < FX32_CONST(1300)) {
                mState++;
                mTurnTimer = OBJ_KI_HASIRA_BEHAVIOR_TURN_TIMER_FRAMES;
                Sound::PlayBank3(NCS_SE_SCT_PILLAR_MOVE, mCamSpacePos);
            }
        }
        break;

    case STATE_TURN:
        if (mTarget != 0) {
            s16 angle = Vec3_HorzAngle(&mPos, &targetPos);
            ApproachLinear(mAngle.y, angle, DEG(5.625));
            if (DecIfAbove0_Byte(&mTurnTimer) == 0)
                mState++;
        }
        break;

    case STATE_TOPPLE: {
        mFallAccel += OBJ_KI_HASIRA_FALL_ACCEL_STEP;
        mFallSpeed += mFallAccel;
        mAngle.x += mFallSpeed;

        if (mAngle.x > OBJ_KI_HASIRA_CRASH_ANGLE) {
            crashPos = mPos;
            crashPos.x += FX_MUL(FX_SinIdx((u16)mAngle.y >> 4), OBJ_KI_HASIRA_CRASH_REACH);
            crashPos.z += FX_MUL(FX_CosIdx((u16)mAngle.y >> 4), OBJ_KI_HASIRA_CRASH_REACH);
            crashPos.y += FX32_CONST(150);
            Particle::System::NewSimple(OBJ_KI_HASIRA_CRASH_PTCL, crashPos.x, crashPos.y, crashPos.z);
            dustPos = crashPos;
            LandingDustAt(dustPos, true);
            gCamera->ShakeFromPoint(&mPos, FX32_CONST(1500));
            Sound::PlayBank3(NCS_SE_SCT_BLOCK_BURST, mCamSpacePos);
            MarkForDestruction();
        }
        break;
    }
    }

    UpdateModelMatrix();
    if (IsClsnInRange(0, 0) != 0)
        UpdateClsnPosAndRot();
    return 1;
}

s32 daObjKi_Hasira_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjKi_Hasira_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();

    RockPillar_ModelFile.Release();
    RockPillar_ClsnFile.Release();
    return 1;
}

void daObjKi_Hasira_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

ModelFile RockPillar_ModelFile(ASSET_KI_HASIRA_BMD);
ClsnFile RockPillar_ClsnFile(ASSET_KI_HASIRA_KCL);
