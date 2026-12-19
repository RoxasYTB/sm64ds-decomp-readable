enum d_a_obj_wc_obj04_AssetId { ASSET_WC_OBJ04_BMD = 0x06d1, ASSET_WC_OBJ04_KCL = 0x06d2 };

#include "game/game_common.h"
#include "game/actors/platform/wet_dry_switch_plank.h"
#include "engine/file/shared_file_ref.h"
#include "game/stage/stage_events.h"
#include "engine/math/matrix_stack.h"

#define OBJ_WC_OBJ04_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT 360

#define OBJ_WC_OBJ04_EVENT_ID_PARAM_MASK 0x1f

#define OBJ_WC_OBJ04_CLSN_SCALE 0x199

extern ModelFile gWcObj04ModelFile;
extern ClsnFile gWcObj04CollisionFile;

extern CLPS_Block sObjWcObj04Clps;

daObjWc_Obj04_c *daObjWc_Obj04_c_classInit() {
    return new daObjWc_Obj04_c();
}

int daObjWc_Obj04_c::InitResources() {
    mModel2.SetFile(dExtSimpleModel_c::LoadFile(gWcObj04ModelFile), 1, -1);
    UpdateModelMatrix();
    UpdateClsnMatrix();
    {
        KCL_File *kcl = dBgW_Kc::LoadFile(gWcObj04CollisionFile);
        mMeshCollider.SetFile(kcl, mClsnMat2, OBJ_WC_OBJ04_CLSN_SCALE, mAngle.y, sObjWcObj04Clps);
    }
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mState = 0;
    mStateTimer = 0;
    mVisible = 0;
    mEventID = (u8)(param1 & OBJ_WC_OBJ04_EVENT_ID_PARAM_MASK);
    return 1;
}

int daObjWc_Obj04_c::Behavior() {
    mMeshCollider.SetClipRadius(FX32_CONST(256));

    switch (mState) {
    case 0:
        if (Event::GetBit(mEventID) == 0)
            break;

        mState++;

        mStateTimer = 0;
        mVisible = 1;

        mMeshCollider.Enable(this);
        UpdateClsnMatrix();
        mMeshCollider.Transform(mClsnMat2, mAngle.y);
        break;

    case 1: {
        if (mStateTimer > OBJ_WC_OBJ04_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT) {
            mVisible = mStateTimer & 1;
        }
        mStateTimer++;
        if (Event::GetBit(mEventID) != 0)
            break;
        mMeshCollider.Disable();
        mState = 0;
        mVisible = 0;
        break;
    }
    }

    return 1;
}

int daObjWc_Obj04_c::Render() {
    if (mVisible != 0) {
        mModel2.Render(0);
    }
    return 1;
}

int daObjWc_Obj04_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    gWcObj04ModelFile.Release();
    gWcObj04CollisionFile.Release();
    return 1;
}

void daObjWc_Obj04_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationY(&mModel2.mat4x3, mAngle.y);
    mModel2.mat4x3.t.x = mPos.x >> 3;
    mModel2.mat4x3.t.y = mPos.y >> 3;
    mModel2.mat4x3.t.z = mPos.z >> 3;
}

void daObjWc_Obj04_c::UpdateClsnMatrix() {
    Matrix4x3_FromRotationY(&mClsnMat2, mAngle.y);
    mClsnMat2.t.x = mPos.x;
    mClsnMat2.t.y = mPos.y;
    mClsnMat2.t.z = mPos.z;
}

ModelFile gWcObj04ModelFile(ASSET_WC_OBJ04_BMD);
ClsnFile gWcObj04CollisionFile(ASSET_WC_OBJ04_KCL);

extern "C" {
u32 sWcObj04BssTail[5];
}
