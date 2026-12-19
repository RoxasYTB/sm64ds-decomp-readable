enum daObjHmMaruta_c_AssetId { ASSET_HM_MARUTA_BMD = 0x061a, ASSET_HM_MARUTA_KCL = 0x061b };

#include "daObjHmMaruta_c.h"
#include "SharedFilePtr.h"

#include "ResourceDescriptor.h"

extern ResourceDescriptor sHmMarutaResources;
extern struct CLPS_Block sObjHmMarutaClps;

extern "C" {
#pragma long_calls on
#pragma long_calls off
}

extern int sHmMarutaMaxRollDistance;

daObjHmMaruta_c *daObjHmMaruta_c_classInit() {
    return new daObjHmMaruta_c();
}

int daObjHmMaruta_c::InitResources() {
    return this->InitResourcesFrom(&sHmMarutaResources);
}

int daObjHmMaruta_c::Behavior() {
    return this->UpdateRolling(&sHmMarutaMaxRollDistance);
}

int daObjHmMaruta_c::CleanupResources() {
    return this->CleanupResourcesFrom(&sHmMarutaResources);
}

ModelFile gHmMarutaModelFile(ASSET_HM_MARUTA_BMD);
ClsnFile gHmMarutaCollisionFile(ASSET_HM_MARUTA_KCL);

ResourceDescriptor sHmMarutaResources = {
    &gHmMarutaModelFile,
    &gHmMarutaCollisionFile,
    &sObjHmMarutaClps,
};
