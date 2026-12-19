//cpp
/**
 * Whomp's Fortress sliding bars (`dossunbar`). One class, two
 * spawn profiles (BK_DOSSUNBAR_L / BK_DOSSUNBAR_S). A seven-state
 * cycle slides the mesh out from home and back.
 *
 * daObjBk_Dossunbar_c_classInit_BK_DOSSUNBAR_L / _S are reconstructed
 * (RTTI daObjBk_Dossunbar_c, those registry ids). Retail does not
 * store those spellings.
 *
 * Notes:
 * - The seven states are Enter/Execute member pairs. The unowned PMF
 *   descriptor records in ov015 .data point at them; the two dispatch
 *   tables and their compiler-generated initializer are owned by this TU.
 *   State order: 0 WaitOut, 1 EaseToMid, 2 WaitMid, 3 EaseHome (small bar)
 *   or 4 CoastHome (big bar), 5 WaitHome, 6 TravelOut.
 * - mSpeed.x is dActor_c's X speed (velocity at 0xa4/a8/ac),
 *   not a field of this class.
 * - Resource table is two { model, KCL, CLPS } rows, one six-pointer
 *   array at sBkDossunbarFiles. A typed ResourceDescriptor[2] size-DIFF Init
 *   and changes reloc destinations.
 *   sinit file IDs 0x58b / 0x58c / 0x58d / 0x58e. The registry profiles
 *   g_profile_BK_DOSSUNBAR_L / _S remain outside the owned ranges.
 * - dBgW_Kc::SetDepthByDir / SetDepthDir are the mesh collider's ITCM
 *   depth policy (flag +0x35 / vec at +0x38). dBgW::SetBeforeClsnCallback stores the BeforeClsn
 *   callback; dBgW_Kc::SetDepthDirMinDot and the ApproachAsymptotic /
 *   ApproachAsymptoticMinStep names
 *   belong with those callees.
 */

#include "daObjBk_Dossunbar_c.h"
#include "Sound.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "dBgW.h"
#include "Particle__System.h"
#include "ParticleIds.h"

#include "ResourceDescriptor.h"
#include "sound_data.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_BK_DOSSUNBAR_ENTER_WAIT_OUT_STATE_TIMER_FRAMES 20
#define OBJ_BK_DOSSUNBAR_FILES_STRIDE 0xc /* bytes between one variant's entries in sBkDossunbarFiles */
#define OBJ_BK_DOSSUNBAR_EASE_DIV 0x800 /* ApproachAsymptotic divisor of the ease toward the middle */
#define OBJ_BK_DOSSUNBAR_ENTER_EASE_TO_MID_STATE_TIMER_FRAMES 10
#define OBJ_BK_DOSSUNBAR_ENTER_WAIT_MID_STATE_TIMER_FRAMES 5
#define OBJ_BK_DOSSUNBAR_ENTER_EASE_HOME_STATE_TIMER_FRAMES 24
#define OBJ_BK_DOSSUNBAR_ENTER_WAIT_HOME_STATE_TIMER_FRAMES 10

typedef void (daObjBk_Dossunbar_c::*PMF)();
struct StateEntry {
    PMF handler;
};

enum { kMovingBarBigActorId = 0x35 };

static inline int IsBigBar(dActor_c *actor) {
    return actor->actorID == kMovingBarBigActorId;
}

extern StateEntry sBkDossunbarExecuteStates[7];
extern StateEntry sBkDossunbarEnterStates[7];

