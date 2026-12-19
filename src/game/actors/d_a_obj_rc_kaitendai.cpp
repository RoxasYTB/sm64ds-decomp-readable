//cpp
/**
 * Rainbow Ride's spinning disc.
 *
 * No fields. InitResources / CleanupResources hand this overlay's
 * model and collision files to daObjKaitendai_c's shared ov002
 * helpers. Start angle is sRcKaitendaiSpinStep, or
 * sRcKaitendaiReverseSpinStep when param1's low byte is 1.
 *
 * daObjRc_Kaitendai_c_classInit is reconstructed (RTTI
 * daObjRc_Kaitendai_c, RC_KAITEN registry). Retail does not store
 * that spelling.
 *
 * Notes:
 * - The two start-angle slots sRcKaitendaiSpinStep / sRcKaitendaiReverseSpinStep and the CLPS block
 *   sObjRcKaitendaiClps are defined here.
 * - g_profile_RC_KAITEN lives outside this TU.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_obj_rc_kaitendai_AssetId { ASSET_RC_KAITEN_BMD = 0x06a7, ASSET_RC_KAITEN_KCL = 0x06a8 };

#include "daObjRc_Kaitendai_c.h"
#include "SharedFilePtr.h"

#include "ResourceDescriptor.h"

#define OBJ_RC_KAITENDAI_VARIANT_MASK 0xff /* param1's low byte picks the spin step; 1 selects the reverse one */
/* The spinning disc's floor and wall pair. */
extern CLPS_Block sObjRcKaitendaiClps;

/* Start angles: the ordinary disc, and the variant param1's low byte selects.
   Retail gives each one a 4-byte data slot; the tail halfword is zero. */
s16 sRcKaitendaiSpinStep[2] = {0x138};
s16 sRcKaitendaiReverseSpinStep[2] = {-0x270};

extern ResourceDescriptor sRcKaitendaiResources;

daObjRc_Kaitendai_c *daObjRc_Kaitendai_c_classInit() {
    return new daObjRc_Kaitendai_c();
}

s32 daObjRc_Kaitendai_c::InitResources() {
    s16 angle = sRcKaitendaiSpinStep[0];
    if ((param1 & OBJ_RC_KAITENDAI_VARIANT_MASK) == 1)
        angle = sRcKaitendaiReverseSpinStep[0];
    return InitResourcesFrom(&sRcKaitendaiResources, angle);
}

s32 daObjRc_Kaitendai_c::CleanupResources() {
    return CleanupResourcesFrom(&sRcKaitendaiResources);
}

/* The two resource handles (model file 0x6a7, collision file 0x6a8), in the
 * retail initializer's construction order: mwcc emits
 * __sinit_d_a_obj_rc_kaitendai.cpp from these definitions. No function
 * uses them directly; the descriptor sRcKaitendaiResources points at them. */
ModelFile gRcKaitenModelFile(ASSET_RC_KAITEN_BMD);
ClsnFile gRcKaitenCollisionFile(ASSET_RC_KAITEN_KCL);

ResourceDescriptor sRcKaitendaiResources = {
    &gRcKaitenModelFile,
    &gRcKaitenCollisionFile,
    &sObjRcKaitendaiClps,
};
