enum DALinelift2AssetId {
    ASSET_KM2_SUSUMU_BMD = 0x0669,
    ASSET_KM2_SUSUMU_KCL = 0x066a,
    ASSET_KM3_RIFT_BMD = 0x0683,
    ASSET_KM3_RIFT_KCL = 0x0684
};

#include "game/actors/platform/line_lift.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/approach.h"
#include "engine/math/calc.h"
#include "msl/msl_core.h"
#include "nitro/fx/fx_trigonometry.h"

#define LINELIFT2_CLSN_SCALE 0x199
#define LINELIFT2_PATH_ID_PARAM_MASK 15
#define LINELIFT2_TURN_BACK_NODES 2

#define STATE_WAIT 0
#define STATE_FORWARD 1
#define STATE_RETURN 2

struct Vec3;

typedef void (daLinelift2_c::*state_func)();

extern CollisionFileRef g_km3_rift_collision_file;
extern CollisionFileRef g_km2_susumu_collision_file;
extern ModelFileRef g_km3_rift_model_file;
extern ModelFileRef g_km2_susumu_model_file;
extern SharedFileRef* const g_linelift2_collision_files[2] = {
    &g_km3_rift_collision_file,
    &g_km2_susumu_collision_file,
};
extern SharedFileRef* const g_linelift2_model_files[2] = {
    &g_km3_rift_model_file,
    &g_km2_susumu_model_file,
};
extern CLPSBlock s_km3_rift_clps_block;
extern CLPSBlock s_km2_susumu_clps_block;
CLPSBlock* g_linelift2_clps_blocks[2] = {
    &s_km3_rift_clps_block,
    &s_km2_susumu_clps_block,
};
extern state_func g_linelift2_state_funcs[];

enum {
    kPlayerActorID = 0xbf,
    WAIT_FRAMES = 20,
    RIDE_SPEED = 0xa000,
};

static const int c_sink_depth = 0x1e000;
static const int c_sink_rate = 0x5000;

daLinelift2_c* da_linelift2_c_class_init_km3_lift()
{
    return new daLinelift2_c();
}

daLinelift2_c* da_linelift2_c_class_init_km2_susumu()
{
    return new daLinelift2_c();
}

#pragma long_calls on
void daLinelift2_c::on_stood_upon(dBgW* collider, dActor_c* lift, dActor_c* rider)
{
    ((daLinelift2_c*)lift)->on_stood_on(rider);
}
#pragma long_calls off

void daLinelift2_c::on_stood_on(dActor_c* rider)
{
    unsigned char isPlayer = rider->actor_id_value == kPlayerActorID;
    if (isPlayer)
        m_is_pressed = 1;
}

int daLinelift2_c::init_resources()
{
    m_variant = create_param >> 8;
    m_model.set_file(dExtSimpleModel_c::load_file(*g_linelift2_model_files[m_variant]), 1, -1);

    m_mesh_collider.set_file(
            dBgW_Kc::load_file(*g_linelift2_collision_files[m_variant]),
            m_clsn_mat,
            LINELIFT2_CLSN_SCALE,
            m_angle.y,
            *g_linelift2_clps_blocks[m_variant]
    );

    update_clsn_pos_and_rot();
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_velocity);
    m_mesh_collider.set_stood_on_callback(&on_stood_upon);

    m_path_ptr.from_id(create_param & LINELIFT2_PATH_ID_PARAM_MASK);
    m_node_count = m_path_ptr.count_points();
    m_node_index = 0;
    m_base_pos.x = m_pos.x;
    m_base_pos.y = m_pos.y;
    m_base_pos.z = m_pos.z;
    m_path_ptr.get_node(m_target_pos, m_node_index);

    if (vec3_equal(&m_target_pos, &m_base_pos)) {
        m_node_index++;
        m_path_ptr.get_node(m_target_pos, m_node_index);
    }

    m_base_angle_y = m_angle.y;
    m_sink_offset_y = 0;
    m_is_pressed = 0;
    return 1;
}

int daLinelift2_c::behavior()
{
    int old = m_state;
    (this->*g_linelift2_state_funcs[old])();
    m_state_timer += 1;

    if (old != m_state) {
        m_state_timer = 0;
        m_mesh_collider.set_before_clsn_callback(0);
    } else {
        m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_velocity);
    }
    if (m_variant == 0) {
        int saved = m_pos.y;
        approach_linear(m_sink_offset_y, m_is_pressed ? c_sink_depth : 0, c_sink_rate);
        m_pos.y -= m_sink_offset_y;
        m_pos.y = saved;
    }
    update_model_pos_and_rot_y();
    if (is_clsn_in_range(0, 0) != 0)
        update_clsn_pos_and_rot();
    m_is_pressed = 0;
    return 1;
}

