#include "game/game_common.h"
#include "game/game_mode.h"
#include "engine/collision/surface_params.h"
#include "game/actors/object/castle_moat_water.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/save/save_section.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "game/actor/spawn_params.h"

#define OBJ_MC_WATER_MODEL_ARG_B 0x14
#define OBJ_MC_WATER_NUM_WATERFALLS 7
enum daObjMcWater_c_ActorId {
    ACTOR_WATERFALL = 197,
};

struct BMD_File;
struct KCL_File;

extern unsigned char gGameMode;
extern int gWaterHeight;

extern BTA_File sObjMcWaterTexAnim;
extern CLPS_Block sObjMcWaterClps;

enum daObjMcWater_c_AssetId { ASSET_MC_WATER_BMD = 0x0693, ASSET_MC_WATER_KCL = 0x0694 };

ModelFile gMcWaterModelFile(ASSET_MC_WATER_BMD);
ClsnFile gMcWaterCollisionFile(ASSET_MC_WATER_KCL);

Vector3 sMcWaterWaterfallPositions[7] = {
    Vector3(-0x16b2000, -0x5a000, -0x9f6000),  Vector3(-0x15e0000, -0x5a000, -0xad2000),
    Vector3(-0x1540000, -0x5a000, -0xbc2000),  Vector3(-0x14aa000, -0x5a000, -0xcbc000),
    Vector3(-0x1450000, -0x5a000, -0xdca000),  Vector3(-0x141e000, -0x5a000, -0xeec000),
    Vector3(-0x141e000, -0x5a000, -0x100e000),
};

Vector3 sMcWaterLoweredWaterfallPositions[7] = {
    Vector3(-0x152c000, -0x320000, -0x97e000), Vector3(-0x1450000, -0x320000, -0xa46000),
    Vector3(-0x13a6000, -0x320000, -0xb2c000), Vector3(-0x1324000, -0x320000, -0xc30000),
    Vector3(-0x12ac000, -0x320000, -0xd34000), Vector3(-0x12ac000, -0x320000, -0xda2000),
    Vector3(-0x1298000, -0x320000, -0xe56000),
};

Vector3 sMcWaterVsWaterfallPositions[7] = {
    Vector3(-0x14d2000, -0x42e000, -0x960000), Vector3(-0x140a000, -0x42e000, -0xa32000),
    Vector3(-0x136a000, -0x42e000, -0xb18000), Vector3(-0x12f2000, -0x42e000, -0xc12000),
    Vector3(-0x1284000, -0x42e000, -0xd0c000), Vector3(-0x1266000, -0x42e000, -0xe1a000),
    Vector3(-0x128e000, -0x42e000, -0xf32000),
};

daObjMcWater_c *daObjMcWater_c_classInit() {
    return new daObjMcWater_c();
}

static inline int IsVsMode(void) {
    return gGameMode == GAME_MODE_VS;
}

int daObjMcWater_c::InitResources() {
    if (!IsVsMode()) {
        if (gSaveBlock.file.flags2 & FILE_FLAGS2_BASEMENT_WATER_DRAINED) {
            mPos.y = -FX32_CONST(700);
        }
    }
    {
        BMD_File *bmd = dExtSimpleModel_c::LoadFile(gMcWaterModelFile);
        mModel.SetFile(bmd, 1, OBJ_MC_WATER_MODEL_ARG_B);
    }
    dExtAnmTexSRT_c::Prepare(*(BMD_File *)gMcWaterModelFile.filePtr, sObjMcWaterTexAnim);
    mTexTransformer.SetFile(sObjMcWaterTexAnim, ANIM_LOOP, FX32_ONE, 0);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    {
        KCL_File *kcl = dBgW_Kc::LoadFile(gMcWaterCollisionFile);
        mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.0), mAngle.y, sObjMcWaterClps);
    }
    mMeshCollider.Enable(this);
    {
        int v = mPos.y - FX32_CONST(100);
        if (gWaterHeight > v)
            gWaterHeight = v;
    }
    SpawnWaterfalls();
    return 1;
}

int daObjMcWater_c::Behavior() {
    mTexTransformer.speed = FX32_ONE;
    mTexTransformer.Advance();
    return 1;
}

int daObjMcWater_c::Render() {
    mTexTransformer.Update(mModel.data);
    mModel.Render(0);
    return 1;
}

int daObjMcWater_c::CleanupResources() {
    gMcWaterModelFile.Release();
    gMcWaterCollisionFile.Release();
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    return 1;
}

void daObjMcWater_c::SpawnWaterfalls() {
    Vector3 *vec;
    int i;
    if (IsVsMode()) {
        if (mPos.x > 0)
            return;
        vec = sMcWaterVsWaterfallPositions;
    } else {
        vec = (gSaveBlock.file.flags2 & FILE_FLAGS2_BASEMENT_WATER_DRAINED) ? sMcWaterLoweredWaterfallPositions : sMcWaterWaterfallPositions;
    }
    for (i = 0; i < OBJ_MC_WATER_NUM_WATERFALLS; i++) {
        dActor_c::Spawn(ACTOR_WATERFALL, 0, vec[i], 0, mAreaId, -1);
    }
}

extern "C" SpawnInfo<daObjMcWater_c> g_profile_MC_WATER = {
    daObjMcWater_c_classInit, 338, 338, 0x00000000, 0x00000000, 0x00320000, 0x01f40000, 0x00050000};
