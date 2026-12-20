#include "game/actors/trigger/block_item_tag.h"
#include "game/game_common.h"
#include "game/game_decls.h"
#include "engine/file/shared_file_ref.h"
#include "game/actor/game_actor.h"
#include "game/actors/object/brick_block.h"
#include "engine/model/model_simple.h"
#include "game/actors/item/koopa_shell.h"
#include "game/actors/item/power_star.h"
#include "game/actors/item/star_marker.h"
#include "engine/math/calc.h"

#define OBJ_BLOCK_ITEM_TAG_SPAWN_KOOPA_SHELL_DESPAWN_TIMER_FRAMES 180

#define OBJ_BLOCK_ITEM_TAG_STAR_ID_PARAM_MASK 0x7f
#define OBJ_BLOCK_ITEM_TAG_STAR_ID_UNSET 0x7f
#define OBJ_BLOCK_ITEM_TAG_MARKER_PARAM 0x50
#define OBJ_BLOCK_ITEM_TAG_SILVER_STAR_FLAG 0x10

#define ACTOR_SILVER_STAR 179
#define ACTOR_STARBASE 180
#define ACTOR_ONEUPKINOKO 276
#define ACTOR_SCALEUP_KINOKO 277
#define ACTOR_SHELL 285

enum DaObjBlockItemTagCActorId {
    ACTOR_BLOCK_L = 15,
    ACTOR_DP_BLOCK_L = 16,
    ACTOR_BLOCK_LL = 17,
    ACTOR_BLK_OKINOKO_TAG = 321,
    ACTOR_BLK_SKINOKO_TAG = 322,
    ACTOR_BLK_GNSHELL_TAG = 323,
    ACTOR_BLK_SLVSTAR_TAG = 324,
};

extern ModelFileRef g_one_up_mushroom_model_file;
extern ModelFileRef g_scale_up_kinoko_model_file;
extern ModelFileRef g_shell_green_model_file;

#define ITEM_TAG_ACTION_ONE_UP 0
#define ITEM_TAG_ACTION_MEGA_MUSHROOM 1
#define ITEM_TAG_ACTION_KOOPA_SHELL 2
#define ITEM_TAG_ACTION_SILVER_STAR 3

extern const s32 s_block_item_tag_spawn_heights[4] = { 0x64000, 0x64000, 0xa000, 0x64000 };

typedef void (daObjBlockItemTag_c::*item_tag_action)();
extern item_tag_action s_block_item_tag_actions[];

extern void load_silver_star_and_number();

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

#pragma defer_codegen off

daObjBlockItemTag_c::~daObjBlockItemTag_c()
{ }

void daObjBlockItemTag_c::get_spawn_pos(FxVec3& destination, daObjBlockItemTag_c& tag)
{
    u8 index = tag.m_action_index;
    s32 z = tag.m_pos.z;
    s32 y = tag.m_pos.y + s_block_item_tag_spawn_heights[index];
    s32 x = tag.m_pos.x;

    destination.x = x;
    destination.y = y;
    destination.z = z;
}

void daObjBlockItemTag_c::spawn_koopa_shell()
{
    FxVec3 spawn_pos;
    get_spawn_pos(spawn_pos, *this);
    dActor_c* shell = spawn(ACTOR_SHELL, 0, spawn_pos, 0, m_area_id, -1);
    if (shell)
        ((daShl_c*)shell)->m_despawn_timer = OBJ_BLOCK_ITEM_TAG_SPAWN_KOOPA_SHELL_DESPAWN_TIMER_FRAMES;
}

void daObjBlockItemTag_c::spawn_mega_mushroom()
{
    FxVec3 spawn_pos;
    get_spawn_pos(spawn_pos, *this);
    spawn(ACTOR_SCALEUP_KINOKO, 0, spawn_pos, 0, m_area_id, -1);
}

void daObjBlockItemTag_c::spawn_one_up_mushroom()
{
    FxVec3 spawn_pos;
    get_spawn_pos(spawn_pos, *this);
    spawn(ACTOR_ONEUPKINOKO, 0, spawn_pos, 0, m_area_id, -1);
}

