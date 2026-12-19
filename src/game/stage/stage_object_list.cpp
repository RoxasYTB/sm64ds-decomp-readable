#include "game/cutscene/cutscene_script.h"
#include "game/game_mode.h"
#include "game/actor/profile_ids.h"
#include "game/game_decls.h"

#include "game/stage/course_overlay.h"
#include "game/stage/stage_scene.h"
#include "game/actor/game_actor.h"
#include "game/player/player_actor.h"
#include "game/camera/camera.h"
#include "engine/collision/terrain_world.h"
#include "engine/path/path_cursor.h"
#include "engine/math/vector3_s16.h"
#include "engine/save/save_file.h"

#define OBJ_CATEGORY_MASK             0x1f
#define OBJ_STAR_FILTER_MASK          7
#define OBJ_SIMPLE_ID_MASK            0x1ff
#define OBJ_SIMPLE_ID_MINIMAP_CHANGE  0x1ff
#define OBJ_MINIMAP_AREA_MASK         15
#define DOOR_TYPE_MASK                0x1f
#define ENTRANCE_AREA_MASK            7
#define ENTRANCE_CAMERA_MASK          15
#define ENTRANCE_CAMERA_DEFAULT       15
#define ENTRANCE_KIND_MASK            15
#define NUM_ENTRANCE_KINDS            19

