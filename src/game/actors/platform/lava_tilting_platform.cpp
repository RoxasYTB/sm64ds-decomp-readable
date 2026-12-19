enum d_a_obj_fl_gura_AssetId { ASSET_FL_GURA_BMD = 0x05f3, ASSET_FL_GURA_KCL = 0x05f4 };

#include "engine/collision/surface_params.h"
#include "game/actors/platform/lava_tilting_platform.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"

#include "engine/file/resource_spec.h"

extern const ResourceDescriptor sFlGuraResources;

daObjFl_Gura_c *daObjFl_Gura_c_classInit() {
    return new daObjFl_Gura_c();
}

extern "C" SpawnInfo<daObjFl_Gura_c> g_profile_FL_GURA = {
    daObjFl_Gura_c_classInit,
    0x0048,
    0x0118,
    2,
    0x00080000,
    0x001a0000,
    0x02000000,
    0,
};

s32 daObjFl_Gura_c::InitResources() {
    return InitResourcesFrom((ResourceDescriptor *)&sFlGuraResources);
}

s32 daObjFl_Gura_c::CleanupResources() {
    return CleanupResourcesFrom((ResourceDescriptor *)&sFlGuraResources);
}

ModelFile gFlGuraModelFile(ASSET_FL_GURA_BMD);
ClsnFile gFlGuraCollisionFile(ASSET_FL_GURA_KCL);

CLPS_Block sFlGuraClpsBlock = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    {{CLPS_W0(0, 2, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}, {CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY},
};

extern const ResourceDescriptor sFlGuraResources = {&gFlGuraModelFile, &gFlGuraCollisionFile,
                                                       &sFlGuraClpsBlock};
