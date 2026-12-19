//cpp
/* Tiny-Huge Island's square path lift (actor 175, EMM_YUKA),
 * The out-of-line destructor is the key
 * function, so this TU emits _ZTV/_ZTI/_ZTS14daObjEmmYuka_c: _ZTS is
 * "14daObjEmmYuka_c" and _ZTI reads
 * [__si_class_type_info, that string, _ZTI10dBgActor_c]. The tree
 * previously called the class SquarePathLift (coined; vtable address
 * only). #pragma defer_codegen off lays .text down in source order.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjEmmYuka_c_AssetId {
    ASSET_EMM_YUKA_BMD = 0x05e5,
    ASSET_EMM_YUKA_KCL = 0x05e6
};

#include "decl_common.h"
#include "daObjEmmYuka_c.h"
#include "SharedFilePtr.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_cp.h"
#include "math/CalcLib.h"

#define OBJ_EMM_YUKA_PARAM_PATH_ID_MASK 0xff /* param1 bits holding the path id */

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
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

/* Reconstructed source-style name: SM64DS proves daObjEmmYuka_c through
 * RTTI, allocation size, vtable identity, and the EMM_YUKA registry
 * profile; later EAD lineage supplies classInit. Exact original spelling is
 * not preserved. Historical alias: SquarePathLift_Spawn. */
daObjEmmYuka_c *daObjEmmYuka_c_classInit() {
    return new daObjEmmYuka_c();
}

/* The lift's model and collision file handles; sEmmYukaResources.model
 * and .collision point at them. */
ModelFile gEmmYukaModelFile(ASSET_EMM_YUKA_BMD);
ClsnFile gEmmYukaCollisionFile(ASSET_EMM_YUKA_KCL);

extern CLPS_Block sEmmYukaClpsBlock;

EmmYukaFiles sEmmYukaResources = {
    &gEmmYukaModelFile,
    &gEmmYukaCollisionFile,
    &sEmmYukaClpsBlock,
};
