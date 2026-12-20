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
extern fBase_c* g_current_scene;

extern u8 g_num_players;
extern u8 g_current_star_id;
extern u8 g_local_player_id;
extern u8 g_game_mode;
extern dCamera_c* g_camera;
extern void* g_unused_type13_objs;
extern daPly_c* g_players[];
extern u8 g_session_slot_present[];
extern unsigned int g_star_camera_settings;
extern u8 g_player_characters[];

extern s16 s_next_death_table_id;

s8 s_entrance_wipes[] = {
    -1, 5, 5, 6, 5, 5, -1, -1, 5, 5, -1, 5, 5, 5, 6, 0, 0, 0, 0, 0,
};

u8 s_door_variants[] = {
    0, 0, 1, 2, 4, 6, 7, 8, 14, 0, 1, 2, 3, 3, 5, 15, 16, 17, 18, 9, 10, 11, 12, 13,
};

u16 s_door_actor_ids[] = {
    PROFILE_CH_ROOM,   PROFILE_DOOR, PROFILE_DOOR, PROFILE_DOOR,      PROFILE_DOOR,      PROFILE_DOOR,
    PROFILE_DOOR,      PROFILE_DOOR, PROFILE_DOOR, PROFILE_STAR_GATE, PROFILE_STAR_GATE, PROFILE_STAR_GATE,
    PROFILE_STAR_GATE, PROFILE_DOOR, PROFILE_DOOR, PROFILE_DOOR,      PROFILE_DOOR,      PROFILE_DOOR,
    PROFILE_DOOR,      PROFILE_DOOR, PROFILE_DOOR, PROFILE_DOOR,      PROFILE_DOOR,      PROFILE_DOOR,
};

