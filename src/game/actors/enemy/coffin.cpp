enum daObjCasket_c_AssetId { ASSET_CASKET_BMD = 0x05b4, ASSET_CASKET_KCL = 0x05b5 };

#include "game/actors/enemy/coffin.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "game/player/player_actor.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define OBJ_CASKET_ST_WAIT_INIT_STATE_TIMER_FRAMES 60
#define OBJ_CASKET_ST_STAND_UP_INIT_STATE_TIMER_FRAMES 60
#define OBJ_CASKET_ST_STAND_UP_MAIN_STATE_TIMER_FRAMES_LIMIT 30

#define OBJ_CASKET_CLSN_SCALE 0x199
#define OBJ_CASKET_KIND_PARAM_MASK 0xff
#define OBJ_CASKET_FIXED_SETTING 1
#define OBJ_CASKET_ANG_ACCEL 0xc8
#define OBJ_CASKET_FALL_ANG_SPEED 0x7d0
#define OBJ_CASKET_RISE_ANG_SPEED 0x3e8
#define OBJ_CASKET_SHAKE 0xc8

typedef void (daObjCasket_c::*StateFunc)();

struct CasketState {
    StateFunc init;
    StateFunc exec;
    const char *name;
};

extern StateFunc sWaitInitPmf;
extern StateFunc sStandUpMainPmf;
extern StateFunc sStandUpInitPmf;
extern StateFunc sWaitMainPmf;
extern char sCasketWaitName[];
extern char sCasketStandUpName[];
extern CasketState sCasketStates[];

enum daObjCasket_c_State {
    CASKET_STATE_WAIT = 0,
    CASKET_STATE_STAND_UP = 1,
};
extern ModelFile gCasketModelFile;
extern ClsnFile gCasketCollisionFile;
extern CLPS_Block sCasketClpsBlock;

daObjCasket_c *daObjCasket_c_classInit() {
    return new daObjCasket_c();
}

int daObjCasket_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gCasketModelFile), 1, -1);
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);

    Vector3 localOffset;
    Vector3 worldOffset;
    localOffset.x = 0;
    localOffset.y = 0;
    localOffset.z = FX32_CONST(200);
    worldOffset.x = 0;
    worldOffset.y = 0;
    worldOffset.z = 0;
    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    MTX_MultVec43(&localOffset, &gScratchMtx, &worldOffset);
    Vector3 newPos;
    Vec3_Add(&newPos, &mPos, &worldOffset);
    mPos.x = newPos.x;
    mPos.y = newPos.y;
    mPos.z = newPos.z;

    UpdateModelTransform();
    UpdateClsnPosAndRot();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(gCasketCollisionFile), mClsnMat, OBJ_CASKET_CLSN_SCALE, mAngle.y,
                          sCasketClpsBlock);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    return 1;
}

int daObjCasket_c::Behavior() {
    if ((param1 & OBJ_CASKET_KIND_PARAM_MASK) == OBJ_CASKET_FIXED_SETTING) {
        UpdateModelTransform();
        if (IsClsnInRange(0, 0))
            UpdateClsnPosAndRot();
        return 1;
    }

    mBehaviorTimer++;
    RunState();
    UpdateModelTransform();
    if (IsClsnInRange(0, 0))
        UpdateClsnPosAndRot();
    return 1;
}

int daObjCasket_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjCasket_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();

    gCasketModelFile.Release();
    gCasketCollisionFile.Release();
    return 1;
}

void daObjCasket_c::RunState() {
    (this->*sCasketStates[mState].exec)();
}

void daObjCasket_c::SetState(int state) {
    mState = state;
    (this->*sCasketStates[mState].init)();
}

void daObjCasket_c::St_Wait_Init() {
    mAngleStep = 0;
    mStateTimer = OBJ_CASKET_ST_WAIT_INIT_STATE_TIMER_FRAMES;
}

