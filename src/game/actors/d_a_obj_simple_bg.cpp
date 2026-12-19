//cpp
/* Production translation unit for ov102/daObjSimpleBg_c.
 * 12 function(s). One mesh and one moving
 * collider, shared by the six profiles named in the header. BK_TOWER (actor
 * 0x31) in sublevel 7 does not spawn above y 0xdac000 until star 1 is
 * collected, unless the level was entered for that star.
 *
 * NAME: _ZTS15daObjSimpleBg_c is "15daObjSimpleBg_c";
 * _ZTI reads [__si_class_type_info, that string,
 * _ZTI10dBgActor_c]. The tree previously called the class FortressTower
 * (coined; vtable address only).
 *
 * The out-of-line destructor is the key function, so this TU emits _ZTV/_ZTI/
 * _ZTS. Under `#pragma defer_codegen off` it comes out D1, D0
 * then a D2 the cartridge has no home for (manifest: deadstrip);
 * the same pragma lays .text down in source order, so this file is ROM-ascending.
 *
 * The six daObjSimpleBg_c_classInit_* factories are
 * reconstructed names (RTTI daObjSimpleBg_c, the six registry profiles above);
 * retail does not store them. Historical aliases: RopeBarrier_Spawn
 * (MC_HAZAD), CgStairs_Spawn (MC_DODAI), WarpPipe_Spawn (DOKAN),
 * FortressTower_Spawn (BK_TOWER), RockTriangle_Spawn (KI_HASIRA_DAI),
 * StaticRock_Spawn (KI_IWA). Each factory is `operator new(0x320)` + the
 * inherited dBgActor_c ctor + this class's vtable store -- exactly
 * `new daObjSimpleBg_c()`, since the class has no user-declared constructor
 * of its own. They append here, after InitResources, in ROM order, following
 * the same '#pragma defer_codegen off' source-order emission as the rest of
 * this file (compare src/game/actors/d_a_obj_hatena_block.cpp immediately downstream
 * which has no such pragma and so emits in the reverse of
 * source order -- its classInit block sits at the top of its file instead).
 *
 * The 0xc-stride asset rows are this TU's own .data;
 * only this TU indexes them. The CLPS blocks they name are shared course
 * data in the co-resident overlays, so the pointers bind cross-module.
 *
 * What stays: the class's own _ZTI/_ZTS/profiles/_ZTV.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjSimpleBg_c_AssetId {
    ASSET_OBJ_DOKAN_BMD = 0x0461,
    ASSET_OBJ_DOKAN_KCL = 0x0462,
    ASSET_BK_TOWER_BMD = 0x059d,
    ASSET_BK_TOWER_KCL = 0x059e,
    ASSET_KI_HASIRA_DAI_BMD = 0x063f,
    ASSET_KI_HASIRA_DAI_KCL = 0x0640,
    ASSET_KI_IWA_BMD = 0x0643,
    ASSET_KI_IWA_KCL = 0x0644,
    ASSET_MC_DODAI_BMD = 0x068b,
    ASSET_MC_DODAI_KCL = 0x068c,
    ASSET_MC_HAZAD_BMD = 0x068f,
    ASSET_MC_HAZAD_KCL = 0x0690
};

#include "decl_common.h"
#include "daObjSimpleBg_c.h"
#include "SharedFilePtr.h"
#include "Sublevel.h"

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define OBJ_SIMPLE_BG_CLSN_SCALE 0x199
#define OBJ_SIMPLE_BG_VARIANT_KI_IWA 0 /* mVariant (index of sSimpleBgAssets) of each actor id, set in InitResources */
#define OBJ_SIMPLE_BG_VARIANT_KI_HASIRA_DAI 1
#define OBJ_SIMPLE_BG_VARIANT_BK_TOWER 2
#define OBJ_SIMPLE_BG_VARIANT_DOKAN 3
#define OBJ_SIMPLE_BG_VARIANT_MC_DODAI 4
#define OBJ_SIMPLE_BG_VARIANT_MC_HAZAD 5

/* Actor IDs, named after the ROM debug name of their profile. */
enum daObjSimpleBg_c_ActorId {
    ACTOR_BK_TOWER = 49,
    ACTOR_KI_HASIRA_DAI = 59,
    ACTOR_KI_IWA = 61,
    ACTOR_DOKAN = 298,
    ACTOR_MC_DODAI = 340,
    ACTOR_MC_HAZAD = 341,
};