/* mState: the row of sBkDossunbarEnterStates and sBkDossunbarExecuteStates. */
enum daObjBk_Dossunbar_c_State {
    DOSSUNBAR_STATE_WAIT_OUT = 0,
    DOSSUNBAR_STATE_EASE_TO_MID = 1,
    DOSSUNBAR_STATE_WAIT_MID = 2,
    DOSSUNBAR_STATE_EASE_HOME = 3,
    DOSSUNBAR_STATE_COAST_HOME = 4,
    DOSSUNBAR_STATE_WAIT_HOME = 5,
    DOSSUNBAR_STATE_TRAVEL_OUT = 6,
};
extern StateEntry sBkDossunbarExecuteWaitOutPmf;
extern StateEntry sBkDossunbarExecuteEaseToMidPmf;
extern StateEntry sBkDossunbarExecuteWaitMidPmf;
extern StateEntry sBkDossunbarExecuteEaseHomePmf;
extern StateEntry sBkDossunbarExecuteCoastHomePmf;
extern StateEntry sBkDossunbarExecuteWaitHomePmf;
extern StateEntry sBkDossunbarExecuteTravelOutPmf;
extern StateEntry sBkDossunbarEnterWaitOutPmf;
extern StateEntry sBkDossunbarEnterEaseToMidPmf;
extern StateEntry sBkDossunbarEnterWaitMidPmf;
extern StateEntry sBkDossunbarEnterEaseHomePmf;
extern StateEntry sBkDossunbarEnterCoastHomePmf;
extern StateEntry sBkDossunbarEnterWaitHomePmf;
extern StateEntry sBkDossunbarEnterTravelOutPmf;

/* Six pointers, two rows of {model, KCL, CLPS}. */
extern SharedFilePtr *sBkDossunbarFiles[6];

/* local extern: arm9 math and MeshCollider helpers with no shared header. */
extern "C" {
void ApproachAsymptotic(int *p, int target, int scale, int max);
int ApproachAsymptoticMinStep(int *p, int target, int scale, int max, int extra);
}

daObjBk_Dossunbar_c *daObjBk_Dossunbar_c_classInit_BK_DOSSUNBAR_S() {
    return new daObjBk_Dossunbar_c();
}

daObjBk_Dossunbar_c *daObjBk_Dossunbar_c_classInit_BK_DOSSUNBAR_L() {
    return new daObjBk_Dossunbar_c();
}

s32 daObjBk_Dossunbar_c::InitResources() {
    /* The ROM materialises the 0/1 test before choosing the store. */
    if (IsBigBar(this))
        mVariant = 1;
    else
        mVariant = 0;

    int j0 = mVariant * OBJ_BK_DOSSUNBAR_FILES_STRIDE;
    void *modelFile =
        dExtSimpleModel_c::LoadFile(**(SharedFilePtr **)((char *)&sBkDossunbarFiles + j0));
    mModel.SetFile((BMD_File *)modelFile, 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    int j = mVariant * OBJ_BK_DOSSUNBAR_FILES_STRIDE;
    KCL_File *kclFile =
        dBgW_Kc::LoadFile(**(SharedFilePtr **)((char *)&sBkDossunbarFiles[1] + j));
    (&mMeshCollider)
        ->dBgW_KcMbg::SetFile((kclFile), *(&mClsnMat), FX32_CONST(1.0), mAngle.y,
                              *(CLPS_Block *)(*(void **)((char *)&sBkDossunbarFiles[2] + j)));
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithVelocity);

    Vector3 depthDir;
    depthDir.x = FX32_ONE;
    depthDir.y = 0;
    depthDir.z = 0;
    mMeshCollider.SetDepthByDir();
    mMeshCollider.SetDepthDir(&depthDir);
    mMeshCollider.SetDepthDirMinDot(FX32_CONST(0.8));

    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    ChangeState(DOSSUNBAR_STATE_WAIT_HOME);
    return 1;
}

s32 daObjBk_Dossunbar_c::Behavior() {
    (this->*(sBkDossunbarExecuteStates[mState].handler))();
    UpdateModelPosAndRotY();
    if (IsClsnInRange(0, 0))
        UpdateClsnPosAndRot();
    return 1;
}

s32 daObjBk_Dossunbar_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjBk_Dossunbar_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    (*(SharedFilePtr **)((char *)&sBkDossunbarFiles + mVariant * OBJ_BK_DOSSUNBAR_FILES_STRIDE))->Release();
    (*(SharedFilePtr **)((char *)&sBkDossunbarFiles[1] + mVariant * OBJ_BK_DOSSUNBAR_FILES_STRIDE))->Release();
    return 1;
}

