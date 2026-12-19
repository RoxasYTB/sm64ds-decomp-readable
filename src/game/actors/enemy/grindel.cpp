enum daDkk_c_AssetId { ASSET_DONKAKU_BMD = 0x02dc, ASSET_DONKAKU_KCL = 0x02dd };

#include "engine/collision/surface_params.h"
#include "game/actors/enemy/grindel.h"
#include "game/game_common.h"
#include "game/game_decls.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "audio/sound_ids.h"

#define DKK_LAND_WAIT 60
#define DKK_LANDS_BEFORE_TURN 4
#define DKK_TURN_STEP 0x400
#define DKK_TURN_WAIT 40

#define STATE_RISE 0
#define STATE_HOVER 1
#define STATE_SLAM 2
#define STATE_REST 3
#define STATE_RECOVER 4
#define STATE_FALL 5
#define STATE_LAND_PAUSE 6
#define STATE_TURN 7

extern DsnBaseFileTable sDonkakuFileTable;

daDkk_c *daDkk_c_classInit() {
    return new daDkk_c();
}

int daDkk_c::InitResources() {
    mFileTable = &sDonkakuFileTable;
    int r = Init();
    if (param1 & 1) {
        mState = STATE_LAND_PAUSE;
    } else {
        mState = STATE_RISE;
        dBgCh_Lin ray;
        Vector3 va;
        Vector3 vb;
        int x = mPos.x;
        vb.x = x;
        int y = mPos.y;
        vb.y = y;
        int z = mPos.z;
        va.x = x;
        vb.z = z;
        va.y = y;
        va.z = z;
        vb.y = y + FX32_CONST(2000);
        ray.SetObjAndLine(va, vb, this);
        if (ray.DetectClsn()) {
            Vector3 p1 = ray.GetClsnPos();
            Vector3 p2 = ray.GetClsnPos();
            mRiseY = p2.y - FX32_CONST(400);
        }
    }
    return r;
}

int daDkk_c::Behavior() {
    switch (mState) {
    case STATE_RISE:
        StateRise();
        break;
    case STATE_HOVER:
        StateHover();
        break;
    case STATE_SLAM:
        StateSlam();
        break;
    case STATE_REST:
        StateRest();
        break;
    case STATE_RECOVER:
        StateRecover();
        break;
    case STATE_FALL:
        StateFall();
        break;
    case STATE_LAND_PAUSE:
        StateLandPause();
        break;
    case STATE_TURN:
        StateTurn();
        break;
    }
    UpdateModelPosAndRotY();
    UpdateDropShadow();
    if (IsClsnInRange(0, 0) != 0 || WakeNearYoshiEgg() != 0) {
        UpdateClsnPosAndRot();
    }
    return 1;
}

void daDkk_c::StateFall() {
    Vector3 v[2];
    UpdatePos(0);
    if (mSpeed.y >= 0)
        mVertAccel = -FX32_CONST(4);
    else
        mVertAccel = -FX32_CONST(8);
    if (mPos.y > mGroundY)
        return;
    mPos.y = mGroundY;
    v[1].x = mPos.x;
    v[1].y = mPos.y;
    v[1].z = mPos.z;
    Earthquake(v[1], FX32_CONST(2000));
    mTimer = DKK_LAND_WAIT;
    mLandCount++;
    mState = STATE_LAND_PAUSE;
    v[0].x = mPos.x;
    v[0].y = mPos.y;
    v[0].z = mPos.z;
    v[0].y = v[0].y + FX32_CONST(60);
    Particle::System::NewSimple(kPtclGrindelLanding, v[0].x, v[0].y, v[0].z);
    PlayBank3SoundAt(NCS_SE_SCT_DSN_FALL, &mCamSpacePos);
}

void daDkk_c::StateLandPause() {
    mTimer--;
    if (mTimer != 0)
        return;
    if (mLandCount != DKK_LANDS_BEFORE_TURN) {
        mState = STATE_FALL;
        mSpeed.y = FX32_CONST(60);
        PlayBank3SoundAt(NCS_SE_SCT_ENEMY_JUMP, &mCamSpacePos);
        return;
    }
    mState = STATE_TURN;
    mTurnTargetAngle = (mAngle.y + DEG(180));
}

int daDkk_c::StateTurn() {
    int arrived = ApproachLinear(mAngle.y, mTurnTargetAngle, DKK_TURN_STEP);
    if (arrived == 0)
        return arrived;
    mPrevAngle.y = mAngle.y;
    mState = STATE_LAND_PAUSE;
    mLandCount = 0;
    mTimer = DKK_TURN_WAIT;
    return 0x28;
}

int daDkk_c::OnAimedAtWithEgg() {
    return FX32_CONST(206);
}

ModelFile gDonkakuModelFile(ASSET_DONKAKU_BMD);
ClsnFile gDonkakuCollisionFile(ASSET_DONKAKU_KCL);

extern CLPS_Block sDkkClps;

DsnBaseFileTable sDonkakuFileTable = {
    &gDonkakuModelFile, &gDonkakuCollisionFile, &sDkkClps, 0, 0x1a0000, 0x170000,
};
