enum daObjSimpleLift_c_AssetId {
    ASSET_BK_TRANSBAR_BMD = 0x059f,
    ASSET_BK_TRANSBAR_KCL = 0x05a0,
    ASSET_KM1_DERU_BMD = 0x0647,
    ASSET_KM1_DERU_KCL = 0x0648,
    ASSET_KM2_RIFT01_BMD = 0x0665,
    ASSET_KM2_RIFT01_KCL = 0x0666,
    ASSET_KM2_RIFT02_BMD = 0x0667,
    ASSET_KM2_RIFT02_KCL = 0x0668,
    ASSET_KM3_DERU01_BMD = 0x0679,
    ASSET_KM3_DERU01_KCL = 0x067a,
    ASSET_KM3_DERU02_BMD = 0x067b,
    ASSET_KM3_DERU02_KCL = 0x067c,
    ASSET_RC_RIFT01_BMD = 0x06a9,
    ASSET_RC_RIFT01_KCL = 0x06aa
};

#include "game/actors/platform/simple_lift.h"
#include "game/game_decls.h"

#define OBJ_SIMPLE_LIFT_BEHAVIOR_PAUSE_TIMER_FRAMES 15

#define OBJ_SIMPLE_LIFT_CLSN_SCALE 0x199
#define OBJ_SIMPLE_LIFT_VARIANT_KM1_DERU 0
#define OBJ_SIMPLE_LIFT_VARIANT_KM3_DERU01 1
#define OBJ_SIMPLE_LIFT_VARIANT_KM3_DERU02 2
#define OBJ_SIMPLE_LIFT_VARIANT_RC_RIFT01 3
#define OBJ_SIMPLE_LIFT_VARIANT_KM2_RIFUT01 4
#define OBJ_SIMPLE_LIFT_VARIANT_KM2_RIFUT02 5
#define OBJ_SIMPLE_LIFT_VARIANT_BK_TRANSBAR 6
extern const u16 sSimpleLiftMoveTimers[8] = {
    69, 80, 78, 80, 60, 150, 50, 0,
};
extern const u16 sSimpleLiftAngleOffsets[8] = {
    0x4000, 0x4000, 0x4000, 0x4000, 0x0, 0xc000, 0xc000, 0x0,
};
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/math/calc.h"

enum daObjSimpleLift_c_ActorId {
    ACTOR_BK_TRANSBAR = 55,
    ACTOR_RC_RIFT01 = 124,
    ACTOR_KM1_DERU = 138,
    ACTOR_KM2_RIFUT02 = 146,
    ACTOR_KM2_RIFUT01 = 147,
    ACTOR_KM3_DERU01 = 154,
    ACTOR_KM3_DERU02 = 155,
};

struct SimpleLiftAssets {
    SharedFilePtr *modelFile;
    SharedFilePtr *clsnFile;
    CLPS_Block *clps;
};

extern SimpleLiftAssets sSimpleLiftAssets[7];

extern ModelFile gKm1DeruModelFile;
extern ClsnFile gKm1DeruCollisionFile;
extern ModelFile gKm3Deru01ModelFile;
extern ClsnFile gKm3Deru01CollisionFile;
extern ModelFile gKm3Deru02ModelFile;
extern ClsnFile gKm3Deru02CollisionFile;
extern ModelFile gRcRift01ModelFile;
extern ClsnFile gRcRift01CollisionFile;
extern ModelFile gKm2Rift01ModelFile;
extern ClsnFile gKm2Rift01CollisionFile;
extern ModelFile gKm2Rift02ModelFile;
extern ClsnFile gKm2Rift02CollisionFile;
extern ModelFile gBkTransbarModelFile;
extern ClsnFile gBkTransbarCollisionFile;

extern CLPS_Block sKm1DeruClpsBlock;
extern CLPS_Block sKm3Deru01ClpsBlock;
extern CLPS_Block sKm3Deru02ClpsBlock;
extern CLPS_Block sRcRift01ClpsBlock;
extern CLPS_Block sKm2Rift01ClpsBlock;
extern CLPS_Block sKm2Rift02ClpsBlock;
extern CLPS_Block sBkTransbarClpsBlock;

SimpleLiftAssets sSimpleLiftAssets[7] = {
    {&gKm1DeruModelFile, &gKm1DeruCollisionFile, &sKm1DeruClpsBlock},
    {&gKm3Deru01ModelFile, &gKm3Deru01CollisionFile, &sKm3Deru01ClpsBlock},
    {&gKm3Deru02ModelFile, &gKm3Deru02CollisionFile, &sKm3Deru02ClpsBlock},
    {&gRcRift01ModelFile, &gRcRift01CollisionFile, &sRcRift01ClpsBlock},
    {&gKm2Rift01ModelFile, &gKm2Rift01CollisionFile, &sKm2Rift01ClpsBlock},
    {&gKm2Rift02ModelFile, &gKm2Rift02CollisionFile, &sKm2Rift02ClpsBlock},
    {&gBkTransbarModelFile, &gBkTransbarCollisionFile, &sBkTransbarClpsBlock},
};

#pragma defer_codegen off

daObjSimpleLift_c::~daObjSimpleLift_c() {}

int daObjSimpleLift_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    sSimpleLiftAssets[mVariant].modelFile->Release();
    sSimpleLiftAssets[mVariant].clsnFile->Release();
    return 1;
}

