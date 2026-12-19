enum DaUdliftCAssetId {
    ASSET_CV_UD_LIFT_BMD = 0x05db,
    ASSET_CV_UD_LIFT_KCL = 0x05dc,
    ASSET_RC_RIFT02_BMD = 0x06ab,
    ASSET_RC_RIFT02_KCL = 0x06ac,
    ASSET_TH_LIFT_BMD = 0x06bf,
    ASSET_TH_LIFT_KCL = 0x06c0
};

#include "game/actors/platform/up_down_lift.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "audio/sound_ids.h"

#define STATE_WAIT 0
#define STATE_MOVE_UP 1
#define STATE_MOVE_DOWN 2
#define STATE_STOP 3
#define STATE_STOP_AT_BOTTOM 4

#define UDLIFT_MODE_FOLLOW 0
#define UDLIFT_MODE_PARK_BOTTOM 1
#define UDLIFT_MODE_UNUSED 2

#define UDLIFT_VARIANT_TERESA 0
#define UDLIFT_CLSN_SCALE 0x199
#define UDLIFT_TOP_SPEED FX32_CONST(10)
#define UDLIFT_ACCEL FX32_CONST(2)
#define UDLIFT_QUAKE_STRENGTH FX32_CONST(800)
#define UDLIFT_VARIANT_UDLIFT 1
#define UDLIFT_VARIANT_RC_RIFT02 2

#define ACTOR_PLAYER 191

typedef void (daUdlift_c::*MachineState)();

enum {
    UDLIFT_TERESA = 0x20,
    UDLIFT = 0x21,
    RC_RIFT02 = 0x83
};

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

extern ModelFileRef g_th_lift_model_file;
extern ModelFileRef g_cv_ud_lift_model_file;
extern ModelFileRef g_rc_rift02_model_file;
extern CollisionFileRef g_th_lift_collision_file;
extern CollisionFileRef g_cv_ud_lift_collision_file;
extern CollisionFileRef g_rc_rift02_collision_file;

extern SharedFileRef* const s_udlift_model_files[3] = {
    &g_th_lift_model_file,
    &g_cv_ud_lift_model_file,
    &g_rc_rift02_model_file,
};
extern SharedFileRef* const s_udlift_collision_files[3] = {
    &g_th_lift_collision_file,
    &g_cv_ud_lift_collision_file,
    &g_rc_rift02_collision_file,
};
extern CLPSBlock* s_udlift_clps_blocks[];
extern MachineState s_udlift_states[];

daUdlift_c* da_udlift_c_class_init_udlift_teresa()
{
    return new daUdlift_c();
}

daUdlift_c* da_udlift_c_class_init_udlift()
{
    return new daUdlift_c();
}

daUdlift_c* da_udlift_c_class_init_rc_rift02()
{
    return new daUdlift_c();
}

void daUdlift_c::on_mesh_clsn_touch(void* collider, daUdlift_c* self, daPly_c* player)
{
    self->latch_rider(player);
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

void daUdlift_c::latch_rider(daPly_c* player)
{
    if (is_player_actor(player)) {
        m_rider = player;
        m_is_ridden = 1;
    }
}

int daUdlift_c::init_resources()
{
    m_mode = UDLIFT_MODE_FOLLOW;
    if (is_actor_id(this, UDLIFT_TERESA)) {
        m_variant = UDLIFT_VARIANT_TERESA;
    } else if (is_actor_id(this, UDLIFT)) {
        m_variant = UDLIFT_VARIANT_UDLIFT;
    } else if (is_actor_id(this, RC_RIFT02)) {
        m_variant = UDLIFT_VARIANT_RC_RIFT02;
        m_mode = UDLIFT_MODE_PARK_BOTTOM;
    } else {
        return 0;
    }

    m_model.set_file(dExtSimpleModel_c::load_file(*s_udlift_model_files[m_variant]), 1, -1);
    update_clsn_pos_and_rot();
    m_mesh_collider.set_file(
            dBgW_Kc::load_file(*s_udlift_collision_files[m_variant]),
            m_clsn_mat,
            UDLIFT_CLSN_SCALE,
            m_angle.y,
            *s_udlift_clps_blocks[m_variant]
    );
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    m_mesh_collider.set_stood_on_callback((::on_stood_upon)&daUdlift_c::on_mesh_clsn_touch);
    m_rider = 0;
    m_state = STATE_WAIT;

    if (m_mode == UDLIFT_MODE_UNUSED)
        m_top_y = m_pos.y + ((u16)m_prev_angle.z << 12);
    else
        m_top_y = m_pos.y;
    m_bottom_y = m_top_y - ((u16)m_prev_angle.x << 12);
    m_middle_y = (m_top_y + m_bottom_y) / 2;
    m_is_at_bottom = 0;
    m_is_armed = 1;
    m_is_ridden = 0;
    m_sound_handle = 0;
    return 1;
}

int daUdlift_c::behavior()
{
    int old_state;

    m_closest_player = closest_player();
    old_state = m_state;
    (this->*s_udlift_states[old_state])();
    m_state_timer += 1;
    if (old_state != m_state)
        m_state_timer = 0;

    update_model_pos_and_rot_y();
    if (is_clsn_in_range(0, 0) != 0)
        update_clsn_pos_and_rot();

    if (m_state == STATE_WAIT || m_state == STATE_STOP || m_state == STATE_STOP_AT_BOTTOM) {
        if (m_rider != 0 && m_rider->is_in_air() == 0 && m_is_ridden == 0) {
            m_rider = 0;
            m_is_armed = 1;
        }
    }
    m_is_ridden = 0;
    if (m_closest_player != 0)
        m_player_pos_y = m_closest_player->m_pos.y;
    return 1;
}

int daUdlift_c::render()
{
    m_model.render(0);
    return 1;
}

int daUdlift_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();

    s_udlift_model_files[m_variant]->release();
    s_udlift_collision_files[m_variant]->release();
    return 1;
}