/* Install mState and run that state's enter function. */
void daObjBk_Dossunbar_c::ChangeState(int idx) {
    (this->*(sBkDossunbarEnterStates[idx].handler))();
    mState = idx;
}

/* State 0 enter: wait at the out position. */
void daObjBk_Dossunbar_c::EnterWaitOut() {
    mStateTimer = OBJ_BK_DOSSUNBAR_ENTER_WAIT_OUT_STATE_TIMER_FRAMES;
}

/* State 0 body. */
void daObjBk_Dossunbar_c::ExecuteWaitOut() {
    mStateTimer -= 1;
    if (mStateTimer > 0)
        return;
    ChangeState(DOSSUNBAR_STATE_EASE_TO_MID);
}

/* State 1 enter. */
void daObjBk_Dossunbar_c::EnterEaseToMid() {
    mStateTimer = OBJ_BK_DOSSUNBAR_ENTER_EASE_TO_MID_STATE_TIMER_FRAMES;
    Sound::PlayBank3(NCS_SE_SCT_OSHIDASHI, mCamSpacePos);
}

/* State 1 body: ease X towards home minus 0x168000, then wait-mid. */
void daObjBk_Dossunbar_c::ExecuteEaseToMid() {
    ApproachAsymptotic(&mPos.x, mHomePos.x - FX32_CONST(360), OBJ_BK_DOSSUNBAR_EASE_DIV, FX32_CONST(70));
    mStateTimer -= 1;
    if (mStateTimer > 0)
        return;
    mPos.x = mHomePos.x - FX32_CONST(360);
    ChangeState(DOSSUNBAR_STATE_WAIT_MID);
}

/* State 2 enter. */
void daObjBk_Dossunbar_c::EnterWaitMid() {
    mStateTimer = OBJ_BK_DOSSUNBAR_ENTER_WAIT_MID_STATE_TIMER_FRAMES;
}

/* State 2 body: small bar -> return-ease, large bar -> return-coast. */
void daObjBk_Dossunbar_c::ExecuteWaitMid() {
    mStateTimer -= 1;
    if (mStateTimer > 0)
        return;
    if (mVariant == 0)
        ChangeState(DOSSUNBAR_STATE_EASE_HOME);
    else
        ChangeState(DOSSUNBAR_STATE_COAST_HOME);
}

/* State 3 enter. */
void daObjBk_Dossunbar_c::EnterEaseHome() {
    mStateTimer = OBJ_BK_DOSSUNBAR_ENTER_EASE_HOME_STATE_TIMER_FRAMES;
    Sound::PlayBank3(NCS_SE_SCT_OSHIDASHI, mCamSpacePos);
}

/* State 3 body: ease X back to home, then wait-home. */
void daObjBk_Dossunbar_c::ExecuteEaseHome() {
    ApproachAsymptoticMinStep(&mPos.x, mHomePos.x, FX32_CONST(0.5), FX32_CONST(180), FX32_CONST(40));
    mStateTimer -= 1;
    if (mStateTimer > 0)
        return;
    mPos.x = mHomePos.x;
    ChangeState(DOSSUNBAR_STATE_WAIT_HOME);
}

/* State 4 enter: X speed rather than a timer. mSpeed.x is dActor_c's
   velocity X (with mSpeed.y / mSpeed.z). */
void daObjBk_Dossunbar_c::EnterCoastHome() {
    mSpeed.x = FX32_CONST(15);
    Sound::PlayBank3(NCS_SE_SCT_OSHIDASHI, mCamSpacePos);
}

/* State 4 body: coast until X reaches home, then wait-home. */
void daObjBk_Dossunbar_c::ExecuteCoastHome() {
    UpdatePosWithOnlySpeed(0);
    if (mPos.x < mHomePos.x)
        return;
    mPos.x = mHomePos.x;
    ChangeState(DOSSUNBAR_STATE_WAIT_HOME);
}

/* State 5 enter -- InitResources starts the cycle here. */
void daObjBk_Dossunbar_c::EnterWaitHome() {
    mStateTimer = OBJ_BK_DOSSUNBAR_ENTER_WAIT_HOME_STATE_TIMER_FRAMES;
}

