#include "SpawnInfo.h"
#include "decl_Actor.h"
#include "decl_ActorBase.h"
#include "decl_Platform.h"
#include "decl_dCcAc_c.h"
#include "decl_common.h"

#include "daObjFlMaruta_c.h"
#include "SharedFilePtr.h"
#include "ResourceDescriptor.h"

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