void daObjBlockItemTag_c::spawn_silver_star()
{
    FxVec3 spawn_pos;
    dActor_c* star_marker;
    dActor_c* silver_star;

    untrack_star(m_track_star_id);
    get_spawn_pos(spawn_pos, *this);
    star_marker = spawn(ACTOR_STARBASE, OBJ_BLOCK_ITEM_TAG_MARKER_PARAM, spawn_pos, 0, m_area_id, -1);
    silver_star = spawn(
            ACTOR_SILVER_STAR, mStarID | OBJ_BLOCK_ITEM_TAG_SILVER_STAR_FLAG, spawn_pos, 0, m_area_id, -1
    );
    if (star_marker == 0)
        return;
    if (silver_star == 0)
        return;

    ((daStar_c*)silver_star)->m_marker_id = star_marker->unique_id;
    ((daStarBase_c*)star_marker)->link_silver_star_and_star_marker((daStar_c*)silver_star);
}

int daObjBlockItemTag_c::cleanup_resources()
{
    switch (actor_id_value) {
        case ACTOR_BLK_OKINOKO_TAG:
            g_one_up_mushroom_model_file.release();
            break;
        case ACTOR_BLK_SKINOKO_TAG:
            g_scale_up_kinoko_model_file.release();
            break;
        case ACTOR_BLK_GNSHELL_TAG:
            g_shell_green_model_file.release();
            break;
        case ACTOR_BLK_SLVSTAR_TAG:
            unload_silver_star_and_number();
            break;
    }
    return 1;
}

int daObjBlockItemTag_c::behavior()
{
    if (m_is_attached == 0) {
        dActor_c* block;
        for (block = dActor_c::next_after(0); block != 0; block = dActor_c::next_after(block)) {
            if (is_actor_id(block, ACTOR_DP_BLOCK_L) || is_actor_id(block, ACTOR_BLOCK_L)
                || is_actor_id(block, ACTOR_BLOCK_LL)) {
                if (vec3_dist(&m_pos, &block->m_pos) < FX32_CONST(50)) {
                    ((daObjBlockL_c*)block)->m_linked_actor = this;
                    m_is_attached = 1;
                    return 1;
                }
            }
        }

        if (block == 0) {
            mark_for_destruction();
            return 1;
        }
    }

    if (m_action_pending != 0) {
        int index = m_action_index;
        (this->*s_block_item_tag_actions[index])();
        mark_for_destruction();
    }
    return 1;
}

int daObjBlockItemTag_c::init_resources()
{
    mStarID = create_param & OBJ_BLOCK_ITEM_TAG_STAR_ID_PARAM_MASK;
    if (mStarID == OBJ_BLOCK_ITEM_TAG_STAR_ID_UNSET)
        mStarID = 0;

    switch (actor_id_value) {
        case ACTOR_BLK_OKINOKO_TAG:
            m_action_index = ITEM_TAG_ACTION_ONE_UP;
            dExtSimpleModel_c::load_file(g_one_up_mushroom_model_file);
            break;
        case ACTOR_BLK_SKINOKO_TAG:
            m_action_index = ITEM_TAG_ACTION_MEGA_MUSHROOM;
            dExtSimpleModel_c::load_file(g_scale_up_kinoko_model_file);
            break;
        case ACTOR_BLK_GNSHELL_TAG:
            m_action_index = ITEM_TAG_ACTION_KOOPA_SHELL;
            dExtSimpleModel_c::load_file(g_shell_green_model_file);
            break;
        case ACTOR_BLK_SLVSTAR_TAG:
            m_action_index = ITEM_TAG_ACTION_SILVER_STAR;

            m_track_star_id = track_star((u8)mStarID, 1);
            load_silver_star_and_number();
            break;
    }
    return 1;
}

daObjBlockItemTag_c* da_obj_block_item_tag_c_class_init_blk_slvstar_tag()
{
    return new daObjBlockItemTag_c();
}

daObjBlockItemTag_c* da_obj_block_item_tag_c_class_init_blk_gnshell_tag()
{
    return new daObjBlockItemTag_c();
}

daObjBlockItemTag_c* da_obj_block_item_tag_c_class_init_blk_skinoko_tag()
{
    return new daObjBlockItemTag_c();
}

daObjBlockItemTag_c* da_obj_block_item_tag_c_class_init_blk_okinoko_tag()
{
    return new daObjBlockItemTag_c();
}

item_tag_action s_block_item_tag_actions[4] = { &daObjBlockItemTag_c::spawn_one_up_mushroom,
                                                &daObjBlockItemTag_c::spawn_mega_mushroom,
                                                &daObjBlockItemTag_c::spawn_koopa_shell,
                                                &daObjBlockItemTag_c::spawn_silver_star };