void daUdlift_c::state_wait()
{
    daPly_c* player;
    int middle_y;

    if (m_is_at_bottom == 0) {
        if (m_rider != 0 && m_is_armed == 1) {
            m_state = STATE_MOVE_DOWN;
            m_is_armed = 0;
            return;
        }
        player = m_closest_player;
        if (player == 0)
            return;
        middle_y = m_middle_y;
        if (player->m_pos.y > middle_y)
            return;
        if (is_actor_id(this, RC_RIFT02))
            return;
        if (m_player_pos_y > middle_y) {
            m_pos.y = m_bottom_y;
            m_is_at_bottom = 1;
        } else {
            m_state = STATE_MOVE_DOWN;
        }
        return;
    }

    if (m_rider != 0 && m_is_armed == 1) {
        m_state = STATE_MOVE_UP;
        m_is_armed = 0;
        return;
    }
    player = m_closest_player;
    if (player == 0)
        return;
    middle_y = m_middle_y;
    if (player->m_pos.y < middle_y)
        return;
    if (m_player_pos_y < middle_y) {
        m_pos.y = m_top_y;
        m_is_at_bottom = 0;
    } else {
        m_state = STATE_MOVE_UP;
    }
}

void daUdlift_c::state_move_up()
{
    FxVec3& camPos = m_cam_space_pos;
    m_sound_handle = Audio::play_long(m_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_MOVE, camPos, 0);
    approach_linear(m_speed.y, UDLIFT_TOP_SPEED, UDLIFT_ACCEL);
    m_pos.y += m_speed.y;
    if (m_pos.y < m_top_y)
        return;
    m_pos.y = m_top_y;
    m_is_at_bottom = 0;

    if (m_mode != UDLIFT_MODE_FOLLOW) {
        m_state = STATE_STOP;
        return;
    }
    if (m_closest_player != 0 && m_closest_player->m_pos.y <= m_middle_y) {
        m_state = STATE_MOVE_DOWN;
        return;
    }
    m_state = STATE_STOP;
}

void daUdlift_c::state_move_down()
{
    m_sound_handle = Audio::play_long(m_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_MOVE, m_cam_space_pos, 0);

    if (m_state_timer == 0 && is_actor_id(this, UDLIFT))
        Audio::play_bank3(NCS_SE_SCT_METALBALL_BOUND, m_cam_space_pos);

    approach_linear(m_speed.y, -UDLIFT_TOP_SPEED, -UDLIFT_ACCEL);
    m_pos.y += m_speed.y;
    if (m_pos.y > m_bottom_y)
        return;
    m_pos.y = m_bottom_y;
    m_is_at_bottom = 1;

    if (m_mode == UDLIFT_MODE_PARK_BOTTOM) {
        m_state = STATE_STOP_AT_BOTTOM;
        return;
    }
    if (m_mode == UDLIFT_MODE_UNUSED) {
        m_state = STATE_STOP;
        return;
    }
    if (m_closest_player != 0 && m_closest_player->m_pos.y >= m_middle_y) {
        m_state = STATE_MOVE_UP;
        return;
    }
    m_state = STATE_STOP;
}

void daUdlift_c::state_stop_at_bottom()
{
    m_speed.y = 0;
    if (m_state_timer == 0) {
        FxVec3& camPos = m_cam_space_pos;
        Audio::play_bank3(NCS_SE_SCT_LIFT_STOP, camPos);
        FxVec3 pos;
        pos.x = m_pos.x;
        pos.y = m_pos.y;
        pos.z = m_pos.z;
        earthquake(pos, UDLIFT_QUAKE_STRENGTH);
    }
    if (m_is_armed == 1)
        m_state = STATE_MOVE_UP;
}

void daUdlift_c::state_stop()
{
    m_speed.y = 0;
    if (m_state_timer == 0) {
        FxVec3& camPos = m_cam_space_pos;
        Audio::play_bank3(NCS_SE_SCT_LIFT_STOP, camPos);
        FxVec3 pos;
        pos.x = m_pos.x;
        pos.y = m_pos.y;
        pos.z = m_pos.z;
        earthquake(pos, UDLIFT_QUAKE_STRENGTH);
    }
    if (m_is_armed == 1)
        m_state = STATE_WAIT;
}

ModelFileRef g_th_lift_model_file(ASSET_TH_LIFT_BMD);
ModelFileRef g_cv_ud_lift_model_file(ASSET_CV_UD_LIFT_BMD);
ModelFileRef g_rc_rift02_model_file(ASSET_RC_RIFT02_BMD);
CollisionFileRef g_th_lift_collision_file(ASSET_TH_LIFT_KCL);
CollisionFileRef g_cv_ud_lift_collision_file(ASSET_CV_UD_LIFT_KCL);
CollisionFileRef g_rc_rift02_collision_file(ASSET_RC_RIFT02_KCL);
MachineState s_udlift_states[6] = {
    &daUdlift_c::state_wait, &daUdlift_c::state_move_up,        &daUdlift_c::state_move_down,
    &daUdlift_c::state_stop, &daUdlift_c::state_stop_at_bottom,
};