extern "C" {
extern fBase_c *gCurrentScene;

extern u8 gNumPlayers;
extern u8 gCurrentStarId;
extern u8 gLocalPlayerId;
extern u8 gGameMode;
extern dCamera_c *gCamera;
extern void *gUnusedType13Objs;
extern daPly_c *gPlayers[];
extern u8 gSessionSlotPresent[];
extern unsigned int gStarCameraSettings;
extern u8 gPlayerCharacters[];

extern s16 sNextDeathTableID;

s8 sEntranceWipes[] = {
    -1, 5, 5, 6, 5, 5, -1, -1, 5, 5, -1, 5, 5, 5, 6, 0, 0, 0, 0, 0,
};

u8 sDoorVariants[] = {
    0, 0, 1, 2, 4, 6, 7, 8, 14, 0, 1, 2, 3, 3, 5, 15, 16, 17, 18, 9, 10, 11, 12, 13,
};

u16 sDoorActorIds[] = {
    PROFILE_CH_ROOM,
    PROFILE_DOOR,
    PROFILE_DOOR,
    PROFILE_DOOR,
    PROFILE_DOOR,
    PROFILE_DOOR,
    PROFILE_DOOR,
    PROFILE_DOOR,
    PROFILE_DOOR,
    PROFILE_STAR_GATE,
    PROFILE_STAR_GATE,
    PROFILE_STAR_GATE,
    PROFILE_STAR_GATE,
    PROFILE_DOOR,
    PROFILE_DOOR,
    PROFILE_DOOR,
    PROFILE_DOOR,
    PROFILE_DOOR,
    PROFILE_DOOR,
    PROFILE_DOOR,
    PROFILE_DOOR,
    PROFILE_DOOR,
    PROFILE_DOOR,
    PROFILE_DOOR,
};

u16 sObjToActorIdTable[] = {
    PROFILE_PLAYER,
    PROFILE_EWB_ICE_A,
    PROFILE_EWB_ICE_B,
    PROFILE_EWB_ICE_C,
    PROFILE_EWM_ICE_BLOCK,
    0x0ae,
    PROFILE_EMM_YUKA,
    PROFILE_UPDOWN_LIFT,
    PROFILE_HS_UPDOWN_LIFT,
    PROFILE_PATH_LIFT,
    PROFILE_WANWAN,
    PROFILE_CAMERA_TAG,
    PROFILE_SEESAW,
    PROFILE_IRONBALL,
    PROFILE_GORO_ROCK,
    PROFILE_KURIBO,
    PROFILE_KURIBO_S,
    PROFILE_KURIBO_L,
    PROFILE_KURIKING,
    PROFILE_BOMBHEI,
    PROFILE_RED_BOMBHEI,
    PROFILE_NOKONOKO,
    PROFILE_NOKONOKO_S,
    PROFILE_BLOCK_L,
    PROFILE_DP_BLOCK_L,
    PROFILE_SW_BLOCK_L,
    PROFILE_POWER_UP_ITEM,
    PROFILE_HATENA_SWITCH,
    PROFILE_BLOCK_S,
    PROFILE_CANNON_SHUTTER,
    PROFILE_HATENA_BLOCK,
    PROFILE_ITEM_BLOCK,
    PROFILE_VS_ITEM_BLOCK,
    PROFILE_CAP_BLOCK_M,
    PROFILE_CAP_BLOCK_W,
    PROFILE_CAP_BLOCK_L,
    PROFILE_PILE,
    PROFILE_COIN,
    PROFILE_RED_COIN,
    PROFILE_BLUE_COIN,
    PROFILE_KOOPA,
    PROFILE_TREE,
    PROFILE_PICTURE_GATE,
    PROFILE_HANSWITCH,
    PROFILE_STAR_SWITCH,
    PROFILE_SWITCHDOOR,
    PROFILE_CV_SHUTTER,
    PROFILE_CV_NEWS_LIFT,
    PROFILE_WANWAN2,
    PROFILE_ONEUPKINOKO,
    PROFILE_CANNON,
    PROFILE_WANWAN_SHUTTER,
    PROFILE_WATERBOMB,
    PROFILE_SBIRD,
    PROFILE_FISH,
    PROFILE_BUTTERFLY,
    PROFILE_BOMBKING,
    PROFILE_SNOWMAN,
    PROFILE_PIANO,
    PROFILE_PAKUN,
    PROFILE_STAR_CAMERA,
    PROFILE_STAR,
    PROFILE_SILVER_STAR,
    PROFILE_STARBASE,
    PROFILE_BATAN,
    PROFILE_BATANKING,
    PROFILE_DOSUN,
    PROFILE_TERESA,
    PROFILE_BOSS_TERESA,
    PROFILE_ICON_TERESA,
    PROFILE_KAIDAN,
    PROFILE_BOOKSHELF,
    PROFILE_MERRYGOROUND,
    PROFILE_TERESAPIT,
    PROFILE_PL_CLOSET,
    PROFILE_KANBAN,
    PROFILE_TATEFUDA,
    PROFILE_ICE_BOARD,
    PROFILE_WAKAME,
    PROFILE_HEART,
    PROFILE_KINOPIO,
    PROFILE_PEACH_PRINCESS,
    PROFILE_KOOPA2BG,
    PROFILE_KOOPA3BG,
    PROFILE_SHELL,
    PROFILE_SHARK,
    PROFILE_CT_MECHA01,
    PROFILE_CT_MECHA02,
    PROFILE_CT_MECHA03,
    PROFILE_CT_MECHA04L,
    PROFILE_CT_MECHA04S,
    PROFILE_CT_MECHA05,
    PROFILE_CT_MECHA06,
    PROFILE_CT_MECHA07,
    PROFILE_CT_MECHA08A,
    PROFILE_CT_MECHA08B,
    PROFILE_CT_MECHA09,
    PROFILE_CT_MECHA10,
    PROFILE_CT_MECHA11,
    0x079,
    PROFILE_CT_MECHA12S,
    PROFILE_DP_BROCK,
    PROFILE_DP_LIFT,
    PROFILE_DL_PYRAMID,
    PROFILE_DL_PYRAMID_DUMMY,
    0x059,
    PROFILE_WL_SUBMARINE,
    PROFILE_WL_KOOPA_SHUTTER,
    PROFILE_RC_DORIFU,
    PROFILE_RC_RIFT01,
    PROFILE_RC_HANE,
    PROFILE_RC_TIKUWA,
    PROFILE_RC_BURANKO,
    PROFILE_RC_SEESAW,
    PROFILE_RC_KAITEN,
    PROFILE_RC_GURUGURU,
    PROFILE_SL_ICEBLOCK,
    PROFILE_HM_MARUTA,
    0x068,
    PROFILE_TT_WATER,
    PROFILE_TD_FUTA,
    PROFILE_TD_WATER,
    PROFILE_WC_UKISIMA,
    PROFILE_WC_OBJ01,
    PROFILE_WC_OBJ02,
    PROFILE_WC_OBJ03,
    PROFILE_WC_OBJ04,
    PROFILE_WC_OBJ05,
    PROFILE_WC_OBJ06,
    PROFILE_WC_MIZU,
    PROFILE_FL_MARUTA,
    PROFILE_FL_RING,
    PROFILE_FL_GURA,
    PROFILE_FL_LONDON,
    PROFILE_FL_BLOCK,
    PROFILE_FL_UKIYUKA,
    PROFILE_FL_UKIYUKA_L,
    PROFILE_FL_SEESAW,
    PROFILE_FL_KOMA_D,
    PROFILE_FL_KOMA_U,
    PROFILE_FL_UKI_KI,
    PROFILE_FL_KUZURE,
    PROFILE_FM_BATTAN,
    PROFILE_LAVA,
    PROFILE_WATERFALL,
    PROFILE_MANTA,
    PROFILE_SPIDER,
    PROFILE_TOGEZO,
    PROFILE_JUGEM,
    PROFILE_GAMAGUCHI,
    PROFILE_EYEKUN,
    PROFILE_EYEKUN_BOSS,
    PROFILE_BATTA_BLOCK,
    PROFILE_BIRIKYU,
    PROFILE_HM_BASKET,
    PROFILE_MONKEY_THIEF,
    PROFILE_MONKEY_STAR,
    PROFILE_PENGUIN_BABY,
    PROFILE_PENGUIN_MOTHER,
    PROFILE_PENGUIN_DEFENDER,
    PROFILE_PENGUIN_RACER,
    PROFILE_KERONPA,
    PROFILE_BIG_SNOWMAN,
    PROFILE_BIG_SNOWMAN_HEAD,
    PROFILE_BIG_SNOWMAN_BODY,
    PROFILE_SNOWMAN_BREATH,
    PROFILE_PUKUPUKU,
    PROFILE_CLOCK_SHORT,
    PROFILE_CLOCK_LONG,
    PROFILE_CLOCK_HURIKO,
    PROFILE_MENBO,
    PROFILE_CASKET,
    PROFILE_HYUHYU,
    PROFILE_BOMB_SEESAW,
    PROFILE_KM1_SEESAW,
    0x086,
    PROFILE_KM1_UKISHIMA,
    PROFILE_KM1_KURUMAJIKU,
    PROFILE_KM1_DERU,
    PROFILE_KI_FUNE,
    PROFILE_KI_FUNE_UP,
    PROFILE_KI_HASIRA,
    PROFILE_KI_HASIRA_DAI,
    PROFILE_KI_ITA,
    PROFILE_KI_IWA,
    PROFILE_KS_MIZU,
    PROFILE_DOKAN,
    PROFILE_YAJIRUSI_L,
    PROFILE_YAJIRUSI_R,
    PROFILE_PROPELLER_HEYHO,
    PROFILE_KILLER,
    PROFILE_KB1_BILLBOARD,
    PROFILE_HS_MOON,
    PROFILE_HS_STAR,
    PROFILE_HS_Y_STAR,
    PROFILE_HS_B_STAR,
    PROFILE_BK_BILLBOARD,
    PROFILE_BK_KILLER_DAI,
    PROFILE_BK_BOTAOSI,
    PROFILE_BK_DOWN_B,
    PROFILE_BK_FUTA,
    PROFILE_BK_KABE01,
    PROFILE_BK_KABE00,
    PROFILE_BK_TOWER,
    PROFILE_BK_UKISIMA,
    PROFILE_BK_ROTEBAR,
    PROFILE_BK_LIFT01,
    PROFILE_BK_DOSSUNBAR_S,
    PROFILE_BK_DOSSUNBAR_L,
    PROFILE_BK_TRANSBAR,
    PROFILE_TH_DOWN_B,
    PROFILE_KM2_KUZURE,
    PROFILE_KM2_AGARU,
    PROFILE_KM2_GURA,
    PROFILE_KM2_AMI_BOU,
    PROFILE_KM2_YOKOSEESAW,
    PROFILE_KM2_SUSUMU,
    PROFILE_KM2_UKISHIMA,
    PROFILE_KM2_RIFUT02,
    PROFILE_KM2_RIFUT01,
    PROFILE_KM2_NOBIRU,
    PROFILE_KM3_SEESAW,
    PROFILE_KM3_YOKOSEESAW,
    PROFILE_KM3_KURUMAJIKU,
    PROFILE_KM3_DORIFU,
    PROFILE_KM3_DERU01,
    PROFILE_KM3_DERU02,
    0x09c,
    PROFILE_C0_SWITCH,
    PROFILE_SM_LIFT,
    PROFILE_PROPELLER_HEYHO_FIRE,
    PROFILE_UDLIFT_TERESA,
    PROFILE_UDLIFT,
    PROFILE_RC_RIFT02,
    0x0e4,
    PROFILE_KM3_LIFT,
    PROFILE_KIRAI,
    PROFILE_MIP,
    PROFILE_OBJ_MIP_KEY,
    PROFILE_OWL,
    PROFILE_DONKETU,
    PROFILE_BOSS_DONKETU,
    PROFILE_ONIMASU,
    PROFILE_BAR,
    PROFILE_C_JUGEM,
    PROFILE_PUSHBLOCK,
    PROFILE_FL_AMILIFT,
    PROFILE_YUREI_MUCHO,
    PROFILE_CHOROPU,
    PROFILE_CHORO_ROCK,
    PROFILE_BASABASA,
    PROFILE_POPOI,
    PROFILE_JANGO,
    PROFILE_SANBO,
    PROFILE_OBJ_MARIO_CAP,
    PROFILE_FL_PUZZLE,
    PROFILE_FL_COIN,
    PROFILE_DOSSY,
    PROFILE_DOSSY_CAP,
    PROFILE_HUWAHUWA,
    PROFILE_SLIDE_BOX,
    PROFILE_MORAY,
    PROFILE_OBJ_KUMO,
    PROFILE_OBJ_SHELL,
    PROFILE_OBJ_RED_FIRE,
    PROFILE_OBJ_BLUE_FIRE,
    PROFILE_OBJ_FLAMETHROWER,
    PROFILE_KINOKO_CREATE_TAG,
    PROFILE_KINOKO_TAG,
    PROFILE_BLK_OKINOKO_TAG,
    PROFILE_BLK_SKINOKO_TAG,
    PROFILE_BLK_GNSHELL_TAG,
    PROFILE_BLK_SLVSTAR_TAG,
    0x024,
    PROFILE_C1_HIKARI,
    PROFILE_C1_PEACH,
    PROFILE_RC_CARPET,
    PROFILE_OBJ_KEY,
    PROFILE_LAST_STAR,
    PROFILE_IWANTE,
    PROFILE_HANACHAN,
    PROFILE_RACE_NOKO,
    PROFILE_RACE_FLAG,
    PROFILE_T_BASKET,
    PROFILE_BLOCK_LL,
    PROFILE_ICE_BLOCK_LL,
    PROFILE_SHOOT_BOOK,
    PROFILE_KILLER_BOOK,
    PROFILE_BOOK_GENERATOR,
    PROFILE_BOOK_SWITCH,
    PROFILE_ICE_DONKETU,
    PROFILE_KING_DONKETU,
    PROFILE_TREASURE_BOX,
    PROFILE_MC_WATER,
    PROFILE_CHAIR,
    0x153,
    PROFILE_MC_DODAI,
    PROFILE_MC_HAZAD,
    PROFILE_MC_FLAG,
    PROFILE_DONKAKU,
    PROFILE_DONGURU,
    PROFILE_HOLHEI,
    PROFILE_SCALEUP_KINOKO,
    PROFILE_C0_WATER,
    PROFILE_SECRET_COIN,
    PROFILE_BC_SWITCH,
    PROFILE_OBJ_NUMBER,
    PROFILE_BUBBLE,
    PROFILE_STAR_CREATE,
    PROFILE_SLIDER_MANAGER,
    PROFILE_OBJ_VOLCANO_CANNON,
    PROFILE_WATER_RING,
    PROFILE_FIREPAKUN,
    PROFILE_FIREPAKUN_S,
    PROFILE_PAKUN2,
    PROFILE_ENEMY_SWITCH,
    PROFILE_ENEMY_CREATE,
    PROFILE_WATER_HAKIDASI,
    PROFILE_WATER_TATUMAKI,
    PROFILE_WATER_SUIKOMI,
    PROFILE_TORNADO,
    PROFILE_FIRERING,
    PROFILE_LUIGI,
    PROFILE_SET_SE,
    PROFILE_MUGEN_BGM,
    PROFILE_SOUND_OBJ,
};
}

