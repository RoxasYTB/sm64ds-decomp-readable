enum DAObjWcObj05AssetId {
    ASSET_WC_OBJ05_BMD = 0x06d3,
    ASSET_WC_OBJ05_KCL = 0x06d4
};

#include "game/game_common.h"
#include "game/actors/platform/wet_dry_cage_lift.h"
#include "game/game_decls.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "game/actor/spawn_params.h"
#include "audio/sound_ids.h"

#define STATE_WAIT_PLAYER 0
#define STATE_DESCEND 1
#define STATE_DWELL_THEN_RISE 2
#define STATE_PARKED 3

#define CAGE_LIFT_PARAM_PARKED 1

#define CAGE_LIFT_DWELL_FRAMES 110

enum DAObjWcObj05ActorId {
    ACTOR_PLAYER = 191,
};

extern ModelFileRef g_wc_obj05_model_file;
extern CollisionFileRef g_wc_obj05_collision_file;
extern CLPSBlock s_obj_wc_obj05_clps;

daObjWc_Obj05_c* da_obj_wc_obj05_c_class_init()
{
    return new daObjWc_Obj05_c();
}

#pragma long_calls on
void daObjWc_Obj05_c::on_stood_upon(void* collider, daObjWc_Obj05_c* self, dActor_c* other)
{
    self->on_stood_on(other);
}
#pragma long_calls off

void daObjWc_Obj05_c::on_stood_on(dActor_c* other)
{
    unsigned char ok = other->actor_id_value == ACTOR_PLAYER;
    if (ok)
        m_player_on_top = 1;
}

s32 daObjWc_Obj05_c::init_resources()
{
    BMDFile* f = dExtSimpleModel_c::load_file(g_wc_obj05_model_file);
    m_model.set_file(f, 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    KCLFile* mc = dBgW_Kc::load_file(g_wc_obj05_collision_file);
    m_mesh_collider.set_file(mc, m_clsn_mat, FX32_CONST(1.0), m_angle.y, s_obj_wc_obj05_clps);
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    m_mesh_collider.set_stood_on_callback((::on_stood_upon)&on_stood_upon);
    m_prev_player_on_top = 0;
    m_player_on_top = m_prev_player_on_top;
    m_dwell_timer = 0;
    if (create_param & CAGE_LIFT_PARAM_PARKED)
        m_state = STATE_PARKED;
    else
        m_state = STATE_WAIT_PLAYER;
    m_rest_pos_y = m_pos.y;
    return 1;
}

s32 daObjWc_Obj05_c::behavior()
{
    m_mesh_collider.set_clip_radius(FX32_CONST(592));

    switch (m_state) {
        case STATE_WAIT_PLAYER:
            if (m_player_on_top != 0) {
                if (m_prev_player_on_top == 0) {
                    m_state++;
                }
            }
            m_prev_player_on_top = m_player_on_top;
            break;
        case STATE_DESCEND: {
            m_pos.y -= FX32_CONST(20);
            m_sound_handle = Audio::play_long(
                    m_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_WOODLIFT, m_cam_space_pos, 0
            );
            {
                int v = m_rest_pos_y - FX32_CONST(2600);
                if (m_pos.y <= v) {
                    m_pos.y = v;
                    m_state++;
                    m_dwell_timer = 0;
                }
            }
            break;
        }
        case STATE_DWELL_THEN_RISE: {
            if (m_dwell_timer >= CAGE_LIFT_DWELL_FRAMES) {
                int snd = Audio::play_long(
                        m_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_WOODLIFT, m_cam_space_pos, 0
                );
                m_sound_handle = snd;
                m_pos.y += FX32_CONST(10);
                if (m_pos.y >= m_rest_pos_y) {
                    m_pos.y = m_rest_pos_y;
                    m_state = STATE_WAIT_PLAYER;
                    m_dwell_timer = 0;
                }
            } else {
                m_dwell_timer++;
            }
            break;
        }
        case STATE_PARKED:
            break;
    }

    update_model_pos_and_rot_y();
    if (is_clsn_in_range(0, 0)) {
        update_clsn_pos_and_rot();
    }
    m_mesh_collider.transform(m_clsn_mat, m_angle.y);
    m_player_on_top = 0;
    return 1;
}

s32 daObjWc_Obj05_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daObjWc_Obj05_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    g_wc_obj05_model_file.release();
    g_wc_obj05_collision_file.release();
    return 1;
}

ModelFileRef g_wc_obj05_model_file(ASSET_WC_OBJ05_BMD);
CollisionFileRef g_wc_obj05_collision_file(ASSET_WC_OBJ05_KCL);

extern "C" SpawnInfo<daObjWc_Obj05_c> g_profile_wc_obj05 = {
    da_obj_wc_obj05_c_class_init, 99, 275, 0x00000002, 0x00000000, 0x00250000, 0x02000000, 0x02000000
};
