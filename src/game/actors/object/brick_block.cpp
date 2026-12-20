#include "game/actors/object/brick_block.h"
#include "game/actors/item/coin.h"
#include "game/player/player_actor.h"
#include "game/actor/game_actor.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "game/actors/object/star_switch.h"
#include "engine/model/model_simple.h"
#include "game/stage/stage_events.h"
#include "game/actors/trigger/block_item_tag.h"
#include "engine/particle/particle_engine.h"
#include "nitro/fx/fx_types.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define OBJ_BLOCK_L_STAR_MARKER_TYPE 2

#define OBJ_BLOCK_L_BYTE1_PARAM_SHIFT 8
#define OBJ_BLOCK_L_BYTE1_PARAM_MASK 0xff
#define OBJ_BLOCK_L_EVENT_ID_PARAM_MASK 15
#define OBJ_BLOCK_L_BYTE1_TRACKED_STAR 0xff
#define OBJ_BLOCK_L_STAR_SPAWN_HOW 4
#define OBJ_BLOCK_L_STAR_PARAM_FLAG 0x40
#define OBJ_BLOCK_L_NUM_COINS 3
#define OBJ_BLOCK_L_BREAK_PTCL 0xa
#define OBJ_BLOCK_L_BREAK_PTCL_LL 0xf
#define OBJ_BLOCK_L_BREAK_PTCL_FUTA 0x48
#define OBJ_BLOCK_L_BLINK_FRAMES 45
#define OBJ_BLOCK_L_VARIANT_FUTA 2

#define OBJ_BLOCK_L_CLSN_SCALE 0x199

#define ACTOR_STAR 178
#define ACTOR_ICE_BLOCK_LL 18

enum DaObjBlockLCActorId {
    ACTOR_HANSWITCH = 11,
    ACTOR_BLOCK_L = 15,
    ACTOR_DP_BLOCK_L = 16,
    ACTOR_BLOCK_LL = 17,
    ACTOR_SW_BLOCK_L = 19,
    ACTOR_BK_FUTA = 46,
    ACTOR_RED_COIN = 289,
    ACTOR_BLK_OKINOKO_TAG = 321,
    ACTOR_BLK_SKINOKO_TAG = 322,
    ACTOR_BLK_GNSHELL_TAG = 323,
    ACTOR_BLK_SLVSTAR_TAG = 324,
};

struct BigBrickBlockAssets {
    SharedFileRef* model_file;
    SharedFileRef* clsn_file;
    CLPSBlock* clps;
};

extern BigBrickBlockAssets g_big_brick_block_assets[];
VecFx32 s_block_l_render_scale = { 0x1800, 0x1800, 0x1800 };
extern s8 g_current_sublevel;
extern u8 g_current_star_id;

int is_star_collected_in_cur_level(int star);

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

#pragma defer_codegen off

daObjBlockL_c::~daObjBlockL_c()
{ }

void daObjBlockL_c::notify_linked_actor()
{
    dActor_c* linked_actor = m_linked_actor;
    int actor_id_value;
    if (linked_actor == 0)
        return;

    actor_id_value = linked_actor->actor_id_value;
    if (actor_id_value <= ACTOR_RED_COIN) {
        if (actor_id_value == ACTOR_RED_COIN)
            ((daCoin_c*)linked_actor)->m_in_brick_block = 0;
        return;
    }

    switch (actor_id_value) {
        case ACTOR_BLK_OKINOKO_TAG:
        case ACTOR_BLK_SKINOKO_TAG:
        case ACTOR_BLK_GNSHELL_TAG:
        case ACTOR_BLK_SLVSTAR_TAG:
            ((daObjBlockItemTag_c*)linked_actor)->m_action_pending = 1;
    }
}

bool daObjBlockL_c::has_nonzero_angle_x()
{
    return m_angle.x != 0;
}

void daObjBlockL_c::on_hit_by_mega_char(daPly_c& player)
{
    player.inc_mega_kill_count();
    kill();
}

void daObjBlockL_c::on_kicked(dActor_c& other)
{
    int p1;
    if (is_actor_id(this, ACTOR_BK_FUTA))
        kill();
    p1 = other.create_param;
    if (p1 == PLAYER_CHAR_YOSHI)
        return;
    if (is_actor_id(this, ACTOR_BLOCK_LL)) {
        if (p1 != PLAYER_CHAR_WARIO)
            return;
        kill();
    } else {
        kill();
    }
}

void daObjBlockL_c::on_attacked2(dActor_c& other)
{
    if (is_actor_id(this, ACTOR_BLOCK_LL)) {
        if (other.create_param != PLAYER_CHAR_WARIO)
            return;
        kill();
        return;
    }
    kill();
}

void daObjBlockL_c::on_attacked1(dActor_c& other)
{
    if (is_actor_id(this, ACTOR_BLOCK_LL))
        return;
    kill();
}