void SetMinimapScaleObjs(short *entries, int count);
void SetMinimapTileObjs(unsigned short *entries, int count);
void SetFogObjs(char *entries, int count);
void SetTeleportDestObjs(void *entries, s32 count);
void SetViewObjs(void *entries, s32 count);
void StartEntranceFaderWipe(int index);
extern "C" {
struct KCL_File;
void *LoadFile(int handle);
}

typedef void (*ObjectLoader)(LVL_Overlay::ObjSubTable &table, s8 areaID, u32 param);

static inline int IsGameMode(int mode) {
    return gGameMode == mode;
}

static inline int IntroAllowed() {
    return IsGameMode(GAME_MODE_ADVENTURE) &&
           (gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) == 0;
}

void LoadSimpleObjects(LVL_Overlay::ObjSubTable &table, s8 areaID, u32 param) {
    LVL_Overlay::SimpleEntry *entry = (LVL_Overlay::SimpleEntry *)table.entries;
    for (int objectIndex = 0; objectIndex < table.count; objectIndex++, entry++) {
        Vector3 position(entry->x << 12, entry->y << 12, entry->z << 12);
        u16 actorIndex = entry->raw & OBJ_SIMPLE_ID_MASK;
        int actorParam = entry->raw >> 9;
        if (actorIndex == OBJ_SIMPLE_ID_MINIMAP_CHANGE) {
            LoadMinimapChangeObject(areaID, position.y, actorParam & OBJ_MINIMAP_AREA_MASK);
        } else {
            dActor_c::Spawn(sObjToActorIdTable[actorIndex], actorParam, position, 0, areaID,
                            sNextDeathTableID++);
        }
    }
}