int daObjSimpleLift_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjSimpleLift_c::Behavior() {
    if (DecIfAbove0_Byte(&mPauseTimer) == 0) {
        if (DecIfAbove0_Short(&mMoveTimer) == 0) {
            mMoveTimer = sSimpleLiftMoveTimers[mVariant];
            mPrevAngle.y += DEG(180);
            mPauseTimer = OBJ_SIMPLE_LIFT_BEHAVIOR_PAUSE_TIMER_FRAMES;
        } else {
            UpdatePos(0);
        }
    }
    UpdateModelPosAndRotY();
    if (IsClsnInRange(0, 0) != 0)
        UpdateClsnPosAndRot();
    return 1;
}

int daObjSimpleLift_c::InitResources() {
    switch (actorID) {
    case ACTOR_BK_TRANSBAR:
        mVariant = OBJ_SIMPLE_LIFT_VARIANT_BK_TRANSBAR;
        break;
    case ACTOR_RC_RIFT01:
        mVariant = OBJ_SIMPLE_LIFT_VARIANT_RC_RIFT01;
        break;
    case ACTOR_KM2_RIFUT01:
        mVariant = OBJ_SIMPLE_LIFT_VARIANT_KM2_RIFUT01;
        break;
    case ACTOR_KM3_DERU02:
        mVariant = OBJ_SIMPLE_LIFT_VARIANT_KM3_DERU02;
        break;
    case ACTOR_KM1_DERU:
        mVariant = OBJ_SIMPLE_LIFT_VARIANT_KM1_DERU;
        break;
    case ACTOR_KM3_DERU01:
        mVariant = OBJ_SIMPLE_LIFT_VARIANT_KM3_DERU01;
        break;
    case ACTOR_KM2_RIFUT02:
        mVariant = OBJ_SIMPLE_LIFT_VARIANT_KM2_RIFUT02;
        break;
    }

    void *bmd = dExtSimpleModel_c::LoadFile(*sSimpleLiftAssets[mVariant].modelFile);
    mModel.SetFile((BMD_File *)bmd, 1, -1);

    mPrevAngle.y = mAngle.y + sSimpleLiftAngleOffsets[mVariant];
    if (mAngle.x != 0)
        mPrevAngle.y = mAngle.y + mAngle.x;

    mMoveTimer = sSimpleLiftMoveTimers[mVariant];
    mHorzSpeed = FX32_CONST(10);
    mBasePos.x = mPos.x;
    mBasePos.y = mPos.y;
    mBasePos.z = mPos.z;
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    int v = mVariant;
    if (v == OBJ_SIMPLE_LIFT_VARIANT_BK_TRANSBAR) {
        KCL_File *kcl = dBgW_Kc::LoadFile(*sSimpleLiftAssets[v].clsnFile);
        mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.0), mAngle.y, *sSimpleLiftAssets[v].clps);
    } else {
        KCL_File *kcl = dBgW_Kc::LoadFile(*sSimpleLiftAssets[v].clsnFile);
        mMeshCollider.SetFile(kcl, mClsnMat, OBJ_SIMPLE_LIFT_CLSN_SCALE, mAngle.y, *sSimpleLiftAssets[v].clps);
    }
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    return 1;
}

daObjSimpleLift_c *daObjSimpleLift_c_classInit_BK_TRANSBAR() {
    return new daObjSimpleLift_c();
}

daObjSimpleLift_c *daObjSimpleLift_c_classInit_KM2_RIFUT02() {
    return new daObjSimpleLift_c();
}

daObjSimpleLift_c *daObjSimpleLift_c_classInit_KM2_RIFUT01() {
    return new daObjSimpleLift_c();
}

daObjSimpleLift_c *daObjSimpleLift_c_classInit_RC_RIFT01() {
    return new daObjSimpleLift_c();
}

daObjSimpleLift_c *daObjSimpleLift_c_classInit_KM3_DERU02() {
    return new daObjSimpleLift_c();
}

daObjSimpleLift_c *daObjSimpleLift_c_classInit_KM3_DERU01() {
    return new daObjSimpleLift_c();
}

daObjSimpleLift_c *daObjSimpleLift_c_classInit_KM1_DERU() {
    return new daObjSimpleLift_c();
}

ModelFile gKm1DeruModelFile(ASSET_KM1_DERU_BMD);
ClsnFile gKm1DeruCollisionFile(ASSET_KM1_DERU_KCL);
ModelFile gKm3Deru01ModelFile(ASSET_KM3_DERU01_BMD);
ClsnFile gKm3Deru01CollisionFile(ASSET_KM3_DERU01_KCL);
ModelFile gKm3Deru02ModelFile(ASSET_KM3_DERU02_BMD);
ClsnFile gKm3Deru02CollisionFile(ASSET_KM3_DERU02_KCL);
ModelFile gRcRift01ModelFile(ASSET_RC_RIFT01_BMD);
ClsnFile gRcRift01CollisionFile(ASSET_RC_RIFT01_KCL);
ModelFile gKm2Rift01ModelFile(ASSET_KM2_RIFT01_BMD);
ClsnFile gKm2Rift01CollisionFile(ASSET_KM2_RIFT01_KCL);
ModelFile gKm2Rift02ModelFile(ASSET_KM2_RIFT02_BMD);
ClsnFile gKm2Rift02CollisionFile(ASSET_KM2_RIFT02_KCL);
ModelFile gBkTransbarModelFile(ASSET_BK_TRANSBAR_BMD);
ClsnFile gBkTransbarCollisionFile(ASSET_BK_TRANSBAR_KCL);