void daObjBlockL_c::on_ground_pounded(dActor_c& other)
{
    if (other.create_param == PLAYER_CHAR_YOSHI)
        return;
    if (is_actor_id(this, ACTOR_BLOCK_LL)) {
        if (other.create_param != PLAYER_CHAR_WARIO)
            return;
        kill();
    } else {
        kill();
    }
}

void daObjBlockL_c::kill()
{
    FxVec3 star_pos;
    FxVec3 pos;
    FxVec3 coin_pos;
    FxVec3 dust_pos;

    int is_block_ll = (actor_id_value == ACTOR_BLOCK_LL);
    if (is_block_ll && mStarID != 0) {
        star_pos.x = m_pos.x;
        star_pos.y = m_pos.y;
        star_pos.z = m_pos.z;
        star_pos.y += FX32_CONST(150);

        if (((create_param >> 8) & OBJ_BLOCK_L_BYTE1_PARAM_MASK) == OBJ_BLOCK_L_BYTE1_TRACKED_STAR) {
            untrack_and_spawn_star(m_track_star_id, mStarID, star_pos, OBJ_BLOCK_L_STAR_SPAWN_HOW);
        } else {
            spawn(ACTOR_STAR, mStarID | OBJ_BLOCK_L_STAR_PARAM_FLAG, star_pos, 0, m_area_id, -1);
        }
    } else {
        int is_f = (actor_id_value == ACTOR_BLOCK_L);
        if (is_f || is_block_ll) {
            if (m_linked_actor == 0) {
                coin_pos.x = m_pos.x;
                coin_pos.y = m_pos.y;
                coin_pos.z = m_pos.z;
                spawn_coins(coin_pos, OBJ_BLOCK_L_NUM_COINS, FX32_CONST(15), 0);
            }
        }
    }

    {
        fx32 z = m_pos.z;
        fx32 y = m_pos.y + FX32_CONST(100);
        fx32 x = m_pos.x;
        pos.x = x;
        pos.z = z;
        pos.y = y;
    }

    u32 kind = OBJ_BLOCK_L_BREAK_PTCL;
    if (is_actor_id(this, ACTOR_BLOCK_LL)) {
        pos.y = m_pos.y + FX32_CONST(150);
        kind = OBJ_BLOCK_L_BREAK_PTCL_LL;
    }
    if (is_actor_id(this, ACTOR_BK_FUTA)) {
        kind = OBJ_BLOCK_L_BREAK_PTCL_FUTA;
    }
    ParticleFx::EffectSystem::new_simple(kind, pos.x, pos.y, pos.z);

    dust_pos.x = pos.x;
    dust_pos.y = pos.y;
    dust_pos.z = pos.z;
    poof_dust_at(dust_pos);

    Audio::play_bank3(NCS_SE_SCT_BLOCK_BURST, m_cam_space_pos);

    notify_linked_actor();

    if (is_actor_id(this, ACTOR_SW_BLOCK_L)) {
        m_broken = 1;
        return;
    }

    if (has_nonzero_angle_x()) {
        spawn_sound_obj(1);
    }
    mark_for_destruction();
}

int daObjBlockL_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    g_big_brick_block_assets[m_variant].model_file->release();
    g_big_brick_block_assets[m_variant].clsn_file->release();
    return 1;
}

int daObjBlockL_c::render()
{
    if (is_actor_id(this, ACTOR_SW_BLOCK_L)) {
        if (!(Event::get_bit(mEventID) != 0 && m_broken == 0)) {
            return 1;
        } else {
            if (m_switch != 0) {
                unsigned short d = (unsigned short)(m_switch->m_time_limit - m_switch->m_timer);
                if (d < OBJ_BLOCK_L_BLINK_FRAMES) {
                    if ((d & 1) != 0)
                        return 1;
                }
            }
        }
    }
    if (is_actor_id(this, ACTOR_DP_BLOCK_L)) {
        VecFx32 v = s_block_l_render_scale;
        m_model.render(&v);
    } else {
        m_model.render(0);
    }
    return 1;
}

int daObjBlockL_c::behavior()
{
    if (is_actor_id(this, ACTOR_SW_BLOCK_L)) {
        if (m_prev_event_bit != Event::get_bit(mEventID))
            m_broken = 0;

        if (m_switch == 0) {
            do {
                m_switch = (daObjSwitch_c*)find_with_actor_id(ACTOR_HANSWITCH, m_switch);
            } while (m_switch == 0 || mEventID != m_switch->m_event_bit);
        }

        if (Event::get_bit(mEventID) == 0 || m_broken != 0) {
            if (m_mesh_collider.is_enabled() != 0)
                m_mesh_collider.disable();
        } else {
            m_mesh_collider.set_clip_radius(FX32_CONST(350));
            m_mesh_collider.set_clip_offset_y(FX32_CONST(100));
            is_clsn_in_range_on_screen(FX32_CONST(336), 0);
        }

        m_prev_event_bit = Event::get_bit(mEventID);
    } else {
        int clip_radius = FX32_CONST(350);
        int clip_offset_y = FX32_CONST(100);
        if (is_actor_id(this, ACTOR_DP_BLOCK_L) || is_actor_id(this, ACTOR_BLOCK_LL)
            || is_actor_id(this, ACTOR_BK_FUTA)) {
            clip_radius = FX32_CONST(450);
            clip_offset_y = FX32_CONST(150);
        }
        m_mesh_collider.set_clip_radius(clip_radius);
        m_mesh_collider.set_clip_offset_y(clip_offset_y);
        is_clsn_in_range_on_screen(FX32_CONST(1536), 0);
    }
    return 1;
}