void LoadStandardObjects(LVL_Overlay::ObjSubTable &table, s8 areaID, u32 param) {
    LVL_Overlay::StandardEntry *entry = (LVL_Overlay::StandardEntry *)table.entries;
    for (int objectIndex = 0; objectIndex < table.count; objectIndex++, entry++) {
        u32 actorID = sObjToActorIdTable[entry->raw];
        Vector3 position(entry->x << 12, entry->y << 12, entry->z << 12);
        dActor_c::Spawn(actorID, entry->param, position, (const Vector3_16 *)&entry->rot, areaID,
                        sNextDeathTableID++);
    }
}

void LoadEntranceObjects(LVL_Overlay::ObjSubTable &table, s8 areaID, u32 entranceIndex) {
    u32 entranceKind;
    LVL_Overlay::StandardEntry *entry = (LVL_Overlay::StandardEntry *)table.entries;
    entry->SetEntranceObjs(table.count);
    entry += entranceIndex;
    entranceKind = 0;
    int cameraParam = ENTRANCE_CAMERA_DEFAULT;

    for (u8 playerIndex = 0; playerIndex < gNumPlayers; entry++, playerIndex++) {
        Vector3 pos(entry->x << 12, entry->y << 12, entry->z << 12);

        u16 param = entry->param;
        entranceKind = (param >> 7) & ENTRANCE_KIND_MASK;

        int savedCharacter = gSaveBlock.file.mCharacter;
        int playerCharacter = gPlayerCharacters[playerIndex];
        if (IsGameMode(GAME_MODE_VS)) {
            savedCharacter = SAVE_CHAR_YOSHI;
            playerCharacter = SAVE_CHAR_YOSHI;
        }
        u32 spawnParam =
            savedCharacter | (playerCharacter << 3) | (playerIndex << 6) | (entranceKind << 8);

        daPly_c *player =
            (daPly_c *)dActor_c::Spawn(sObjToActorIdTable[entry->raw], spawnParam, pos,
                                       (const Vector3_16 *)&entry->rot, param & ENTRANCE_AREA_MASK, -1);

        if (gSessionSlotPresent[playerIndex] == 0)
            gPlayers[playerIndex] = 0;
        else
            gPlayers[playerIndex] = player;

        if (playerIndex == gLocalPlayerId)
            cameraParam = (entry->param >> 3) & ENTRANCE_CAMERA_MASK;
    }

    gCamera = (dCamera_c *)dBase_c::Spawn(PROFILE_CAMERA, gCurrentScene, cameraParam, 0);

    if (IsGameMode(GAME_MODE_CASTLE_FALL))
        return;

    if (entranceKind >= NUM_ENTRANCE_KINDS)
        entranceKind = 0;
    int wipeType = sEntranceWipes[entranceKind];
    if (wipeType < 0)
        return;

    StartEntranceFaderWipe(wipeType);
}

