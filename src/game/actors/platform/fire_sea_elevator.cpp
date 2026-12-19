enum d_a_obj_km2_agaru_AssetId { ASSET_KM2_AGARU_BMD = 0x065b, ASSET_KM2_AGARU_KCL = 0x065c };

#include "game/actors/platform/fire_sea_elevator.h"
#include "engine/file/shared_file_ref.h"

#define OBJ_KM2_AGARU_CLSN_SCALE 0x199

#define STATE_WAIT_RIDER 0
#define STATE_RISE 1
#define STATE_LOWER 2

struct KCL_File;

extern ClsnFile gKm2AgaruCollisionFile;
extern ModelFile gKm2AgaruModelFile;
extern CLPS_Block sObjKm2AgaruClps;

enum {
    kPlayerActorID = 0xbf,
    kWaitFrames = 20,
    kRideSpeed = 0xa000,
    kRideHeight = 0x5dc000,
};

daObjKm2_Agaru_c *daObjKm2_Agaru_c_classInit() {
    return new daObjKm2_Agaru_c();
}

void daObjKm2_Agaru_c::StoodOnCallback(dBgW *collider, dActor_c *self, dActor_c *other) {
    static_cast<daObjKm2_Agaru_c *>(self)->OnStoodOn(other);
}

void daObjKm2_Agaru_c::OnStoodOn(dActor_c *other) {
    int isPlayer = other->actorID == kPlayerActorID;
    if (isPlayer)
        mStoodOn = true;
}

s32 daObjKm2_Agaru_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gKm2AgaruModelFile), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    KCL_File *kcl = dBgW_Kc::LoadFile(gKm2AgaruCollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat, OBJ_KM2_AGARU_CLSN_SCALE, mAngle.y, sObjKm2AgaruClps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mMeshCollider.SetStoodOnCallback(&StoodOnCallback);

    mWaitTimer = 0;
    mState = STATE_WAIT_RIDER;
    mRestY = mPos.y;
    return 1;
}

s32 daObjKm2_Agaru_c::Behavior() {
    switch (mState) {
    case STATE_WAIT_RIDER:
        if (mStoodOn)
            mState++;
        break;
    case STATE_RISE:
        if (mWaitTimer >= kWaitFrames) {
            mPos.y += kRideSpeed;
            int top = mRestY + kRideHeight;
            if (mPos.y >= top) {
                mPos.y = top;
                mState++;
                mWaitTimer = 0;
            }
        } else {
            mWaitTimer++;
        }
        break;
    case STATE_LOWER:
        if (mWaitTimer >= kWaitFrames) {
            mPos.y -= kRideSpeed;
            int bottom = mRestY;
            if (mPos.y <= bottom) {
                mPos.y = bottom;
                mState = STATE_WAIT_RIDER;
                mWaitTimer = 0;
            }
        } else {
            mWaitTimer++;
        }
        break;
    }
    UpdateModelPosAndRotY();
    if (IsClsnInRange(FX32_CONST(500), 0))
        UpdateClsnPosAndRot();
    mStoodOn = false;
    return 1;
}

s32 daObjKm2_Agaru_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjKm2_Agaru_c::CleanupResources() {
    mMeshCollider.Disable();
    gKm2AgaruModelFile.Release();
    gKm2AgaruCollisionFile.Release();
    return 1;
}

ModelFile gKm2AgaruModelFile(ASSET_KM2_AGARU_BMD);
ClsnFile gKm2AgaruCollisionFile(ASSET_KM2_AGARU_KCL);
