enum DAObjWcObj02AssetId {
    ASSET_WC_OBJ02_BMD = 0x06ce,
    ASSET_WC_OBJ02_KCL = 0x06cf
};

#include "game/game_common.h"
#include "game/actors/platform/wet_dry_arrow_lift.h"
#include "game/game_decls.h"
#include "engine/file/shared_file_ref.h"
#include "game/actor/spawn_params.h"
#include "audio/sound_ids.h"

#define OBJ_WC_OBJ02_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT 60

#define OBJ_WC_OBJ02_CLSN_SCALE 0x199
#define OBJ_WC_OBJ02_STATE_MOVE_OUT 1
#define OBJ_WC_OBJ02_STATE_TURN_AT_END 2
#define OBJ_WC_OBJ02_STATE_MOVE_BACK 3
#define OBJ_WC_OBJ02_STATE_TURN_AT_HOME 4

enum DAObjWcObj02ActorId {
    ACTOR_PLAYER = 191,
};

void play_bank3_sound_at_position(unsigned int a, const FxVec3* p);

extern ModelFileRef g_wc_obj02_model_file;
extern CollisionFileRef g_wc_obj02_collision_file;
extern CLPSBlock s_obj_wc_obj02_clps;

daObjWc_Obj02_c* da_obj_wc_obj02_c_class_init()
{
    return new daObjWc_Obj02_c();
}

#pragma long_calls on
void daObjWc_Obj02_c::on_stood_upon(void* collider, daObjWc_Obj02_c* self, dActor_c* other)
{
    self->on_stood_on(other);
}
#pragma long_calls off

void daObjWc_Obj02_c::on_stood_on(dActor_c* other)
{
    unsigned char ok = other->actor_id_value == ACTOR_PLAYER;
    if (ok)
        m_triggered = 1;
}

int daObjWc_Obj02_c::init_resources()
{
    {
        BMDFile* bmd = dExtSimpleModel_c::load_file(g_wc_obj02_model_file);
        m_model.set_file(bmd, 1, -1);
    }
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    {
        KCLFile* kcl = dBgW_Kc::load_file(g_wc_obj02_collision_file);
        m_mesh_collider.set_file(kcl, m_clsn_mat, OBJ_WC_OBJ02_CLSN_SCALE, m_angle.y, s_obj_wc_obj02_clps);
    }
    {
        m_prev_angle.y += DEG(90);
        m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    }
    m_mesh_collider.set_stood_on_callback((::on_stood_upon)&on_stood_upon);
    m_travel_dist = 0;
    m_state_timer = 0;
    m_triggered = 0;
    m_state = 0;
    return 1;
}

int daObjWc_Obj02_c::behavior()
{
    switch (m_state) {
        case 0:
            if (m_triggered != 0) {
                play_bank3_sound_at_position(NCS_SE_SCT_MMLIFT_START, &m_cam_space_pos);
                m_state++;
            }
            m_horz_speed = FX32_CONST(10);
            break;
        case OBJ_WC_OBJ02_STATE_MOVE_OUT:
        case OBJ_WC_OBJ02_STATE_MOVE_BACK:
            update_pos(0);
            m_travel_dist += m_horz_speed;
            if (m_travel_dist >= FX32_CONST(375)) {
                m_travel_dist = 0;
                m_state++;
                m_state_timer = 0;
            }
            break;
        case OBJ_WC_OBJ02_STATE_TURN_AT_END:
        case OBJ_WC_OBJ02_STATE_TURN_AT_HOME:
            if (m_state_timer >= OBJ_WC_OBJ02_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT) {
                m_prev_angle.y += DEG(180);
                if (m_state == OBJ_WC_OBJ02_STATE_TURN_AT_HOME) {
                    m_state = 0;
                } else {
                    m_state++;
                    play_bank3_sound_at_position(NCS_SE_SCT_MMLIFT_START, &m_cam_space_pos);
                }
                m_state_timer = 0;
            } else {
                m_state_timer++;
            }
            break;
    }

    update_model_pos_and_rot_y();
    if (is_clsn_in_range_on_screen(FX32_CONST(256), 0) != 0) {
        update_clsn_pos_and_rot();
    }
    m_triggered = 0;
    return 1;
}

int daObjWc_Obj02_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjWc_Obj02_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    g_wc_obj02_model_file.release();
    g_wc_obj02_collision_file.release();
    return 1;
}

ModelFileRef g_wc_obj02_model_file(ASSET_WC_OBJ02_BMD);
CollisionFileRef g_wc_obj02_collision_file(ASSET_WC_OBJ02_KCL);

extern "C" SpawnInfo<daObjWc_Obj02_c> g_profile_wc_obj02 = {
    da_obj_wc_obj02_c_class_init, 96, 272, 0x00000002, 0x00000000, 0x00100000, 0x01000000, 0x01000000
};