void LoadPathNodeObjects(LVL_Overlay::ObjSubTable &table, s8 areaID, u32 param) {
    PathPtr::SetNodeTable(table.entries);
}

void LoadPathObjects(LVL_Overlay::ObjSubTable &table, s8 areaID, u32 param) {
    PathPtr::SetPathTable((PathDef *)table.entries, table.count);
}

void LoadViewObjects(LVL_Overlay::ObjSubTable &table, s8 areaID, u32 param) {
    SetViewObjs(table.entries, table.count);
}

void LoadTeleportSourceObjects(LVL_Overlay::ObjSubTable &table, s8 areaID, u32 param) {
    LVL_Overlay::TeleportSourceEntry *entry = (LVL_Overlay::TeleportSourceEntry *)table.entries;

    for (s32 objectIndex = 0; objectIndex < table.count; objectIndex++, entry++) {
        Vector3 pos(entry->x << 12, entry->y << 12, entry->z << 12);

        dActor_c::Spawn(PROFILE_WARPKUN, entry->param, pos, 0, 0, -1);
    }
}

void LoadTeleportDestObjects(LVL_Overlay::ObjSubTable &table, s8 areaID, u32 param) {
    SetTeleportDestObjs(table.entries, table.count);
}

void LoadFogObjects(LVL_Overlay::ObjSubTable &table, s8 areaID, u32 param) {
    SetFogObjs((char *)table.entries, table.count);
}

