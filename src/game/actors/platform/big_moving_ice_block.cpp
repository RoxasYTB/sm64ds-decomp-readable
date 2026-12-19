enum daObjEwmIceBlock_c_AssetId {
    ASSET_EWM_ICE_BROCK_BMD = 0x05ed,
    ASSET_EWM_ICE_BROCK_KCL = 0x05ee
};

#include "game/game_decls.h"
#include "game/actors/platform/big_moving_ice_block.h"
#include "engine/file/shared_file_ref.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"

#define OBJ_EWM_ICE_BLOCK_PARAM_PATH_ID_MASK 0xff

#define OBJ_EWM_ICE_BLOCK_CLSN_SCALE 0x199

struct EwmIceFileTable {
    SharedFilePtr *model;
    SharedFilePtr *collision;
    CLPS_Block *clps;
};
extern EwmIceFileTable sEwmIceBlockFiles;
extern "C" {
extern void hold_d_a_obj_ewm_ice_block(dBgW_KcMbg *self, void *kcl, const Matrix4x3 *mtx, int scale,
                                       short angle, void *clps);
}

#pragma defer_codegen off

daObjEwmIceBlock_c::~daObjEwmIceBlock_c() {}

int daObjEwmIceBlock_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    sEwmIceBlockFiles.model->Release();
    sEwmIceBlockFiles.collision->Release();
    return 1;
}

int daObjEwmIceBlock_c::Render() {
    mModel.Render((const Vector3 *)0);
    return 1;
}

int daObjEwmIceBlock_c::Behavior() {
    Vector3 prev;
    Vector3 node;
    Vector3 diff;
    Vector3 scaled1;
    Vector3 scaled2;
    int looped;
    int delta;
    int len;

    mHorzSpeed = FX32_CONST(10);
    delta = mPathNodeIdx - mPathDir;
    looped = 0;

    if (mPath.Loops()) {
        if (mPathDir > 0) {
            if (delta < 0)
                delta = (int)mPath.NumNodes() - 1;
        } else {
            if (delta >= (int)mPath.NumNodes())
                delta = 0;
        }
        mPath.GetNode(node, delta);
    } else {
        if (delta < 0 || delta >= (int)mPath.NumNodes()) {
            node.x = mPos.x;
            node.y = mPos.y;
            node.z = mPos.z;
        } else {
            mPath.GetNode(node, delta);
        }
    }

    mPath.GetNode(prev, mPathNodeIdx);
    Vec3_Sub(&diff, &mPos, &prev);
    len = VEC_Mag(&diff);
    if (len == 0 || len <= mHorzSpeed) {
        int q = FX_Div(mHorzSpeed, len);
        Vec3_MulScalar(&scaled1, &diff, q);
        VEC_Subtract(&mPos, &scaled1, &mPos);
        looped = 1;
    } else {
        int q = FX_Div(mHorzSpeed, len);
        Vec3_MulScalar(&scaled2, &diff, q);
        VEC_Subtract(&mPos, &scaled2, &mPos);
    }

    if (looped) {
        mPathNodeIdx += mPathDir;
        if (mPathNodeIdx < 0) {
            if (mPath.Loops())
                mPathNodeIdx = (int)mPath.NumNodes() - 1;
            else {
                mPathDir = 1;
                mPathNodeIdx += mPathDir * 2;
            }
        }
        if (mPathNodeIdx >= (int)mPath.NumNodes()) {
            if (mPath.Loops())
                mPathNodeIdx = 0;
            else {
                mPathDir = -1;
                mPathNodeIdx += mPathDir * 2;
            }
        }
    }

    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    IsClsnInRange(FX32_CONST(1500), 0);
    return 1;
}

int daObjEwmIceBlock_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(*sEwmIceBlockFiles.model), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(*sEwmIceBlockFiles.collision), mClsnMat, OBJ_EWM_ICE_BLOCK_CLSN_SCALE,
                          mAngle.y, *sEwmIceBlockFiles.clps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mPath.FromID(param1 & OBJ_EWM_ICE_BLOCK_PARAM_PATH_ID_MASK);
    mPathDir = 1;
    mHorzSpeed = FX32_CONST(10);
    return 1;
}

daObjEwmIceBlock_c *daObjEwmIceBlock_c_classInit() {
    return new daObjEwmIceBlock_c();
}

ModelFile gEwmIceBrockModelFile(ASSET_EWM_ICE_BROCK_BMD);
ClsnFile gEwmIceBrockCollisionFile(ASSET_EWM_ICE_BROCK_KCL);

extern CLPS_Block sEwmIceBlockClpsBlock;

EwmIceFileTable sEwmIceBlockFiles = {
    &gEwmIceBrockModelFile,
    &gEwmIceBrockCollisionFile,
    &sEwmIceBlockClpsBlock,
};

extern "C" {
u32 sEwmIceBlockBssTail[6];
}