/* One row of the table, indexed by mVariant. */
struct SimpleBgAssets {
    SharedFilePtr *modelFile;
    SharedFilePtr *clsnFile;
    CLPS_Block *clps;
};
typedef char SimpleBgAssets_size_must_be_0xc[sizeof(SimpleBgAssets) == 0xc ? 1 : -1];

/* The model, KCL and CLPS for each variant. Retail order: KI_IWA,
 * KI_HASIRA_DAI, BK_TOWER, DOKAN, MC_DODAI, MC_HAZAD. */
extern SimpleBgAssets sSimpleBgAssets[6];

/* CLPS blocks the rows above name: shared course data, duplicated at the same
 * address in every overlay that uses the object, so these bind cross-module. */
extern "C" {
extern struct CLPS_Block sKiIwaClpsBlock;
extern struct CLPS_Block sKiHasiraDaiClpsBlock;
extern struct CLPS_Block sBkTowerClpsBlock;
extern struct CLPS_Block gObjDokanClps;
extern struct CLPS_Block sMcDodaiClpsBlock;
extern struct CLPS_Block sMcHazadClpsBlock;
}
extern s8 gCurrentSublevel;
extern u8 gCurrentStarId;
extern u8 gGameMode;

/* local extern: no shared header declares it. */
int IsStarCollectedInCurLevel(int starID);

/* Actor ID 0x31 is BK_TOWER; gGameMode is CURRENT_GAMEMODE
 * (symbols/verified.tsv). These int-returning predicates are what make the
 * ROM materialize 0/1 before testing it. */
static inline int IsBkTower(dActor_c *actor) {
    return actor->actorID == ACTOR_BK_TOWER;
}

static inline int IsGameMode(int mode) {
    return gGameMode == mode;
}

/* ROM order. Do not reorder. */
#pragma defer_codegen off

daObjSimpleBg_c::~daObjSimpleBg_c() {}

int daObjSimpleBg_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    sSimpleBgAssets[mVariant].modelFile->Release();
    sSimpleBgAssets[mVariant].clsnFile->Release();
    return 1;
}

int daObjSimpleBg_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjSimpleBg_c::Behavior() {
    int range = 0;
    switch (actorID) {
    case ACTOR_BK_TOWER:
        range = FX32_CONST(2304);
        break;
    case ACTOR_KI_HASIRA_DAI:
        range = FX32_CONST(1536);
        break;
    case ACTOR_KI_IWA:
        range = FX32_CONST(1536);
        break;
    case ACTOR_DOKAN:
        range = FX32_CONST(1536);
        break;
    case ACTOR_MC_DODAI:
        range = FX32_CONST(768);
        break;
    case ACTOR_MC_HAZAD:
        range = FX32_CONST(768);
        break;
    }
    if (IsGameMode(1)) {
        if (!mMeshCollider.IsEnabled())
            mMeshCollider.Enable(this);
    } else {
        IsClsnInRangeOnScreen(range, 0);
    }
    return 1;
}

