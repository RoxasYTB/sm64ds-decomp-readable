enum daObjEmmYuka_c_AssetId {
    ASSET_EMM_YUKA_BMD = 0x05e5,
    ASSET_EMM_YUKA_KCL = 0x05e6
};

#include "game/game_decls.h"
#include "game/actors/platform/square_path_lift.h"
#include "engine/file/shared_file_ref.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"

#define OBJ_EMM_YUKA_PARAM_PATH_ID_MASK 0xff

#define OBJ_EMM_YUKA_CLSN_SCALE 0x199

struct CLPS_Block;

struct EmmYukaFiles {
    SharedFilePtr *model;
    SharedFilePtr *collision;
    CLPS_Block *clps;
};

extern "C" {
extern EmmYukaFiles sEmmYukaResources;
extern void hold_d_a_obj_emm_yuka(dBgW_KcMbg *self, KCL_File *kcl, const Matrix4x3 *mtx, int scale,
                                  s16 angleY, CLPS_Block *clps);
}

#pragma defer_codegen off

daObjEmmYuka_c::~daObjEmmYuka_c()
{
}

int daObjEmmYuka_c::CleanupResources()
{
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    sEmmYukaResources.model->Release();
    sEmmYukaResources.collision->Release();
    return 1;
}

int daObjEmmYuka_c::Render()
{
    mModel.Render(0);
    return 1;
}

int daObjEmmYuka_c::Behavior()
{
    Vector3 prev, node, diff, scaled1, scaled2;
    int looped;
    int delta;
    int len;

    mHorzSpeed = FX32_CONST(10);
    delta = mNodeIndex - mPathDir;
    looped = 0;
    if (mPath.Loops()) {
        if (mPathDir > 0) {
            if (delta < 0)
                delta = mPath.NumNodes() - 1;
        } else if (delta >= (int)mPath.NumNodes()) {
            delta = 0;
        }
        mPath.GetNode(node, delta);
    } else if (delta < 0 || delta >= (int)mPath.NumNodes()) {
        node = mPos;
    } else {
        mPath.GetNode(node, delta);
    }
    mPath.GetNode(prev, mNodeIndex);
    Vec3_Sub(&diff, &mPos, &prev);
    len = VEC_Mag(&diff);
    if (len == 0 || len <= mHorzSpeed) {
        Vec3_MulScalar(&scaled1, &diff, FX_Div(mHorzSpeed, len));
        VEC_Subtract(&mPos, &scaled1, &mPos);
        looped = 1;
    } else {
        Vec3_MulScalar(&scaled2, &diff, FX_Div(mHorzSpeed, len));
        VEC_Subtract(&mPos, &scaled2, &mPos);
    }
    if (looped) {
        mNodeIndex += mPathDir;
        if (mNodeIndex < 0) {
            if (mPath.Loops())
                mNodeIndex = (int)mPath.NumNodes() - 1;
            else {
                mPathDir = 1;
                mNodeIndex += mPathDir * 2;
            }
        }
        if (mNodeIndex >= (int)mPath.NumNodes()) {
            if (mPath.Loops())
                mNodeIndex = 0;
            else {
                mPathDir = -1;
                mNodeIndex += mPathDir * 2;
            }
        }
    }
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    IsClsnInRange(FX32_CONST(800), 0);
    return 1;
}

int daObjEmmYuka_c::InitResources()
{
    mModel.SetFile(dExtSimpleModel_c::LoadFile(*sEmmYukaResources.model), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(*sEmmYukaResources.collision), mClsnMat, OBJ_EMM_YUKA_CLSN_SCALE,
                          mAngle.y, *(sEmmYukaResources.clps));
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mPath.FromID(param1 & OBJ_EMM_YUKA_PARAM_PATH_ID_MASK);
    mPathDir = 1;
    mHorzSpeed = FX32_CONST(10);
    return 1;
}

daObjEmmYuka_c *daObjEmmYuka_c_classInit() {
    return new daObjEmmYuka_c();
}

ModelFile gEmmYukaModelFile(ASSET_EMM_YUKA_BMD);
ClsnFile gEmmYukaCollisionFile(ASSET_EMM_YUKA_KCL);

extern CLPS_Block sEmmYukaClpsBlock;

EmmYukaFiles sEmmYukaResources = {
    &gEmmYukaModelFile,
    &gEmmYukaCollisionFile,
    &sEmmYukaClpsBlock,
};
