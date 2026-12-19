//cpp
/* daObjCasket_c -- CASKET, a dBgActor_c in ov071,
 * (14 functions). Lies flat until a player comes near, swings up on end,
 * swings back down. Behavior runs one of two states out of the table at
 * sCasketStates (filled by __sinit_ov071_02122a64):
 *   0 "WAIT"     init St_Wait_Init     exec St_Wait_Main
 *   1 "STANDUP"  init St_StandUp_Init  exec St_StandUp_Main
 *
 * The tree called the class Coffin until then.
 * Key function InitResources (inline empty dtor in daObjCasket_c.h); this TU
 * emits _ZTV/_ZTI/_ZTS13daObjCasket_c.
 * Source order is reverse ROM order (2004/b56 emits .text back to front).
 *
 * Notes (each measured with mwccarm 2004/b56):
 * - InitResources installs the before-collision callback through
 *   dBgW::SetBeforeClsnCallback, the out-of-line store into dBgW::beforeClsnCallback
 *   (+0x18). Assigning the member directly sizes InitResources 0x110
 *   against the ROM's 0x114, so the call stays.
 * - St_Wait_Main reads the closest player's position through the pointer
 *   &closest->mPos; copying mPos.x..mPos.z by name is one instruction short.
 * - sCasketStates, gCasketModelFile and gCasketCollisionFile are
 *   defined at the end of this file so their dynamic init stays out of
 *   .text.
 * - Vec3_Add, VEC_Add, Vec3_HorzDist and DecIfAbove0_Short stay local
 *   externs; no shared header declares them.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjCasket_c_AssetId { ASSET_CASKET_BMD = 0x05b4, ASSET_CASKET_KCL = 0x05b5 };

#include "daObjCasket_c.h"
#include "SharedFilePtr.h"
#include "Sound.h"
#include "daPly_c.h"
#include "math/Approach.h"
#include "math/MtxStack.h"
#include "math/CalcLib.h"
#include "sound_data.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_CASKET_ST_WAIT_INIT_STATE_TIMER_FRAMES 60
#define OBJ_CASKET_ST_STAND_UP_INIT_STATE_TIMER_FRAMES 60
#define OBJ_CASKET_ST_STAND_UP_MAIN_STATE_TIMER_FRAMES_LIMIT 30

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define OBJ_CASKET_CLSN_SCALE 0x199
#define OBJ_CASKET_KIND_PARAM_MASK 0xff /* param1 low byte: the setting */
#define OBJ_CASKET_FIXED_SETTING 1 /* low byte of param1 of a casket that never moves */
#define OBJ_CASKET_ANG_ACCEL 0xc8 /* ApproachLinear step of mAngleStep per frame, angle units */
#define OBJ_CASKET_FALL_ANG_SPEED 0x7d0 /* mAngleStep target (negated) while it falls back down */
#define OBJ_CASKET_RISE_ANG_SPEED 0x3e8 /* mAngleStep target while it stands up */
#define OBJ_CASKET_SHAKE 0xc8 /* mAngle.z swings between minus and plus this while it rattles */

typedef void (daObjCasket_c::*StateFunc)();

struct CasketState {
    StateFunc init;
    StateFunc exec;
    const char *name;
};

/* Pointer-to-member descriptors the initializer copies into the state
 * table, and the state names (all ROM .data, owned by no TU). */
extern StateFunc sWaitInitPmf;
extern StateFunc sStandUpMainPmf;
extern StateFunc sStandUpInitPmf;
extern StateFunc sWaitMainPmf;
extern char sCasketWaitName[];
extern char sCasketStandUpName[];
/* The state table, indexed by mState. Defined at the end of this file. */
extern CasketState sCasketStates[];

/* mState: the row of sCasketStates. */
enum daObjCasket_c_State {
    CASKET_STATE_WAIT = 0,
    CASKET_STATE_STAND_UP = 1,
};
/* The casket's model and collision files. Defined at the end of this file. */
extern ModelFile gCasketModelFile;
extern ClsnFile gCasketCollisionFile;
/* The CLPS block handed to dBgW_KcMbg::SetFile. */
extern CLPS_Block sCasketClpsBlock;

/* Reconstructed source-style name: SM64DS proves daObjCasket_c through RTTI,
 * allocation size, vtable identity, and the CASKET registry profile; later EAD
 * lineage supplies classInit. Exact original spelling is not preserved.
 * Historical alias: Coffin_Spawn. */
daObjCasket_c *daObjCasket_c_classInit() {
    return new daObjCasket_c();
}

int daObjCasket_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gCasketModelFile), 1, -1);
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);

    /* Moves the actor 200 units along its facing from where it was placed.
       St_Wait_Main measures from, and lands its dust at, the point 200 units
       back along the facing. */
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
    /* Setting 1 is a casket that never moves. */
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

/* Runs the current state's exec function. */
void daObjCasket_c::RunState() {
    (this->*sCasketStates[mState].exec)();
}

/* Enters a state and runs its init function. */
void daObjCasket_c::SetState(int state) {
    mState = state;
    (this->*sCasketStates[mState].init)();
}

/* State 0 init, WAIT. */
void daObjCasket_c::St_Wait_Init() {
    mAngleStep = 0;
    mStateTimer = OBJ_CASKET_ST_WAIT_INIT_STATE_TIMER_FRAMES;
}

/* State 0 exec, WAIT. While mAngle.x is not 0, swing back down, gathering
 * speed toward -0x7d0 a frame; on reaching 0, call dActor_c::Earthquake at the
 * actor's position, spawn dust at the point 200 units back along the facing and
 * play sound 0x5a. Once flat, go to STANDUP when a player is within 300 units
 * (horizontally) of that same point and the wait timer has run out. */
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
        /* Through a pointer: copied straight off the player, it is one instruction short. */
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

/* State 1 init, STANDUP. */
void daObjCasket_c::St_StandUp_Init() {
    mAngleStep = 0;
    mStateTimer = OBJ_CASKET_ST_STAND_UP_INIT_STATE_TIMER_FRAMES;
    Sound::PlayBank3(NCS_SE_SCT_COFFIN_UP, mCamSpacePos);
}

/* State 1 exec, STANDUP. Swing mAngle.x up to 0x4000, gathering speed toward
 * 0x3e8 a frame. Then the timer counts down from 60: while it is 30 or less,
 * mAngle.z alternates between -0xc8 and 0xc8 each frame and sound 0x59 plays
 * every fourth frame. At zero, go back to WAIT and level mAngle.z. */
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

/* Puts the model where the actor is. */
void daObjCasket_c::UpdateModelTransform() {
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

/* Definition order is the retail initializer's construction order: the
 * model handle, then the collision handle, then the state table whose
 * pointer-to-member slots copy the ROM descriptors. */
ModelFile gCasketModelFile(ASSET_CASKET_BMD);
ClsnFile gCasketCollisionFile(ASSET_CASKET_KCL);

/* The state names the table points at. */
char sCasketWaitName[8] = "WAIT";
char sCasketStandUpName[8] = "STANDUP";

CasketState sCasketStates[] = {
    {sWaitInitPmf, sWaitMainPmf, sCasketWaitName},
    {sStandUpInitPmf, sStandUpMainPmf, sCasketStandUpName},
};