int daObjSimpleBg_c::InitResources() {
    u16 id = actorID;
    u8 idx;

    switch (id) {
    case ACTOR_BK_TOWER:
        mVariant = OBJ_SIMPLE_BG_VARIANT_BK_TOWER;
        break;
    case ACTOR_KI_HASIRA_DAI:
        mVariant = OBJ_SIMPLE_BG_VARIANT_KI_HASIRA_DAI;
        break;
    case ACTOR_KI_IWA:
        mVariant = OBJ_SIMPLE_BG_VARIANT_KI_IWA;
        break;
    case ACTOR_DOKAN:
        mVariant = OBJ_SIMPLE_BG_VARIANT_DOKAN;
        break;
    case ACTOR_MC_DODAI:
        mVariant = OBJ_SIMPLE_BG_VARIANT_MC_DODAI;
        break;
    case ACTOR_MC_HAZAD:
        mVariant = OBJ_SIMPLE_BG_VARIANT_MC_HAZAD;
        break;
    }

    idx = mVariant;
    mModel.SetFile(dExtSimpleModel_c::LoadFile(*sSimpleBgAssets[idx].modelFile), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    idx = mVariant;
    if (idx == OBJ_SIMPLE_BG_VARIANT_KI_IWA || idx == OBJ_SIMPLE_BG_VARIANT_BK_TOWER) {
        KCL_File *kcl = dBgW_Kc::LoadFile(*sSimpleBgAssets[idx].clsnFile);
        mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.0), mAngle.y, *sSimpleBgAssets[idx].clps);
    } else {
        KCL_File *kcl = dBgW_Kc::LoadFile(*sSimpleBgAssets[idx].clsnFile);
        mMeshCollider.SetFile(kcl, mClsnMat, OBJ_SIMPLE_BG_CLSN_SCALE, mAngle.y, *sSimpleBgAssets[idx].clps);
    }

    if (IsBkTower(this) && gCurrentSublevel == SUBLEVEL_BATTAN_KING_MAP) {
        if (gCurrentStarId == 1 || IsStarCollectedInCurLevel(1) == 0) {
            if (mPos.y >= FX32_CONST(3500))
                return 0;
        }
    }
    return 1;
}

daObjSimpleBg_c *daObjSimpleBg_c_classInit_MC_HAZAD() {
    return new daObjSimpleBg_c();
}

daObjSimpleBg_c *daObjSimpleBg_c_classInit_MC_DODAI() {
    return new daObjSimpleBg_c();
}

daObjSimpleBg_c *daObjSimpleBg_c_classInit_DOKAN() {
    return new daObjSimpleBg_c();
}

daObjSimpleBg_c *daObjSimpleBg_c_classInit_BK_TOWER() {
    return new daObjSimpleBg_c();
}

daObjSimpleBg_c *daObjSimpleBg_c_classInit_KI_HASIRA_DAI() {
    return new daObjSimpleBg_c();
}

daObjSimpleBg_c *daObjSimpleBg_c_classInit_KI_IWA() {
    return new daObjSimpleBg_c();
}

/* Retail construction order. mwcc emits __sinit_d_a_obj_simple_bg.cpp from these. */
ModelFile gKiIwaModelFile(ASSET_KI_IWA_BMD);
ModelFile gKiHasiraDaiModelFile(ASSET_KI_HASIRA_DAI_BMD);
ModelFile gBkTowerModelFile(ASSET_BK_TOWER_BMD);
ModelFile gdaObjSimpleBgObjDokanModelFile(ASSET_OBJ_DOKAN_BMD);
ModelFile gMcDodaiModelFile(ASSET_MC_DODAI_BMD);
ModelFile gMcHazadModelFile(ASSET_MC_HAZAD_BMD);
ClsnFile gKiIwaCollisionFile(ASSET_KI_IWA_KCL);
ClsnFile gKiHasiraDaiCollisionFile(ASSET_KI_HASIRA_DAI_KCL);
ClsnFile gBkTowerCollisionFile(ASSET_BK_TOWER_KCL);
ClsnFile gObjDokanCollisionFile(ASSET_OBJ_DOKAN_KCL);
ClsnFile gMcDodaiCollisionFile(ASSET_MC_DODAI_KCL);
ClsnFile gMcHazadCollisionFile(ASSET_MC_HAZAD_KCL);

/* Per-variant asset rows, in registry order. The interior labels
   sSimpleBgCollisionColumn and sSimpleBgClpsColumn name the first row's
   collision and CLPS words. */
SimpleBgAssets sSimpleBgAssets[6] = {
    {&gKiIwaModelFile, &gKiIwaCollisionFile, &sKiIwaClpsBlock},
    {&gKiHasiraDaiModelFile, &gKiHasiraDaiCollisionFile, &sKiHasiraDaiClpsBlock},
    {&gBkTowerModelFile, &gBkTowerCollisionFile, &sBkTowerClpsBlock},
    {&gdaObjSimpleBgObjDokanModelFile, &gObjDokanCollisionFile, &gObjDokanClps},
    {&gMcDodaiModelFile, &gMcDodaiCollisionFile, &sMcDodaiClpsBlock},
    {&gMcHazadModelFile, &gMcHazadCollisionFile, &sMcHazadClpsBlock},
};