void LoadDoorObjects(LVL_Overlay::ObjSubTable &table, s8 areaID, u32 param) {
    LVL_Overlay::DoorEntry *entry = (LVL_Overlay::DoorEntry *)table.entries;
    for (int objectIndex = 0; objectIndex < table.count; objectIndex++, entry++) {
        Vector3 pos(entry->x << 12, entry->y << 12, entry->z << 12);

        Vector3_16 rot;
        s16 rx = (entry->param >> 8) & 15;
        s16 ry = entry->angle;
        s16 rz = (entry->param >> 12) & 15;
        rot.x = rx;
        rot.y = ry;
        rot.z = rz;
        int doorType = entry->type & DOOR_TYPE_MASK;
        u32 actorID = sDoorActorIds[doorType];
        u32 spawnParam = entry->param | (sDoorVariants[doorType] << 16);
        dActor_c::Spawn(actorID, spawnParam, pos, &rot, -1, -1);
    }
}

void LoadExitObjects(LVL_Overlay::ObjSubTable &table, s8 areaID, u32 param) {
    LVL_Overlay::ExitEntry *entry = (LVL_Overlay::ExitEntry *)table.entries;

    for (int objectIndex = 0; objectIndex < table.count; objectIndex++, entry++) {
        Vector3 pos(entry->x << 12, entry->y << 12, entry->z << 12);

        Vector3s rot;
        rot.x = -entry->rotX;
        rot.y = -entry->rotY;

        dActor_c::Spawn(PROFILE_CH_SCENE,
                        ((u32)entry->param[0] << 24) | ((u32)entry->param[1] << 16) |
                            ((u32)entry->param[2] << 8) | (u32)entry->param[3],
                        pos, (const Vector3_16 *)&rot, -1, -1);
    }
}

