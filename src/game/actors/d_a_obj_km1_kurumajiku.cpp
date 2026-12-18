//cpp
/**
 * daKpa_c in the Dark World's rickshaw axle (`kurumajiku`).
 *
 * No fields of its own. InitResources / CleanupResources hand this
 * overlay's model and collision files to daObjKurumajiku_c's shared
 * ov002 helpers. InitResourcesFrom loads slot 0 with dExtSimpleModel_c::LoadFile,
 * slot 1 with dBgW_Kc::LoadFile, slot 2 as CLPS into SetFile, then
 * Spawns four carts (actor id KM1_KURUMA) and stores their uniqueIDs
 * in mMountedActorIds. ov043 sinit constructs those SharedFilePtrs as
 * file IDs 1621 / 1622.
 *
 * daObjKm1_Kurumajiku_c_classInit is reconstructed (RTTI
 * daObjKm1_Kurumajiku_c, KM1_KURUMAJIKU registry). Retail does not
 * store that spelling.
 *
 * sKm1KurumajikuResources sits between this class's typeinfo and its name.
 * g_profile_KM1_KURUMAJIKU follows the name and precedes the vtable.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_obj_km1_kurumajiku_AssetId {
    ASSET_KM1_KURUMAJIKU_BMD = 0x0655,
    ASSET_KM1_KURUMAJIKU_KCL = 0x0656
};

#include "daObjKm1_Kurumajiku_c.h"
#include "SpawnInfo.h"
#include "SharedFilePtr.h"

extern daObjKurumajiku_c::Resources sKm1KurumajikuResources;

/* The axle's floor entry; retail's slot is 0x14 bytes. */
extern CLPS_Block sObjKm1KurumajikuClps;

/* KM1_KURUMA: the cart this axle drives. InitResourcesFrom spawns four. */
enum { kCartActorId = 0x88 };

daObjKm1_Kurumajiku_c *daObjKm1_Kurumajiku_c_classInit() {
    return new daObjKm1_Kurumajiku_c();
}

extern "C" SpawnInfo<daObjKm1_Kurumajiku_c> g_profile_KM1_KURUMAJIKU = {
    daObjKm1_Kurumajiku_c_classInit,
    0x0089, /* KM1_KURUMAJIKU registry id 137 */
    0x00b2,
    2,
    0,
    0x00300000,
    0x01000000,
    0};

s32 daObjKm1_Kurumajiku_c::InitResources() {
    return InitResourcesFrom(&sKm1KurumajikuResources, kCartActorId);
}

s32 daObjKm1_Kurumajiku_c::CleanupResources() {
    return CleanupResourcesFrom(&sKm1KurumajikuResources);
}

/* The axle's model and collision file handles; sKm1KurumajikuResources.model
 * and .kcl point at them. */
ModelFile gKm1KurumajikuModelFile(ASSET_KM1_KURUMAJIKU_BMD);
ClsnFile gKm1KurumajikuCollisionFile(ASSET_KM1_KURUMAJIKU_KCL);

daObjKurumajiku_c::Resources sKm1KurumajikuResources = {
    &gKm1KurumajikuModelFile,
    &gKm1KurumajikuCollisionFile,
    &sObjKm1KurumajikuClps,
};
