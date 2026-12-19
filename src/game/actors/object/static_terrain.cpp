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

#include "game/game_decls.h"
#include "game/actors/object/static_terrain.h"
#include "engine/file/shared_file_ref.h"
#include "game/stage/area_ids.h"

#define OBJ_SIMPLE_BG_CLSN_SCALE 0x199
#define OBJ_SIMPLE_BG_VARIANT_KI_IWA 0
#define OBJ_SIMPLE_BG_VARIANT_KI_HASIRA_DAI 1
#define OBJ_SIMPLE_BG_VARIANT_BK_TOWER 2
#define OBJ_SIMPLE_BG_VARIANT_DOKAN 3
#define OBJ_SIMPLE_BG_VARIANT_MC_DODAI 4
#define OBJ_SIMPLE_BG_VARIANT_MC_HAZAD 5

enum daObjSimpleBg_c_ActorId {
    ACTOR_BK_TOWER = 49,
    ACTOR_KI_HASIRA_DAI = 59,
    ACTOR_KI_IWA = 61,
    ACTOR_DOKAN = 298,
    ACTOR_MC_DODAI = 340,
    ACTOR_MC_HAZAD = 341,
};

struct SimpleBgAssets {
    SharedFilePtr *modelFile;
    SharedFilePtr *clsnFile;
    CLPS_Block *clps;
};
typedef char SimpleBgAssets_size_must_be_0xc[sizeof(SimpleBgAssets) == 0xc ? 1 : -1];

extern SimpleBgAssets sSimpleBgAssets[6];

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

int IsStarCollectedInCurLevel(int starID);

static inline int IsBkTower(dActor_c *actor) {
    return actor->actorID == ACTOR_BK_TOWER;
}

static inline int IsGameMode(int mode) {
    return gGameMode == mode;
}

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

SimpleBgAssets sSimpleBgAssets[6] = {
    {&gKiIwaModelFile, &gKiIwaCollisionFile, &sKiIwaClpsBlock},
    {&gKiHasiraDaiModelFile, &gKiHasiraDaiCollisionFile, &sKiHasiraDaiClpsBlock},
    {&gBkTowerModelFile, &gBkTowerCollisionFile, &sBkTowerClpsBlock},
    {&gdaObjSimpleBgObjDokanModelFile, &gObjDokanCollisionFile, &gObjDokanClps},
    {&gMcDodaiModelFile, &gMcDodaiCollisionFile, &sMcDodaiClpsBlock},
    {&gMcHazadModelFile, &gMcHazadCollisionFile, &sMcHazadClpsBlock},
};
