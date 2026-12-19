//cpp
/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_obj_ks_water_AssetId { ASSET_KS_MIZU_BMD = 0x0689, ASSET_KS_MIZU_KCL = 0x068a };

#include "Sound.h"
/* Production translation unit for ov017/daObjKsWater_c, hand-curated.
 * 7 function(s).
 *
 * The draining water inside the sunken ship (profile KS_MIZU, actor 62).
 * RTTI _ZTI14daObjKsWater_c names daObjKsWater_c; _ZTS;
 * _ZTV address point _ZTV14daObjKsWater_c; g_profile_KS_MIZU.
 * overlay_actors.md: ov017 SHIP_WATER(62). Ugly RTTI name is final.
 *
 * FUNCTION ORDER IS DELIBERATELY THE REVERSE OF THE ROM'S -- mwccarm 2004/b56
 * emits one .text section per function in the REVERSE of source order, so the
 * highest-address ROM function is written FIRST here. Do not reorder. The
 * inline destructor in include/daObjKsWater_c.h emits the retail D1/D0 pair
 * first and emits no D2 body.
 *
 * What stays:
 * - gKsMizuCollisionFile / gKsMizuModelFile KCL / BMD handles; this TU constructs them,
 *   overlay .bss owns them. The BTA file and CLPS block it consumes live in
 *   the stage-map TU d_s_map_ov017.c.
 * - no daPly_c.h.
 * - homeless _ZN10dBgActor_cD2Ev from the inline dtor chain (deadstrip).
 */

#include "daObjKsWater_c.h"
#include "SharedFilePtr.h"
#include "daObjTbox_c.h"
#include "private/BTA_File.h"
#include "sound_data.h"

#define OBJ_KS_WATER_TBOX_STATE_OPEN 2 /* daObjTbox_c::mState: 0 closed, 1 opening, 2 open */
/* Actor IDs, named after the ROM debug name of their profile. */
enum d_a_obj_ks_water_ActorId {
    ACTOR_TREASURE_BOX = 13,
};

struct BMD_File;
struct KCL_File;

extern ClsnFile gKsMizuCollisionFile;
extern ModelFile gKsMizuModelFile;

/* The stage-map TU owns the water's texture animation and collision-property
 * block; this TU consumes them. */
extern BTA_File sObjKsWaterTexAnim;
extern CLPS_Block sObjKsWaterClps;

/* -------------------------------------------------------------------------- */
/* Reconstructed source-style name; exact original SM64DS spelling is not
 * preserved. Historical alias: ShipWater_Spawn.
 *
 * Every instruction the cartridge has here falls out of the one `new`.
 * daObjKsWater_c_classInit loads 0x340 -- the class's own size -- into the header's leaf
 * operator new, then calls dBgActor_c's C2, the store
 * lays down this class's vptr, and dExtAnmTexSRT_c C1 runs on the member
 * at 0x320. The null check is the one `new` itself emits. The implicit
 * constructor is what keeps the intervening construction inlined; declaring
 * a constructor of our own would emit a `bl` the factory does not have. */
daObjKsWater_c *daObjKsWater_c_classInit() {
    return new daObjKsWater_c();
}

/* -------------------------------------------------------------------------- */
int daObjKsWater_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gKsMizuModelFile), 1, -1);
    dExtAnmTexSRT_c::Prepare(*(BMD_File *)gKsMizuModelFile.filePtr, sObjKsWaterTexAnim);
    mTextureTransformer.SetFile(sObjKsWaterTexAnim, ANIM_LOOP, FX32_ONE, 0);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(gKsMizuCollisionFile), mClsnMat, FX32_CONST(1.0), mAngle.y,
                          sObjKsWaterClps);
    mMeshCollider.Enable(this);
    mOriginalPosY = mPos.y;
    return 1;
}

/* -------------------------------------------------------------------------- */
int daObjKsWater_c::Behavior() {
    if (mChestsOpen == 0) {
        int ok = 1;
        dActor_c *p = dActor_c::FindWithActorID(ACTOR_TREASURE_BOX, 0);
        while (p != 0) {
            int state = ((daObjTbox_c *)p)->mState;
            int cond = 1;
            if (state != 1) {
                if (state != OBJ_KS_WATER_TBOX_STATE_OPEN)
                    cond = 0;
            }
            if (cond == 0)
                ok = 0;
            p = dActor_c::FindWithActorID(ACTOR_TREASURE_BOX, p);
        }
        if (ok != 0)
            mChestsOpen = 1;
    } else {
        int d = mOriginalPosY - mPos.y;
        if (d < 0)
            d = -d;
        if (d < FX32_CONST(2350)) {
            mSoundID = Sound::PlayLong(mSoundID, NCS_SEQARC_SCENE, NCS_SE_SCL_WATERLEVEL_UPDOWN, mCamSpacePos, 0);
            mPos.y -= FX32_CONST(5);
        }
    }
    mTextureTransformer.speed = FX32_ONE;
    mTextureTransformer.Advance();
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    return 1;
}

/* -------------------------------------------------------------------------- */
int daObjKsWater_c::Render() {
    mTextureTransformer.Update(mModel.data);
    mModel.Render(0);
    return 1;
}

/* -------------------------------------------------------------------------- */
int daObjKsWater_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    gKsMizuModelFile.Release();
    gKsMizuCollisionFile.Release();
    return 1;
}

/* -------------------------------------------------------------------------- */
/* NOT WRITTEN HERE ON PURPOSE. The inline `~daObjKsWater_c() {}` in the
   header is the whole source of both variants: from an inline body mwcc emits
   D1 and then D0 -- the cartridge's own order -- and no leaf D2. Writing the
   body out of line here instead flips them to D0-before-D1 and the isolation
   step rejects the object.
 */

/* File-scope objects, in __sinit_d_a_obj_ks_water.cpp construction order:
 * the ModelFile, then the ClsnFile. */
ModelFile gKsMizuModelFile(ASSET_KS_MIZU_BMD);
ClsnFile gKsMizuCollisionFile(ASSET_KS_MIZU_KCL);