int daLinelift2_c::render()
{
    m_model.render(0);
    return 1;
}

int daLinelift2_c::cleanup_resources()
{
    g_linelift2_model_files[m_variant]->release();
    g_linelift2_collision_files[m_variant]->release();
    m_mesh_collider.disable();
    return 1;
}

void daLinelift2_c::state_wait()
{
    if (m_is_pressed != 0) {
        if (m_state_timer <= WAIT_FRAMES)
            return;
        m_state = STATE_FORWARD;
        m_horz_speed = RIDE_SPEED;
        FxVec3 target, base;
        target.x = m_target_pos.x;
        target.y = m_target_pos.y;
        target.z = m_target_pos.z;
        base.x = m_base_pos.x;
        base.y = m_base_pos.y;
        base.z = m_base_pos.z;
        set_velocity_toward(&target, &base);
        return;
    }
    m_state_timer = 0;
}

void daLinelift2_c::state_forward()
{
    if (step_along_path() == -1) {
        m_state = STATE_RETURN;
    }
    s16 old = m_angle.y;
    m_angle.y = m_base_angle_y;
    if (old != m_angle.y) {
        m_mesh_collider.set_before_clsn_callback(0);
    } else {
        m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_velocity);
    }
}

void daLinelift2_c::state_return()
{
    s16 old = m_angle.y;
    m_angle.y = m_base_angle_y + DEG(180);
    if (old != m_angle.y) {
        m_mesh_collider.set_before_clsn_callback(0);
    } else {
        m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_velocity);
    }
    if (m_variant == 0 && m_state_timer < WAIT_FRAMES)
        return;
    if (step_along_path() != -1)
        return;
    if (m_variant != 0) {
        m_state = STATE_FORWARD;
        return;
    }
    m_state = STATE_WAIT;
    m_angle.y = m_base_angle_y;
}

int daLinelift2_c::step_along_path()
{
    int result;
    VEC_Add(&m_pos, &m_speed, &m_pos);
    if (vec3_dist(&m_pos, &m_target_pos) < (m_horz_speed >> 1)) {
        result = 1;
        m_base_pos.x = m_target_pos.x;
        m_base_pos.y = m_target_pos.y;
        m_base_pos.z = m_target_pos.z;
        m_pos.x = m_base_pos.x;
        m_pos.y = m_base_pos.y;
        m_pos.z = m_base_pos.z;
        if (m_state == STATE_FORWARD) {
            m_node_index++;
            if (m_node_index >= m_node_count) {
                m_node_index = m_node_count - LINELIFT2_TURN_BACK_NODES;
                result = -1;
            }
        } else {
            m_node_index--;
            if (m_node_index < 0) {
                m_node_index = result;
                result = -1;
            }
        }
        m_path_ptr.get_node(m_target_pos, m_node_index);
        {
            FxVec3 target, base;
            target.x = m_target_pos.x;
            target.y = m_target_pos.y;
            target.z = m_target_pos.z;
            base.x = m_base_pos.x;
            base.y = m_base_pos.y;
            base.z = m_base_pos.z;
            set_velocity_toward(&target, &base);
        }
        return result;
    }
    clamp_pos_to_world_bounds();
    return 0;
}

void daLinelift2_c::set_velocity_toward(const FxVec3* to, const FxVec3* from)
{
    FxVec3 d;
    vec3_sub(&d, to, from);
    m_prev_angle.y = CoreLib::atan2(d.x, d.z);
    m_prev_angle.x = CoreLib::atan2(d.y, vec3_horz_len(&d));
    s32 horz = FX_MUL(m_horz_speed, FX_CosIdx((u16)m_prev_angle.x >> 4));
    m_speed.x = FX_MUL(horz, FX_SinIdx((u16)m_prev_angle.y >> 4));
    m_speed.y = FX_MUL(m_horz_speed, FX_SinIdx((u16)m_prev_angle.x >> 4));
    m_speed.z = FX_MUL(horz, FX_CosIdx((u16)m_prev_angle.y >> 4));
}

ModelFileRef g_km3_rift_model_file(ASSET_KM3_RIFT_BMD);
ModelFileRef g_km2_susumu_model_file(ASSET_KM2_SUSUMU_BMD);
CollisionFileRef g_km3_rift_collision_file(ASSET_KM3_RIFT_KCL);
CollisionFileRef g_km2_susumu_collision_file(ASSET_KM2_SUSUMU_KCL);

state_func g_linelift2_state_funcs[3] = {
    &daLinelift2_c::state_wait,
    &daLinelift2_c::state_forward,
    &daLinelift2_c::state_return,
};