void daObjCasket_c::St_Wait_Main() {
    Vector3 landLocal, landWorld;
    Vector3 playerPos;
    Vector3 reachLocal, reachWorld;
    Vector3 quakePos;
    Vector3 dustPos;

    if (mAngle.x != 0) {
        ApproachLinear(mAngleStep, -OBJ_CASKET_FALL_ANG_SPEED, OBJ_CASKET_ANG_ACCEL);
        if (ApproachLinear(mAngle.x, 0, -mAngleStep) == 0)
            return;
        quakePos.x = mPos.x;
        quakePos.y = mPos.y;
        quakePos.z = mPos.z;
        Earthquake(quakePos, FX32_CONST(1500));

        landLocal.x = 0;
        landLocal.y = 0;
        landLocal.z = -FX32_CONST(200);
        landWorld.x = 0;
        landWorld.y = 0;
        landWorld.z = 0;
        Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
        MTX_MultVec43(&landLocal, &gScratchMtx, &landWorld);
        VEC_Add(&landWorld, &mPos, &landWorld);
        dustPos.x = landWorld.x;
        dustPos.y = landWorld.y;
        dustPos.z = landWorld.z;
        LandingDustAt(dustPos, true);
        Sound::PlayBank3(NCS_SE_SCT_COFFIN_FALL, mCamSpacePos);
    } else {
        Vector3 *playerPosPtr;
        daPly_c *closest = ClosestPlayer();
        if (closest == 0)
            return;
        playerPosPtr = &closest->mPos;
        playerPos.x = playerPosPtr->x;
        playerPos.y = playerPosPtr->y;
        playerPos.z = playerPosPtr->z;
        reachLocal.x = 0;
        reachLocal.y = FX32_CONST(100);
        reachLocal.z = -FX32_CONST(200);
        reachWorld.x = 0;
        reachWorld.y = 0;
        reachWorld.z = 0;
        Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
        MTX_MultVec43(&reachLocal, &gScratchMtx, &reachWorld);
        VEC_Add(&reachWorld, &mPos, &reachWorld);
        if (Vec3_HorzDist(&reachWorld, &playerPos) >= FX32_CONST(300))
            return;
        if (DecIfAbove0_Short(&mStateTimer) != 0)
            return;
        SetState(CASKET_STATE_STAND_UP);
    }
}

void daObjCasket_c::St_StandUp_Init() {
    mAngleStep = 0;
    mStateTimer = OBJ_CASKET_ST_STAND_UP_INIT_STATE_TIMER_FRAMES;
    Sound::PlayBank3(NCS_SE_SCT_COFFIN_UP, mCamSpacePos);
}

void daObjCasket_c::St_StandUp_Main() {
    if (mAngle.x != DEG(90)) {
        ApproachLinear(mAngleStep, OBJ_CASKET_RISE_ANG_SPEED, OBJ_CASKET_ANG_ACCEL);
        ApproachLinear(mAngle.x, DEG(90), mAngleStep);
        return;
    }
    DecIfAbove0_Short(&mStateTimer);
    if (mStateTimer == 0) {
        SetState(CASKET_STATE_WAIT);
        mAngle.z = 0;
        return;
    }
    if (mStateTimer > OBJ_CASKET_ST_STAND_UP_MAIN_STATE_TIMER_FRAMES_LIMIT)
        return;
    if (mBehaviorTimer % 4 == 0)
        Sound::PlayBank3(NCS_SE_SCT_COFFIN_DOWN, mCamSpacePos);
    mAngle.z = (mBehaviorTimer & 1) * (OBJ_CASKET_SHAKE * 2) - OBJ_CASKET_SHAKE;
}

void daObjCasket_c::UpdateModelTransform() {
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

ModelFile gCasketModelFile(ASSET_CASKET_BMD);
ClsnFile gCasketCollisionFile(ASSET_CASKET_KCL);

char sCasketWaitName[8] = "WAIT";
char sCasketStandUpName[8] = "STANDUP";

CasketState sCasketStates[] = {
    {sWaitInitPmf, sWaitMainPmf, sCasketWaitName},
    {sStandUpInitPmf, sStandUpMainPmf, sCasketStandUpName},
};
