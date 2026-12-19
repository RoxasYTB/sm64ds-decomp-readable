enum d_a_obj_km1_ukishima_AssetId {
    ASSET_KM1_UKISHIMA_BMD = 0x0659,
    ASSET_KM1_UKISHIMA_KCL = 0x065a
};

#include "game/actors/platform/dark_world_diamond_lift.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/math/calc.h"
#include "game/actor/spawn_params.h"

#define OBJ_KM1_UKISHIMA_INIT_RESOURCES_TURN_TIMER_FRAMES 60
#define OBJ_KM1_UKISHIMA_BEHAVIOR_TURN_TIMER_FRAMES 60

#define OBJ_KM1_UKISHIMA_CLSN_SCALE 0x199

struct KCL_File;
struct CLPS_Block;

extern ClsnFile gKm1UkishimaCollisionFile;
extern ModelFile gKm1UkishimaModelFile;

extern CLPS_Block sObjKm1UkishimaClps;

daObjKm1_Ukishima_c *daObjKm1_Ukishima_c_classInit() {
    return new daObjKm1_Ukishima_c();
}

s32 daObjKm1_Ukishima_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gKm1UkishimaModelFile), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    KCL_File *kcl = dBgW_Kc::LoadFile(gKm1UkishimaCollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat, OBJ_KM1_UKISHIMA_CLSN_SCALE, mAngle.y, sObjKm1UkishimaClps);

    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithVelocity);

    mPrevAngle.y = mAngle.y;
    mHorzSpeed = FX32_CONST(10);
    mTurnTimer = OBJ_KM1_UKISHIMA_INIT_RESOURCES_TURN_TIMER_FRAMES;
    return 1;
}

s32 daObjKm1_Ukishima_c::Behavior() {
    if (!DecIfAbove0_Byte(&mTurnTimer)) {
        mTurnTimer = OBJ_KM1_UKISHIMA_BEHAVIOR_TURN_TIMER_FRAMES;

        mPrevAngle.y += DEG(90);
    }

    UpdatePos(0);
    UpdateModelPosAndRotY();
    if (IsClsnInRange(0, 0))
        UpdateClsnPosAndRot();

    return 1;
}

s32 daObjKm1_Ukishima_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjKm1_Ukishima_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();

    gKm1UkishimaModelFile.Release();
    gKm1UkishimaCollisionFile.Release();
    return 1;
}

ModelFile gKm1UkishimaModelFile(ASSET_KM1_UKISHIMA_BMD);
ClsnFile gKm1UkishimaCollisionFile(ASSET_KM1_UKISHIMA_KCL);

extern "C" SpawnInfo<daObjKm1_Ukishima_c> g_profile_KM1_UKISHIMA = {daObjKm1_Ukishima_c_classInit,
                                                                    135,
                                                                    176,
                                                                    0x00000002,
                                                                    0x00000000,
                                                                    0x00300000,
                                                                    0x01000000,
                                                                    0x00000000};
