#pragma defer_codegen off

#include "game/game_common.h"
#include "game/actors/platform/falling_block.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/actors/item/power_star.h"
#include "engine/particle/particle_engine.h"
#include "nitro/fx/fx_types.h"

#define OBJ_FALL_BLOCK_RESET_MOTION_STATE_TIMER_FRAMES 4
#define OBJ_FALL_BLOCK_KILL_STATE_TIMER_FRAMES 30
#define OBJ_FALL_BLOCK_ON_HIT_BY_MEGA_CHAR_RESPAWN_DELAY_FRAMES 10
#define OBJ_FALL_BLOCK_ON_HIT_BY_MEGA_CHAR_STATE_TIMER_FRAMES 60
#define OBJ_FALL_BLOCK_INIT_RESOURCES_FROM_STATE_TIMER_FRAMES 4

#define OBJ_FALL_BLOCK_CLSN_SCALE 0x199
#define OBJ_FALL_BLOCK_STAR_ID_PARAM_MASK 0xf
#define OBJ_FALL_BLOCK_PTCL 0x48
#define OBJ_FALL_BLOCK_PTCL_KM2 0x49
#define OBJ_FALL_BLOCK_SHAKE_FRAMES 4
#define OBJ_FALL_BLOCK_FALL_FRAMES 90
#define OBJ_FALL_BLOCK_BOB_PHASE_STEP DEG(67.5)
#define OBJ_FALL_BLOCK_SHAKE_STEP 0x80

enum {
    ACTOR_FL_KUZURE = 0x53,
    ACTOR_KM2_KUZURE = 0x8b,
    ACTOR_STAR = 0xb2
};

#include "engine/file/resource_spec.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define STATE_WAIT 0
#define STATE_SHAKE 1
#define STATE_FALL 2
#define STATE_GONE 3

#define MFLAG_OFF_SCREEN 0x8

extern "C" {
int angle_delta(int a, int b);
}

extern signed char g_current_sublevel;

void da_obj_fall_block_c_emit_deleting_destructor(daObjFallBlock_c* p)
{
    delete p;
}

void da_obj_fall_block_c_emit_destructor(daObjFallBlock_c* p)
{
    p->~daObjFallBlock_c();
}

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

static inline int is_off_screen(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_OFF_SCREEN) != 0;
}

void daObjFallBlock_c::link_group()
{
    if (m_group_linked != 0)
        return;
    dActor_c* r = dActor_c::find_with_actor_id(actor_id_value, 0);
    while (r) {
        if (r != this) {
            FxVec3* b = &r->m_pos;
            FxVec3* a = &m_pos;
            int ang = vec3_horz_angle(a, b);
            if (vec3_dist(a, b) < FX32_CONST(150)) {
                if (angle_delta(ang, m_angle.y) < DEG(90))
                    m_next_in_group = (daObjFallBlock_c*)r;
                else
                    m_prev_in_group = (daObjFallBlock_c*)r;
            }
        }
        r = dActor_c::find_with_actor_id(actor_id_value, r);
    }
    m_group_linked = 1;
}

void daObjFallBlock_c::poll_linked_star()
{
    dActor_c* a = dActor_c::find_with_id(m_linked_star_id);
    if (a == 0) {
        mark_for_destruction();
        return;
    }
    if (static_cast<daStar_c*>(a)->m_state == daStar_c::STATE_IDLE)
        m_suppressed = 0;
}

void daObjFallBlock_c::find_linked_star()
{
    dActor_c* star;
    star = dActor_c::find_with_actor_id(ACTOR_STAR, 0);
    while (star) {
        if (static_cast<daStar_c*>(star)->mStarID == (create_param & OBJ_FALL_BLOCK_STAR_ID_PARAM_MASK)) {
            m_linked_star_id = star->unique_id;
        }
        star = dActor_c::find_with_actor_id(ACTOR_STAR, star);
    }
}

void daObjFallBlock_c::reset_motion()
{
    m_state = STATE_WAIT;
    m_angle.x = 0;
    m_angle.z = 0;
    m_shake_x = 0;
    m_tilt_vel_z = 0;
    m_speed.x = 0;
    m_speed.y = 0;
    m_speed.z = 0;
    m_state_timer = OBJ_FALL_BLOCK_RESET_MOTION_STATE_TIMER_FRAMES;
}