int daObjBlockL_c::init_resources()
{
    u16 id = actor_id_value;
    u8 idx;

    switch (id) {
        case ACTOR_BLOCK_L:
        case ACTOR_DP_BLOCK_L:
        case ACTOR_SW_BLOCK_L:
            m_variant = 0;
            break;
        case ACTOR_BLOCK_LL:
            m_variant = 1;
            break;
        case ACTOR_ICE_BLOCK_LL:
            break;
        case ACTOR_BK_FUTA:
            m_variant = OBJ_BLOCK_L_VARIANT_FUTA;
            break;
    }

    m_model.set_file(dExtSimpleModel_c::load_file(*g_big_brick_block_assets[m_variant].model_file), 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    if (is_actor_id(this, ACTOR_BLOCK_LL)) {
        int marker_param;
        mStarID = create_param;
        marker_param = (create_param >> OBJ_BLOCK_L_BYTE1_PARAM_SHIFT) & OBJ_BLOCK_L_BYTE1_PARAM_MASK;
        if (mStarID == STAR_ID_NONE)
            mStarID = 0;
        if (mStarID != 0 && marker_param == OBJ_BLOCK_L_BYTE1_TRACKED_STAR)
            m_track_star_id = track_star(mStarID, OBJ_BLOCK_L_STAR_MARKER_TYPE);
    }

    idx = m_variant;
    if (idx <= 1) {
        if (is_actor_id(this, ACTOR_DP_BLOCK_L)) {
            KCLFile* kcl = dBgW_Kc::load_file(*g_big_brick_block_assets[idx].clsn_file);
            m_mesh_collider.set_file(
                    kcl, m_clsn_mat, FX32_CONST(1.5), m_angle.y, *g_big_brick_block_assets[idx].clps
            );
        } else {
            KCLFile* kcl = dBgW_Kc::load_file(*g_big_brick_block_assets[idx].clsn_file);
            m_mesh_collider.set_file(
                    kcl, m_clsn_mat, FX32_CONST(1.0), m_angle.y, *g_big_brick_block_assets[idx].clps
            );
        }
    } else {
        KCLFile* kcl = dBgW_Kc::load_file(*g_big_brick_block_assets[idx].clsn_file);
        m_mesh_collider.set_file(
                kcl, m_clsn_mat, OBJ_BLOCK_L_CLSN_SCALE, m_angle.y, *g_big_brick_block_assets[idx].clps
        );
    }

    if (is_actor_id(this, ACTOR_SW_BLOCK_L))
        mEventID = create_param & OBJ_BLOCK_L_EVENT_ID_PARAM_MASK;
    m_prev_event_bit = Event::get_bit(mEventID);

    {
        daPly_c* pl = closest_player();
        if (pl != 0 && pl->is_entering_level() != 0) {
            if (is_actor_id(this, ACTOR_BLOCK_LL) && has_nonzero_angle_x()) {
                if (g_current_sublevel == SUBLEVEL_MAIN_CASTLE)
                    return 0;
            }
        }
    }

    if (is_actor_id(this, ACTOR_BK_FUTA) && g_current_sublevel == SUBLEVEL_BATTAN_KING_MAP) {
        if (g_current_star_id == 1 || is_star_collected_in_cur_level(1) == 0) {
            if (m_pos.y >= FX32_CONST(3500))
                return 0;
        }
    }
    return 1;
}

daObjBlockL_c* da_obj_block_l_c_class_init_bk_futa()
{
    return new daObjBlockL_c();
}

daObjBlockL_c* da_obj_block_l_c_class_init_block_ll()
{
    return new daObjBlockL_c();
}

daObjBlockL_c* da_obj_block_l_c_class_init_sw_block_l()
{
    return new daObjBlockL_c();
}

daObjBlockL_c* da_obj_block_l_c_class_init_dp_block_l()
{
    return new daObjBlockL_c();
}

daObjBlockL_c* da_obj_block_l_c_class_init_block_l()
{
    return new daObjBlockL_c();
}

extern "C" ModelFileRef g_broken_block_l_model_file(1108);
extern "C" CollisionFileRef g_broken_block_l_collision_file(1109);
extern "C" ModelFileRef g_broken_block_ll_model_file(1110);
extern "C" CollisionFileRef g_broken_block_ll_collision_file(1111);
extern "C" ModelFileRef g_bk_futa_model_file(1425);
extern "C" CollisionFileRef g_bk_futa_collision_file(1426);