u16 s_obj_to_actor_id_table[] = {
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

void set_minimap_scale_objs(short* entries, int count);
void set_minimap_tile_objs(unsigned short* entries, int count);
void set_fog_objs(char* entries, int count);
void set_teleport_dest_objs(void* entries, s32 count);
void set_view_objs(void* entries, s32 count);
void start_entrance_fader_wipe(int index);
extern "C" {
struct KCLFile;
void* load_file(int handle);
}

typedef void (*ObjectLoader)(LVLOverlay::CourseObjectSubList& table, s8 areaID, u32 param);

static inline int is_game_mode(int mode)
{
    return g_game_mode == mode;
}

static inline int intro_allowed()
{
    return is_game_mode(GAME_MODE_ADVENTURE) && (g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE) == 0;
}

void load_simple_objects(LVLOverlay::CourseObjectSubList& table, s8 areaID, u32 param)
{
    LVLOverlay::CourseSimpleObject* entry = (LVLOverlay::CourseSimpleObject*)table.entries;
    for (int object_index = 0; object_index < table.count; object_index++, entry++) {
        FxVec3 position(entry->x << 12, entry->y << 12, entry->z << 12);
        u16 actor_index = entry->raw & OBJ_SIMPLE_ID_MASK;
        int actor_param = entry->raw >> 9;
        if (actor_index == OBJ_SIMPLE_ID_MINIMAP_CHANGE) {
            load_minimap_change_object(areaID, position.y, actor_param & OBJ_MINIMAP_AREA_MASK);
        } else {
            dActor_c::spawn(
                    s_obj_to_actor_id_table[actor_index],
                    actor_param,
                    position,
                    0,
                    areaID,
                    s_next_death_table_id++
            );
        }
    }
}

void load_standard_objects(LVLOverlay::CourseObjectSubList& table, s8 areaID, u32 param)
{
    LVLOverlay::CourseObject* entry = (LVLOverlay::CourseObject*)table.entries;
    for (int object_index = 0; object_index < table.count; object_index++, entry++) {
        u32 actor_id_value = s_obj_to_actor_id_table[entry->raw];
        FxVec3 position(entry->x << 12, entry->y << 12, entry->z << 12);
        dActor_c::spawn(
                actor_id_value,
                entry->param,
                position,
                (const Vector316*)&entry->rot,
                areaID,
                s_next_death_table_id++
        );
    }
}

void load_entrance_objects(LVLOverlay::CourseObjectSubList& table, s8 areaID, u32 entrance_index)
{
    u32 entrance_kind;
    LVLOverlay::CourseObject* entry = (LVLOverlay::CourseObject*)table.entries;
    entry->set_entrance_objs(table.count);
    entry += entrance_index;
    entrance_kind = 0;
    int camera_param = ENTRANCE_CAMERA_DEFAULT;

    for (u8 player_index = 0; player_index < g_num_players; entry++, player_index++) {
        FxVec3 pos(entry->x << 12, entry->y << 12, entry->z << 12);

        u16 param = entry->param;
        entrance_kind = (param >> 7) & ENTRANCE_KIND_MASK;

        int saved_character = g_save_block.file.m_character;
        int player_character = g_player_characters[player_index];
        if (is_game_mode(GAME_MODE_VS)) {
            saved_character = SAVE_CHAR_YOSHI;
            player_character = SAVE_CHAR_YOSHI;
        }
        u32 spawn_param
                = saved_character | (player_character << 3) | (player_index << 6) | (entrance_kind << 8);

        daPly_c* player = (daPly_c*)dActor_c::spawn(
                s_obj_to_actor_id_table[entry->raw],
                spawn_param,
                pos,
                (const Vector316*)&entry->rot,
                param & ENTRANCE_AREA_MASK,
                -1
        );

        if (g_session_slot_present[player_index] == 0)
            g_players[player_index] = 0;
        else
            g_players[player_index] = player;

        if (player_index == g_local_player_id)
            camera_param = (entry->param >> 3) & ENTRANCE_CAMERA_MASK;
    }

    g_camera = (dCamera_c*)dBase_c::spawn(PROFILE_CAMERA, g_current_scene, camera_param, 0);

    if (is_game_mode(GAME_MODE_CASTLE_FALL))
        return;

    if (entrance_kind >= NUM_ENTRANCE_KINDS)
        entrance_kind = 0;
    int wipe_type = s_entrance_wipes[entrance_kind];
    if (wipe_type < 0)
        return;

    start_entrance_fader_wipe(wipe_type);
}

void load_path_node_objects(LVLOverlay::CourseObjectSubList& table, s8 areaID, u32 param)
{
    PathRef::set_node_table(table.entries);
}

void load_path_objects(LVLOverlay::CourseObjectSubList& table, s8 areaID, u32 param)
{
    PathRef::set_path_table((PathInfo*)table.entries, table.count);
}

void load_view_objects(LVLOverlay::CourseObjectSubList& table, s8 areaID, u32 param)
{
    set_view_objs(table.entries, table.count);
}

void load_teleport_source_objects(LVLOverlay::CourseObjectSubList& table, s8 areaID, u32 param)
{
    LVLOverlay::WarpSource* entry = (LVLOverlay::WarpSource*)table.entries;

    for (s32 object_index = 0; object_index < table.count; object_index++, entry++) {
        FxVec3 pos(entry->x << 12, entry->y << 12, entry->z << 12);

        dActor_c::spawn(PROFILE_WARPKUN, entry->param, pos, 0, 0, -1);
    }
}

void load_teleport_dest_objects(LVLOverlay::CourseObjectSubList& table, s8 areaID, u32 param)
{
    set_teleport_dest_objs(table.entries, table.count);
}

void load_fog_objects(LVLOverlay::CourseObjectSubList& table, s8 areaID, u32 param)
{
    set_fog_objs((char*)table.entries, table.count);
}

void load_door_objects(LVLOverlay::CourseObjectSubList& table, s8 areaID, u32 param)
{
    LVLOverlay::CourseDoorEntry* entry = (LVLOverlay::CourseDoorEntry*)table.entries;
    for (int object_index = 0; object_index < table.count; object_index++, entry++) {
        FxVec3 pos(entry->x << 12, entry->y << 12, entry->z << 12);

        Vector316 rot;
        s16 angle_x16 = (entry->param >> 8) & 15;
        s16 angle_y16 = entry->angle;
        s16 angle_z16 = (entry->param >> 12) & 15;
        rot.x = angle_x16;
        rot.y = angle_y16;
        rot.z = angle_z16;
        int door_type = entry->type & DOOR_TYPE_MASK;
        u32 actor_id_value = s_door_actor_ids[door_type];
        u32 spawn_param = entry->param | (s_door_variants[door_type] << 16);
        dActor_c::spawn(actor_id_value, spawn_param, pos, &rot, -1, -1);
    }
}

void load_exit_objects(LVLOverlay::CourseObjectSubList& table, s8 areaID, u32 param)
{
    LVLOverlay::CourseExitEntry* entry = (LVLOverlay::CourseExitEntry*)table.entries;

    for (int object_index = 0; object_index < table.count; object_index++, entry++) {
        FxVec3 pos(entry->x << 12, entry->y << 12, entry->z << 12);

        ShortVec3 rot;
        rot.x = -entry->rot_x;
        rot.y = -entry->rot_y;

        dActor_c::spawn(
                PROFILE_CH_SCENE,
                ((u32)entry->param[0] << 24) | ((u32)entry->param[1] << 16) | ((u32)entry->param[2] << 8)
                        | (u32)entry->param[3],
                pos,
                (const Vector316*)&rot,
                -1,
                -1
        );
    }
}

void load_minimap_tile_objects(LVLOverlay::CourseObjectSubList& table, s8 areaID, u32 param)
{
    set_minimap_tile_objs((unsigned short*)table.entries, table.count);
}

void load_minimap_scale_objects(LVLOverlay::CourseObjectSubList& table, s8 areaID, u32 param)
{
    set_minimap_scale_objs((short*)table.entries, table.count);
}

void load_unused_type13_objects(LVLOverlay::CourseObjectSubList& table, s8 areaID, u32 param)
{
    g_unused_type13_objs = table.entries;
}

void load_star_camera_objects(LVLOverlay::CourseObjectSubList& table, s8 areaID, u32 param)
{
    g_star_camera_settings = *(unsigned int*)table.entries;
}

extern "C" ObjectLoader s_object_loaders[] = {
    load_standard_objects,
    load_entrance_objects,
    load_path_node_objects,
    load_path_objects,
    load_view_objects,
    load_simple_objects,
    load_teleport_source_objects,
    load_teleport_dest_objects,
    load_fog_objects,
    load_door_objects,
    load_exit_objects,
    load_minimap_tile_objects,
    load_minimap_scale_objects,
    load_unused_type13_objects,
    load_star_camera_objects,
};

void load_objects(LVLOverlay::CourseObjectList& table, s8 areaID, u32 param)
{
    LVLOverlay::CourseObjectSubList* entry = (LVLOverlay::CourseObjectSubList*)table.entries;
    for (int table_index = 0; table_index < table.count; table_index++) {
        u8 category_and_star = entry->category_and_star;
        int star_filter = (category_and_star >> 5) & OBJ_STAR_FILTER_MASK;
        if (star_filter == 0 || star_filter == g_current_star_id) {
            ObjectLoader loader = s_object_loaders[category_and_star & OBJ_CATEGORY_MASK];
            if (loader != 0)
                loader(*entry, areaID, param);
        }
        entry++;
    }
}

void dScStage_c::load_clsn_and_objects(LVLOverlay& overlay, u32 entrance_index, dBgW_Kc& mesh_collider)
{
    PathRef::set_node_table(0);
    PathRef::set_path_table(0, 0);

    if (overlay.kcl_file_id != 0) {
        KCLFile* collision_file = static_cast<KCLFile*>(load_file(overlay.kcl_file_id));
        dBgW_Kc::update_file_offsets(*collision_file);
        mesh_collider.set_file(collision_file, *overlay.clps);
        set_level_height_bounds(mesh_collider.get_octree_origin_y(), mesh_collider.get_octree_top_y());
        mesh_collider.enable_for(0);
    }

    s_next_death_table_id = 0;
    load_objects(*overlay.obj_table, -1, entrance_index);

    LVLOverlay::CourseArea* area = overlay.areas;
    for (s8 area_index = 0; area_index < overlay.area_count; area_index++, area++) {
        if (area->obj_table != 0)
            load_objects(*area->obj_table, area_index, entrance_index);
    }

    int continued_kuppa_script = CutsceneScript::continue_if_necessary();
    bool play_intro = intro_allowed() && continued_kuppa_script == 0;

    if (!is_game_mode(GAME_MODE_CASTLE_FALL)) {
        dBase_c::spawn(PROFILE_MAP, g_current_scene, 0, 0);
        if (!play_intro)
            dBase_c::spawn(PROFILE_METER, g_current_scene, 0, 0);
    }

    if (play_intro)
        CutsceneScript::start_intro_cutscene();
}
