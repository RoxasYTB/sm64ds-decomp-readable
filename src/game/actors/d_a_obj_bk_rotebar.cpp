//cpp
/**
 * Whomp's Fortress rotating bar.
 *
 * Pauses 0x3c frames, then turns in yaw until a half turn
 * (mPrevAngle.y & 0x7fff == 0) and pauses again.
 *
 * daObjBk_Rotebar_c_classInit is reconstructed (RTTI
 * daObjBk_Rotebar_c, BK_ROTEBAR registry). Retail does not store
 * that spelling.
 *
 * S41: RTTI daObjBk_Rotebar_c; D1 daObjBk_Rotebar_c::~daObjBk_Rotebar_c size 0x44, D0 daObjBk_Rotebar_c::~daObjBk_Rotebar_c size 0x58;
 * inline dtor in daObjBk_Rotebar_c.h declared first emits D1 then D0, no D2.
 *
 * Notes:
 * - gBkRotebarCollisionFile / gBkRotebarModelFile are this overlay's KCL/BMD handles.
 * - sObjBkRotebarClps is the CLPS block in overlay .data this TU does
 *   not own.
 * - g_profile_BK_ROTEBAR lives outside this TU (S14).
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_obj_bk_rotebar_AssetId { ASSET_BK_ROTEBAR_BMD = 0x059b, ASSET_BK_ROTEBAR_KCL = 0x059c };

#include "daObjBk_Rotebar_c.h"
#include "SharedFilePtr.h"
#include "dBgW.h"
#include "Sound.h"
#include "math/CalcLib.h"
#include "sound_data.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_BK_ROTEBAR_INIT_RESOURCES_PAUSE_TIMER_FRAMES 60
#define OBJ_BK_ROTEBAR_BEHAVIOR_PAUSE_TIMER_FRAMES 60

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define OBJ_BK_ROTEBAR_CLSN_SCALE 0x199
#define OBJ_BK_ROTEBAR_HALF_TURN_MASK 0x7fff /* mPrevAngle.y & this is 0 at every half turn, where the bar pauses */

struct KCL_File;
struct CLPS_Block;

extern ClsnFile gBkRotebarCollisionFile;  /* collision KCL */
extern ModelFile gBkRotebarModelFile; /* bar BMD */
extern struct CLPS_Block sObjBkRotebarClps;

daObjBk_Rotebar_c *daObjBk_Rotebar_c_classInit() {
    return new daObjBk_Rotebar_c();
}

s32 daObjBk_Rotebar_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gBkRotebarModelFile), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    KCL_File *kcl = dBgW_Kc::LoadFile(gBkRotebarCollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat, OBJ_BK_ROTEBAR_CLSN_SCALE, mAngle.y, sObjBkRotebarClps);

    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);

    mPauseTimer = OBJ_BK_ROTEBAR_INIT_RESOURCES_PAUSE_TIMER_FRAMES;
    return 1;
}

s32 daObjBk_Rotebar_c::Behavior() {
    if (DecIfAbove0_Byte(&mPauseTimer) == 0) {
        mPrevAngle.y += DEG(1.40625);
        mAngle.y = mPrevAngle.y;
        mTurnSound = Sound::PlayLong(mTurnSound, NCS_SEQARC_SCENE, NCS_SE_SCL_CONVEYOR, mCamSpacePos, 0);
        if ((mPrevAngle.y & OBJ_BK_ROTEBAR_HALF_TURN_MASK) == 0)
            mPauseTimer = OBJ_BK_ROTEBAR_BEHAVIOR_PAUSE_TIMER_FRAMES;
    }

    UpdateModelPosAndRotY();
    mMeshCollider.SetClipRadius(FX32_CONST(800));
    if (IsClsnInRange(FX32_CONST(800), 0))
        UpdateClsnPosAndRot();

    return 1;
}

s32 daObjBk_Rotebar_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjBk_Rotebar_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();

    gBkRotebarModelFile.Release();
    gBkRotebarCollisionFile.Release();
    return 1;
}

/* -------------------------------------------------------------------------- */
/* NOT WRITTEN HERE ON PURPOSE. The destructor body is INLINE in
 * include/daObjBk_Rotebar_c.h and declared FIRST. Two measurements force that:
 *   - out of line, mwcc emits D0 ahead of D1 and the cartridge has D1 first,
 *     which rombuild refuses outright;
 *   - out of line it also emits the D2 base-object variant, which the ROM
 *     never carried.
 * Declaring it first is what makes this TU the vtable's home, so _ZTV and the
 * RTTI pair land here rather than in whichever other TU happens to name them.
 *
 * Both bodies are short because the chain is short: this class's vptr store,
 * then dBgActor_c's -- inlined, its destructor is defined in its class body --
 * then dBgActor_c's Model and dBgW_KcMbg, then dActor_c. This class adds no
 * member with a destructor of its own. D0's trailing deallocation is the
 * inherited inline operator delete, which is why nothing here names a heap.
 */

/* The ROM's initializer constructs the model handle with file ID 1435 and
 * the collision handle with file ID 1436, registering a destructor node for
 * each. mwcc emits __sinit_d_a_obj_bk_rotebar.cpp from these definitions. */
ModelFile gBkRotebarModelFile(ASSET_BK_ROTEBAR_BMD);
ClsnFile gBkRotebarCollisionFile(ASSET_BK_ROTEBAR_KCL);
