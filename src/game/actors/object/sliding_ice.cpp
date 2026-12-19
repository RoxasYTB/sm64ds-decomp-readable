enum DaObjSlIceBlockCAssetId {
    ASSET_SL_ICE_BROCK_BMD = 0x06b1,
    ASSET_SL_ICE_BROCK_KCL = 0x06b2
};

#include "engine/collision/surface_params.h"
#include "game/actors/object/sliding_ice.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "game/actor/terrain_actor.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define OBJ_SL_ICE_BLOCK_INIT_RESOURCES_DELAY_TIMER_FRAMES 100
#define OBJ_SL_ICE_BLOCK_SHOTS_PER_CYCLE 5
#define OBJ_SL_ICE_BLOCK_SPAWN_SMALL 1
#define OBJ_SL_ICE_BLOCK_SPAWN_BIG 2
#define OBJ_SL_ICE_BLOCK_FRAMES_PER_SHOT 20

enum DaObjSlIceBlockCActorId {
    ACTOR_SL_ICEBLOCK_SHOT = 93,
};

extern CLPSBlock s_obj_sl_ice_block_clps;

extern ModelFileRef g_sl_ice_brock_model_file;
extern CollisionFileRef g_sl_ice_brock_collision_file;

#pragma defer_codegen off

daObjSlIceBlock_c::~daObjSlIceBlock_c()
{ }

void daObjSlIceBlock_c::on_hit_by_mega_char(daPly_c& player)
{
    player.inc_mega_kill_count();
    kill();
}

int daObjSlIceBlock_c::cleanup_resources()
{
    unsigned char ok = (actor_id_value == ACTOR_SL_ICEBLOCK_SHOT);
    if (ok) {
        m_mesh_collider.disable();
    }
    g_sl_ice_brock_model_file.release();
    g_sl_ice_brock_collision_file.release();
    return 1;
}

int daObjSlIceBlock_c::render()
{
    int x = actor_id_value == ACTOR_SL_ICEBLOCK_SHOT;
    if (x) {
        update_model_pos_and_rot_y();
        update_clsn_pos_and_rot();
        m_model.render(0);
    }
    return 1;
}

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

int daObjSlIceBlock_c::behavior()
{
    if (is_actor_id(this, ACTOR_SL_ICEBLOCK_SHOT)) {
        if (dec_if_above0_short(&m_delay_timer) == 0) {
            approach_linear(m_horz_speed, 0, FX32_CONST(3));
            if (approach_linear(m_pos.y, m_min_pos_y, FX32_CONST(10)) != 0) {
                mark_for_destruction();
            }
        }
        update_pos(0);
        m_sound_id = Audio::play_long(
                m_sound_id, NCS_SEQARC_SCENE, NCS_SE_SCL_TRIANGLE_SLIDE, m_cam_space_pos, 0
        );
    } else {
        if (dec_if_above0_short(&m_delay_timer) == 0) {
            FxVec3 pos;
            pos.x = m_pos.x;
            pos.y = m_pos.y;
            pos.z = m_pos.z;
            int spawn_type = OBJ_SL_ICE_BLOCK_SPAWN_SMALL;
            if (dec_if_above0_byte(&m_num_to_big_ice) == 0) {
                m_num_to_big_ice = OBJ_SL_ICE_BLOCK_SHOTS_PER_CYCLE;
                spawn_type = OBJ_SL_ICE_BLOCK_SPAWN_BIG;
            } else {
                pos.y -= FX32_CONST(80);
            }
            unsigned char cnt = m_num_to_big_ice;
            m_delay_timer = (cnt + 1) * OBJ_SL_ICE_BLOCK_FRAMES_PER_SHOT;
            dActor_c::spawn(ACTOR_SL_ICEBLOCK_SHOT, spawn_type, pos, &m_angle, m_area_id, -1);
        }
    }
    return 1;
}

int daObjSlIceBlock_c::init_resources()
{
    dExtSimpleModel_c::load_file(g_sl_ice_brock_model_file);
    dBgW_Kc::load_file(g_sl_ice_brock_collision_file);

    if (is_actor_id(this, ACTOR_SL_ICEBLOCK_SHOT)) {
        if (m_model.set_file((BMDFile*)g_sl_ice_brock_model_file.file_ptr, 1, -1) == 0)
            return 0;
        update_model_pos_and_rot_y();
        update_clsn_pos_and_rot();
        m_mesh_collider.set_file(
                (KCLFile*)g_sl_ice_brock_collision_file.file_ptr,
                m_clsn_mat,
                FX32_CONST(1.0),
                m_angle.y,
                s_obj_sl_ice_block_clps
        );
        m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_velocity);
        m_mesh_collider.edge_contacts = false;
        m_mesh_collider.enable_for(this);
        m_horz_speed = FX32_CONST(45);
        m_delay_timer = OBJ_SL_ICE_BLOCK_INIT_RESOURCES_DELAY_TIMER_FRAMES;
        m_prev_angle.y = -DEG(90);
        m_min_pos_y = m_pos.y - FX32_CONST(200);
    } else {
        m_delay_timer = m_num_to_big_ice * OBJ_SL_ICE_BLOCK_FRAMES_PER_SHOT;
        m_num_to_big_ice = OBJ_SL_ICE_BLOCK_SHOTS_PER_CYCLE;
    }
    return 1;
}

daObjSlIceBlock_c* da_obj_sl_ice_block_c_class_init_sl_iceblock_shot()
{
    return new daObjSlIceBlock_c();
}

daObjSlIceBlock_c* da_obj_sl_ice_block_c_class_init_sl_iceblock()
{
    return new daObjSlIceBlock_c();
}

ModelFileRef g_sl_ice_brock_model_file(ASSET_SL_ICE_BROCK_BMD);
CollisionFileRef g_sl_ice_brock_collision_file(ASSET_SL_ICE_BROCK_KCL);