void LoadMinimapTileObjects(LVL_Overlay::ObjSubTable &table, s8 areaID, u32 param) {
    SetMinimapTileObjs((unsigned short *)table.entries, table.count);
}

void LoadMinimapScaleObjects(LVL_Overlay::ObjSubTable &table, s8 areaID, u32 param) {
    SetMinimapScaleObjs((short *)table.entries, table.count);
}

void LoadUnusedType13Objects(LVL_Overlay::ObjSubTable &table, s8 areaID, u32 param) {
    gUnusedType13Objs = table.entries;
}

void LoadStarCameraObjects(LVL_Overlay::ObjSubTable &table, s8 areaID, u32 param) {
    gStarCameraSettings = *(unsigned int *)table.entries;
}

extern "C" ObjectLoader sObjectLoaders[] = {
    LoadStandardObjects,       LoadEntranceObjects,     LoadPathNodeObjects,
    LoadPathObjects,           LoadViewObjects,         LoadSimpleObjects,
    LoadTeleportSourceObjects, LoadTeleportDestObjects, LoadFogObjects,
    LoadDoorObjects,           LoadExitObjects,         LoadMinimapTileObjects,
    LoadMinimapScaleObjects,   LoadUnusedType13Objects, LoadStarCameraObjects,
};

void LoadObjects(LVL_Overlay::ObjTable &table, s8 areaID, u32 param) {
    LVL_Overlay::ObjSubTable *entry = (LVL_Overlay::ObjSubTable *)table.entries;
    for (int tableIndex = 0; tableIndex < table.count; tableIndex++) {
        u8 categoryAndStar = entry->categoryAndStar;
        int starFilter = (categoryAndStar >> 5) & OBJ_STAR_FILTER_MASK;
        if (starFilter == 0 || starFilter == gCurrentStarId) {
            ObjectLoader loader = sObjectLoaders[categoryAndStar & OBJ_CATEGORY_MASK];
            if (loader != 0)
                loader(*entry, areaID, param);
        }
        entry++;
    }
}

void dScStage_c::LoadClsnAndObjects(LVL_Overlay &overlay, u32 entranceIndex,
                                    dBgW_Kc &meshCollider) {
    PathPtr::SetNodeTable(0);
    PathPtr::SetPathTable(0, 0);

    if (overlay.kclFileId != 0) {
        KCL_File *collisionFile = static_cast<KCL_File *>(LoadFile(overlay.kclFileId));
        dBgW_Kc::UpdateFileOffsets(*collisionFile);
        meshCollider.SetFile(collisionFile, *overlay.clps);
        SetLevelHeightBounds(meshCollider.GetOctreeOriginY(), meshCollider.GetUnkOctreeY());
        meshCollider.Enable(0);
    }

    sNextDeathTableID = 0;
    LoadObjects(*overlay.objTable, -1, entranceIndex);

    LVL_Overlay::Area *area = overlay.areas;
    for (s8 areaIndex = 0; areaIndex < overlay.areaCount; areaIndex++, area++) {
        if (area->objTable != 0)
            LoadObjects(*area->objTable, areaIndex, entranceIndex);
    }

    int continuedKuppaScript = KuppaScript::ContinueIfNecessary();
    bool playIntro = IntroAllowed() && continuedKuppaScript == 0;

    if (!IsGameMode(GAME_MODE_CASTLE_FALL)) {
        dBase_c::Spawn(PROFILE_MAP, gCurrentScene, 0, 0);
        if (!playIntro)
            dBase_c::Spawn(PROFILE_METER, gCurrentScene, 0, 0);
    }

    if (playIntro)
        KuppaScript::StartIntroCutscene();
}
