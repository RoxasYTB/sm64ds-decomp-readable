enum daObjFl_Ukiyuka_c_AssetId {
    ASSET_FL_SHISO_BMD = 0x0610,
    ASSET_FL_SHISO_KCL = 0x0611,
    ASSET_FL_UKI_YUKA_BMD = 0x0614,
    ASSET_FL_UKI_YUKA_KCL = 0x0615
};

#include "game/actor/spawn_params.h"
#include "game/actors/platform/lava_floating_floor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"

enum daObjFl_Ukiyuka_c_ActorId {
    ACTOR_FL_UKIYUKA = 75,
    ACTOR_FL_UKIYUKA_L = 76,
};

extern "C" daObjUkiyuka_c::Resources sFlUkiyukaResources[];
extern CLPS_Block sFlUkiYukaClpsBlock;
extern CLPS_Block sFlShisoClpsBlock;

#pragma defer_codegen off

daObjFl_Ukiyuka_c::~daObjFl_Ukiyuka_c() {}

int daObjFl_Ukiyuka_c::CleanupResources() {
    return CleanupResourcesFrom(&sFlUkiyukaResources[mVariant]);
}

enum { kBobAmplitude = 0x1051 };

int daObjFl_Ukiyuka_c::InitResources() {
    switch (actorID) {
    case ACTOR_FL_UKIYUKA:
        mVariant = 0;
        mMeshCollider.SetClipRadius(FX32_CONST(1616));
        break;
    case ACTOR_FL_UKIYUKA_L:
        mVariant = 1;
        mMeshCollider.SetClipRadius(FX32_CONST(4096));
        break;
    }
    return InitResourcesFrom(&sFlUkiyukaResources[mVariant], kBobAmplitude);
}

ModelFile gFlUkiYukaModelFile(ASSET_FL_UKI_YUKA_BMD);
ClsnFile gFlUkiYukaCollisionFile(ASSET_FL_UKI_YUKA_KCL);
ModelFile gdaObjFl_UkiyukaFlShisoModelFile(ASSET_FL_SHISO_BMD);
ClsnFile gdaObjFl_UkiyukaFlShisoCollisionFile(ASSET_FL_SHISO_KCL);

daObjUkiyuka_c::Resources sFlUkiyukaResources[2] = {
    {&gFlUkiYukaModelFile, &gFlUkiYukaCollisionFile, &sFlUkiYukaClpsBlock},
    {&gdaObjFl_UkiyukaFlShisoModelFile, &gdaObjFl_UkiyukaFlShisoCollisionFile,
     &sFlShisoClpsBlock},
};

daObjFl_Ukiyuka_c *daObjFl_Ukiyuka_c_classInit_FL_UKIYUKA_L(void) {
    return new daObjFl_Ukiyuka_c;
}

daObjFl_Ukiyuka_c *daObjFl_Ukiyuka_c_classInit_FL_UKIYUKA(void) {
    return new daObjFl_Ukiyuka_c;
}

extern "C" SpawnInfo<daObjFl_Ukiyuka_c> g_profile_FL_UKIYUKA = {
    daObjFl_Ukiyuka_c_classInit_FL_UKIYUKA,
    75,
    283,
    0x00000002,
    0x00000000,
    0x00650000,
    0x02000000,
    0x00000000};

extern "C" SpawnInfo<daObjFl_Ukiyuka_c> g_profile_FL_UKIYUKA_L = {
    daObjFl_Ukiyuka_c_classInit_FL_UKIYUKA_L,
    76,
    284,
    0x00000002,
    0x00000000,
    0x01000000,
    0x02000000,
    0x00000000};
