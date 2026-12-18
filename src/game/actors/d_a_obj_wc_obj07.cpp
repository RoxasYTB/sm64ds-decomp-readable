//cpp
/**
 * Wet-Dry World's spinning disc.
 *
 * No fields. InitResources / CleanupResources hand this overlay's
 * model and collision files to daObjKaitendai_c's shared ov002
 * helpers, plus a starting angle at sWcObj07SpinStep.
 * InitResourcesFrom types the slots as SharedFilePtr *m[2]
 * and CLPS_Block *clps.
 *
 * daObjWc_Obj07_c_classInit is reconstructed (RTTI daObjWc_Obj07_c,
 * WC_UKISIMA registry). Retail does not store that spelling.
 *
 * The CLPS block is sObjWcObj07Clps, defined in the stage-map TU
 * (d_s_map_ov029.c). The start-angle slot sWcObj07SpinStep sits 4 bytes before
 * this class's typeinfo at _ZTI15daObjWc_Obj07_c.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_obj_wc_obj07_AssetId { ASSET_WC_OBJ07_BMD = 0x06d7, ASSET_WC_OBJ07_KCL = 0x06d8 };

#include "SpawnInfo.h"
#include "daObjWc_Obj07_c.h"
#include "SharedFilePtr.h"

#include "ResourceDescriptor.h"

extern CLPS_Block sObjWcObj07Clps;

extern ModelFile gWcObj07ModelFile;
extern ClsnFile gWcObj07CollisionFile;

ResourceDescriptor sWcObj07Resources = {
    &gWcObj07ModelFile,
    &gWcObj07CollisionFile,
    &sObjWcObj07Clps,
};

/* The starting angle InitResourcesFrom feeds its rotation clamp. Retail gives
   it a 4-byte data slot; the tail halfword is zero. */
s16 sWcObj07SpinStep[2] = {0x444};

daObjWc_Obj07_c *daObjWc_Obj07_c_classInit() {
    return new daObjWc_Obj07_c();
}

s32 daObjWc_Obj07_c::InitResources() {
    return InitResourcesFrom(&sWcObj07Resources, sWcObj07SpinStep[0]);
}

s32 daObjWc_Obj07_c::CleanupResources() {
    return CleanupResourcesFrom(&sWcObj07Resources);
}

/* The static-init globals -- mwcc emits __sinit_d_a_obj_wc_obj07.cpp
   from these: one ctor veneer plus destructor registration per handle. */
ModelFile gWcObj07ModelFile(ASSET_WC_OBJ07_BMD);
ClsnFile gWcObj07CollisionFile(ASSET_WC_OBJ07_KCL);

extern "C" SpawnInfo<daObjWc_Obj07_c> g_profile_WC_UKISIMA = {
    daObjWc_Obj07_c_classInit, 94, 270, 0x00000002, 0x00000000, 0x00110000, 0x01c20000, 0x00640000};
