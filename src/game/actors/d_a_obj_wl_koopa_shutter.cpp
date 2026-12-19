//cpp
/**
 * Wet-Dry World's Koopa shutter (WL_KOOPA_SHUTTER).
 *
 * InitResources loads the model and collision files into the BSS
 * homes, sets them on the mesh collider, and enables it unless a
 * system state word vetoes; CleanupResources disables the collider
 * and releases both files; Render draws the model.
 *
 * Seven functions, ov026: the D1/D0 pair,
 * the four virtual overrides, and the registry factory
 * daObjWlKoopaShutter_c_classInit last.
 *
 * NOTES:
 * - sObjWlKoopaShutterClps is the unnamed CLPS block this TU feeds SetFile.
 * - gSaveBlock.file.flags1: either of its unnamed bits
 *   0x204 keeps the collider disabled.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjWlKoopaShutter_c_AssetId {
    ASSET_WL_KUPA_SHUTTER_BMD = 0x06d9,
    ASSET_WL_KUPA_SHUTTER_KCL = 0x06da
};

#include "CLPS.h"
#include "SpawnInfo.h"
#include "daObjWlKoopaShutter_c.h"
#include "SharedFilePtr.h"
#include "SaveBlock.h"

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define OBJ_WL_KOOPA_SHUTTER_CLSN_SCALE 0x199
#define OBJ_WL_KOOPA_SHUTTER_SAVE_FLAGS 0x204 /* gSaveBlock.file.flags1 bits (unnamed): while either is set the collider stays disabled; see d_a_obj_bk_killerdai.cpp */

/* BSS file homes (symbols.txt); Init loads them, Cleanup releases them. */
extern ModelFile BowserShutter_ModelFile;
extern ClsnFile BowserShutter_ClsnFile;

/* The shutter's own collision block in the stage-map TU, fed to the mesh
 * collider by InitResources. Its entries are sized there. */
extern CLPS_Block sObjWlKoopaShutterClps;

/* Emission order is ROM order: the destructor pair must stay first.
 * Do not reorder. */
#pragma defer_codegen off

/* One out-of-line definition; mwccarm emits D1 and D0 from it, in that
 * order: its own vptr, then dBgActor_c's inlined, then dBgActor_c's
 * dExtSimpleModel_c and dBgW_KcMbg, then dActor_c. */
daObjWlKoopaShutter_c::~daObjWlKoopaShutter_c() {}

s32 daObjWlKoopaShutter_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    BowserShutter_ModelFile.Release();
    BowserShutter_ClsnFile.Release();
    return 1;
}

s32 daObjWlKoopaShutter_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjWlKoopaShutter_c::Behavior() {
    return 1;
}

s32 daObjWlKoopaShutter_c::InitResources() {
    BMD_File *m = dExtSimpleModel_c::LoadFile(BowserShutter_ModelFile);
    mModel.SetFile(m, 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    {
        KCL_File *k = dBgW_Kc::LoadFile(BowserShutter_ClsnFile);
        mMeshCollider.SetFile(k, mClsnMat, OBJ_WL_KOOPA_SHUTTER_CLSN_SCALE, mAngle.y, sObjWlKoopaShutterClps);
    }
    if (gSaveBlock.file.flags1 & OBJ_WL_KOOPA_SHUTTER_SAVE_FLAGS)
        return 0;
    mMeshCollider.Enable(this);
    return 1;
}

/* Reconstructed source-style name: SM64DS proves daObjWlKoopaShutter_c through
 * RTTI, allocation size, vtable identity, and the WL_KOOPA_SHUTTER registry
 * profile; later EAD lineage supplies classInit. Exact original spelling is
 * not preserved. Historical alias: BowserShutter_Spawn. */
daObjWlKoopaShutter_c *daObjWlKoopaShutter_c_classInit() {
    return new daObjWlKoopaShutter_c();
}

/* The retail initializer constructs the model first, then the collision
 * file. */
ModelFile BowserShutter_ModelFile(ASSET_WL_KUPA_SHUTTER_BMD); /* model */
ClsnFile BowserShutter_ClsnFile(ASSET_WL_KUPA_SHUTTER_KCL);   /* collision */

extern "C" SpawnInfo<daObjWlKoopaShutter_c> g_profile_WL_KOOPA_SHUTTER = {
    daObjWlKoopaShutter_c_classInit,
    91,
    252,
    0x00000000,
    0x00000000,
    0x00000000,
    0x00000000,
    0x00000000};
