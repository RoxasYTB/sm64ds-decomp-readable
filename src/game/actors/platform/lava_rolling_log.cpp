#include "game/actor/spawn_params.h"
#include "game/actor/actor_decls.h"
#include "game/actor/actor_base_decls.h"
#include "game/actor/platform_decls.h"
#include "engine/collision/hitbox_actor_decls.h"
#include "game/game_decls.h"

#include "game/actors/platform/lava_rolling_log.h"
#include "engine/file/shared_file_ref.h"
#include "engine/file/resource_spec.h"

extern CLPS_Block sFlMarutaClpsBlock;
extern "C" const int sFlMarutaMaxRollDistance[];
extern "C" const ResourceDescriptor sFlMarutaResources;

#pragma defer_codegen off

daObjFlMaruta_c::~daObjFlMaruta_c()
{
}

int daObjFlMaruta_c::CleanupResources()
{
    return this->CleanupResourcesFrom((ResourceDescriptor *)&sFlMarutaResources);
}

int daObjFlMaruta_c::Behavior()
{
    mMeshCollider.SetClipRadius(FX32_CONST(1280));
    return this->UpdateRolling(sFlMarutaMaxRollDistance) & 0xff;
}

int daObjFlMaruta_c::InitResources()
{
    return this->InitResourcesFrom((ResourceDescriptor *)&sFlMarutaResources);
}

daObjFlMaruta_c *daObjFlMaruta_c_classInit(void) {
    return new daObjFlMaruta_c;
}

enum daObjFlMaruta_c_AssetId {
    ASSET_FL_LOG_BMD = 0x05fb,
    ASSET_FL_LOG_KCL = 0x05fc
};

ModelFile gFlLogModelFile(ASSET_FL_LOG_BMD);
ClsnFile gFlLogCollisionFile(ASSET_FL_LOG_KCL);
extern "C" {
extern const int sFlMarutaMaxRollDistance[1] = {0x7d0000};
extern const ResourceDescriptor sFlMarutaResources = {&gFlLogModelFile, &gFlLogCollisionFile,
                                                       &sFlMarutaClpsBlock};
}

extern "C" SpawnInfo<daObjFlMaruta_c> g_profile_FL_MARUTA = {
    daObjFlMaruta_c_classInit, 70, 278, 0x00000002, 0x00000000, 0x00500000, 0x02000000, 0x00000000};