/* State 5 body. */
void daObjBk_Dossunbar_c::ExecuteWaitHome() {
    mStateTimer -= 1;
    if (mStateTimer > 0)
        return;
    ChangeState(DOSSUNBAR_STATE_TRAVEL_OUT);
}

/* State 6 enter: X speed toward the out position. */
void daObjBk_Dossunbar_c::EnterTravelOut() {
    mSpeed.x = -FX32_CONST(20);
    Sound::PlayBank3(NCS_SE_SCT_OSHIDASHI, mCamSpacePos);
}

/* State 6 body: travel until X is 0x1ea000 below home, then wait-out. */
void daObjBk_Dossunbar_c::ExecuteTravelOut() {
    UpdatePosWithOnlySpeed(0);
    int v = mHomePos.x - FX32_CONST(490);
    if (mPos.x > v)
        return;
    mPos.x = v;
    ChangeState(DOSSUNBAR_STATE_WAIT_OUT);
}

void daObjBk_Dossunbar_c::OnHitByMegaChar(daPly_c &player) {
    player.IncMegaKillCount();
    Kill();
}

void daObjBk_Dossunbar_c::Kill() {
    Vector3 pos;
    Vector3 dustPos;
    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    pos.y += FX32_CONST(200);
    Particle::System::NewSimple(kPtclDossunbarBreak, pos.x, pos.y, pos.z);
    dustPos.x = pos.x;
    dustPos.y = pos.y;
    dustPos.z = pos.z;
    PoofDustAt(dustPos);
    Sound::PlayBank3(NCS_SE_SCT_BLOCK_BURST, mCamSpacePos);
    MarkForDestruction();
}

/* Preserve the small/model, small/collision, large/model, large/collision
 * construction order before initializing the two dispatch tables. */
/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjBk_Dossunbar_c_AssetId {
    ASSET_BK_DOSSUNBAR_L_BMD = 0x058b,
    ASSET_BK_DOSSUNBAR_L_KCL = 0x058c,
    ASSET_BK_DOSSUNBAR_S_BMD = 0x058d,
    ASSET_BK_DOSSUNBAR_S_KCL = 0x058e
};

ModelFile gBkDossunbarSModelFile(ASSET_BK_DOSSUNBAR_S_BMD);
ClsnFile gBkDossunbarSCollisionFile(ASSET_BK_DOSSUNBAR_S_KCL);
ModelFile gBkDossunbarLModelFile(ASSET_BK_DOSSUNBAR_L_BMD);
ClsnFile gBkDossunbarLCollisionFile(ASSET_BK_DOSSUNBAR_L_KCL);
extern struct CLPS_Block sObjBkDossunbarClps0;
extern struct CLPS_Block sObjBkDossunbarClps1;

SharedFilePtr *sBkDossunbarFiles[6] = {
    &gBkDossunbarSModelFile, &gBkDossunbarSCollisionFile, (SharedFilePtr *)&sObjBkDossunbarClps0,
    &gBkDossunbarLModelFile, &gBkDossunbarLCollisionFile, (SharedFilePtr *)&sObjBkDossunbarClps1,
};

StateEntry sBkDossunbarEnterStates[7] = {
    sBkDossunbarEnterWaitOutPmf, sBkDossunbarEnterEaseToMidPmf, sBkDossunbarEnterWaitMidPmf, sBkDossunbarEnterEaseHomePmf,
    sBkDossunbarEnterCoastHomePmf, sBkDossunbarEnterWaitHomePmf, sBkDossunbarEnterTravelOutPmf,
};
StateEntry sBkDossunbarExecuteStates[7] = {
    sBkDossunbarExecuteWaitOutPmf, sBkDossunbarExecuteEaseToMidPmf, sBkDossunbarExecuteWaitMidPmf, sBkDossunbarExecuteEaseHomePmf,
    sBkDossunbarExecuteCoastHomePmf, sBkDossunbarExecuteWaitHomePmf, sBkDossunbarExecuteTravelOutPmf,
};