void daObjFallBlock_c::kill()
{
    FxVec3 pos;
    FxVec3 dust_pos;
    pos.x = m_pos.x;
    pos.y = m_pos.y;
    pos.z = m_pos.z;
    pos.y += FX32_CONST(50);
    u32 id = OBJ_FALL_BLOCK_PTCL;
    if (is_actor_id(this, ACTOR_KM2_KUZURE)) {
        id = OBJ_FALL_BLOCK_PTCL_KM2;
    }
    ParticleFx::EffectSystem::new_simple(id, pos.x, pos.y, pos.z);
    dust_pos.x = pos.x;
    dust_pos.y = pos.y;
    dust_pos.z = pos.z;
    poof_dust_at(dust_pos);
    Audio::play_bank3(NCS_SE_SCT_BLOCK_BURST, m_cam_space_pos);
    m_state_timer = OBJ_FALL_BLOCK_KILL_STATE_TIMER_FRAMES;
    m_pos.x = m_rest_pos.x;
    m_pos.y = m_rest_pos.y;
    m_pos.z = m_rest_pos.z;
    m_ready = 0;
}

void daObjFallBlock_c::apply_model_xyz()
{
    matrix4_x3_from_rotation_xyz_ext(&m_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

void daObjFallBlock_c::on_hit_by_mega_char(daPly_c& player)
{
    if (m_respawn_delay != 0)
        return;
    kill();
    m_respawn_delay = OBJ_FALL_BLOCK_ON_HIT_BY_MEGA_CHAR_RESPAWN_DELAY_FRAMES;
    m_state = STATE_GONE;
    m_state_timer = OBJ_FALL_BLOCK_ON_HIT_BY_MEGA_CHAR_STATE_TIMER_FRAMES;
}

s32 daObjFallBlock_c::cleanup_resources_from(ResourceSpec* files)
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    files->model->release();
    files->collision->release();
    return 1;
}

s32 daObjFallBlock_c::render()
{
    if (m_suppressed)
        return 1;
    if (m_state == STATE_GONE)
        return 1;
    m_model.render(0);
    return 1;
}

s32 daObjFallBlock_c::behavior()
{
    int all;
    daObjFallBlock_c* p;
    daObjFallBlock_c* q;
    s16 yaw;
    int dist;
    int thresh;
    s16 sinv;
    void* pl;

    if (is_actor_id(this, ACTOR_FL_KUZURE)) {
        if (m_suppressed != 0) {
            if (m_linked_star_id == 0)
                find_linked_star();
            else
                poll_linked_star();
            return 1;
        }
    }

    link_group();
    if (m_respawn_delay != 0) {
        if (dec_if_above0_byte(&m_respawn_delay) == 0) {
            if (m_mesh_collider.is_enabled() != 0)
                m_mesh_collider.disable();
        }
        return 1;
    }

    if (!is_actor_id(this, ACTOR_FL_KUZURE)) {
        if (m_prev_in_group == 0) {
            p = this;
            all = 1;
            while (1) {
                if (p->m_ready == 0) {
                    all = 0;
                    break;
                }
                p = p->m_next_in_group;
                if (p == 0)
                    break;
            }
            if (all != 0) {
                q = this;
                while (1) {
                    if (q == 0)
                        break;
                    q->reset_motion();
                    q = q->m_next_in_group;
                }
            }
        }
    }

    switch (m_state) {
        case STATE_WAIT:
            if (m_shake_requested != 0) {
                m_ready = 0;
                m_state_timer = OBJ_FALL_BLOCK_SHAKE_FRAMES;
                m_state++;
            }
            break;

        case STATE_SHAKE:
            if (dec_if_above0_short(&m_state_timer) == 0) {
                m_state++;
                Audio::play_bank3(NCS_SE_SCT_BRIDGEFALL, m_cam_space_pos);
                m_state_timer = OBJ_FALL_BLOCK_FALL_FRAMES;
            } else {
                sinv = FX_SinIdx((u16)m_bob_phase >> 4);

                m_pos.y = m_rest_pos.y + FX_MUL(sinv, FX32_CONST(25));
                m_bob_phase += OBJ_FALL_BLOCK_BOB_PHASE_STEP;
            }
            break;

        case STATE_FALL:
            if (m_angle.x < DEG(5.625)) {
                m_shake_x += OBJ_FALL_BLOCK_SHAKE_STEP;
            } else {
                if (m_mesh_collider.is_enabled() != 0)
                    m_mesh_collider.disable();
            }
            yaw = m_angle.z;
            if (yaw > -DEG(5.625)) {
                if (yaw < DEG(5.625)) {
                    m_tilt_vel_z += DEG(0.3515625);
                }
            }
            m_angle.x += m_shake_x;
            m_angle.z += m_tilt_vel_z;
            update_pos(0);
            if (dec_if_above0_short(&m_state_timer) == 0) {
                m_pos.x = m_rest_pos.x;
                m_pos.y = m_rest_pos.y;
                m_pos.z = m_rest_pos.z;
                m_state++;
            } else {
                if (m_pos.y < m_kill_y) {
                    kill();
                    m_pos.x = m_rest_pos.x;
                    m_pos.y = m_rest_pos.y;
                    m_pos.z = m_rest_pos.z;
                    m_state++;
                }
            }
            break;

        case STATE_GONE:
            m_pos.x = m_rest_pos.x;
            m_pos.y = m_rest_pos.y;
            m_pos.z = m_rest_pos.z;
            if (!is_actor_id(this, ACTOR_FL_KUZURE)) {
                pl = closest_player();
                dist = vec3_horz_dist(&m_rest_pos, &((dActor_c*)pl)->m_pos);
                thresh = FX32_CONST(650);
                if (g_current_sublevel == SUBLEVEL_EX_L_MAP)
                    thresh = FX32_CONST(10);
                if (is_off_screen(this) && dist > thresh)
                    m_ready = 1;
                else
                    m_ready = 0;
            }
            break;

        default:
            break;
    }

    apply_model_xyz();
    if (m_state <= STATE_SHAKE) {
        if (is_clsn_in_range(0, 0) != 0)
            update_clsn_pos_and_rot();
    }
    m_shake_requested = 0;
    return 1;
}

s32 daObjFallBlock_c::init_resources_from(ResourceSpec* fp)
{
    FxVec3 v;
    int on;
    int y;

    m_model.set_file(dExtSimpleModel_c::load_file(*fp->model), 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    m_mesh_collider.set_file(
            dBgW_Kc::load_file(*fp->collision), m_clsn_mat, OBJ_FALL_BLOCK_CLSN_SCALE, m_angle.y, *fp->clps
    );
    m_mesh_collider.set_stood_on_callback(&on_stood_upon);
    v.x = m_pos.x;
    y = m_pos.y;
    v.y = y;
    v.z = m_pos.z;
    v.y = y - FX32_CONST(100);
    {
        dBgCh_Gnd rc;
        rc.set_obj_and_pos(v, 0);
        m_kill_y = v.y;
        if (rc.detect_clsn())
            m_kill_y = rc.clsn_y;
        m_vert_accel = -FX32_CONST(4);
        m_terminal_velocity = -FX32_CONST(200);
        on = 1;
        m_state_timer = OBJ_FALL_BLOCK_INIT_RESOURCES_FROM_STATE_TIMER_FRAMES;
        m_ready = on;
        m_rest_pos.x = m_pos.x;
        m_rest_pos.y = m_pos.y;
        m_rest_pos.z = m_pos.z;
        m_linked_star_id = 0;
        if (actor_id_value != ACTOR_FL_KUZURE)
            on = 0;
        if (on != 0)
            m_suppressed = 1;
    }
    return 1;
}

void daObjFallBlock_c::request_shake(dActor_c* other)
{
    m_shake_requested = 1;
}

#pragma long_calls on
void daObjFallBlock_c::on_stood_upon(dBgW* collider, dActor_c* block, dActor_c* other)
{
    static_cast<daObjFallBlock_c*>(block)->request_shake(other);
}
#pragma long_calls off
