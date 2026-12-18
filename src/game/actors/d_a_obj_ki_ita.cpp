//cpp
/**
 * Jolly Roger Bay floating plank (`ita` = board).
 *
 * No fields. InitResources hands this overlay's model and collision
 * files to daObjFloatBoard_c's shared ov002 helper. CleanupResources
 * is the base's.
 *
 * daObjKi_Ita_c_classInit / g_profile_KI_ITA are reconstructed (RTTI
 * daObjKi_Ita_c, KI_ITA registry). Retail does not store those spellings.
 *
 * sKiItaResources is the model, collision and CLPS row between
 * this class's RTTI and type-name string.
 */

#include "daObjKi_Ita_c.h"
#include "SpawnInfo.h"
#include "SharedFilePtr.h"

extern "C" daObjFloatBoard_c_Resources sKiItaResources;

daObjKi_Ita_c *daObjKi_Ita_c_classInit() {
    return new daObjKi_Ita_c();
}

extern "C" SpawnInfo<daObjKi_Ita_c> g_profile_KI_ITA = {
    daObjKi_Ita_c_classInit,
    0x003c, /* KI_ITA registry id 60 */
    0x00b8,
    2,
    0,
    0x00250000,
    0x02000000,
    0,
};

int daObjKi_Ita_c::InitResources() {
    return InitResourcesFrom(&sKiItaResources);
}

/* Definitions stay after the last .text function so they do not insert
 * a function into the ROM-ascending run. Construction order is the model
 * handle, then the collision handle. */
/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjKi_Ita_c_AssetId {
    ASSET_KI_ITA_BMD = 0x0641,
    ASSET_KI_ITA_KCL = 0x0642
};

ModelFile gKiItaModelFile(ASSET_KI_ITA_BMD);
ClsnFile gKiItaCollisionFile(ASSET_KI_ITA_KCL);

extern struct CLPS_Block data_ov016_02113bec;
daObjFloatBoard_c_Resources sKiItaResources = {
    &gKiItaModelFile,
    &gKiItaCollisionFile,
    &data_ov016_02113bec,
};

/* CLPS property block for the floating plank: the 'CLPS' tag, the 8-byte
 * stride header with one entry, then the default entries. */
