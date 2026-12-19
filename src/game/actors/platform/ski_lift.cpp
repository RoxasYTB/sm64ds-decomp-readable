enum DaObjSmLiftCAssetId {
    ASSET_SM_LIFT_BMD = 0x06b3,
    ASSET_SM_LIFT_KCL = 0x06b4
};

#include "game/actors/platform/ski_lift.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/path/path_cursor.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_player.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define OBJ_SM_LIFT_BEHAVIOR_PAUSE_TIMER_FRAMES 60
#define OBJ_SM_LIFT_INIT_RESOURCES_PAUSE_TIMER_FRAMES 60

#define OBJ_SM_LIFT_PATH_ID_PARAM_MASK 0xff

#define OBJ_SM_LIFT_POS_SHIFT 3
#define OBJ_SM_LIFT_MEGA_KILL_ANGLE DEG(45)
#define OBJ_SM_LIFT_TILT_STEP 0xc0
#define OBJ_SM_LIFT_NO_PATH 0xff

enum DaObjSmLiftCActorId {
    ACTOR_PLAYER = 191,
};

extern CLPSBlock s_obj_sm_lift_clps;

extern "C" {
int angle_delta(int, int);
}

extern ModelFileRef g_sm_lift_model_file;
extern CollisionFileRef g_sm_lift_collision_file;

#pragma defer_codegen off

daObjSm_Lift_c::~daObjSm_Lift_c()
{ }

void daObjSm_Lift_c::on_hit_by_mega_char(daPly_c& player)
{
    player.inc_mega_kill_count();
    kill_by_mega_char(player);
    m_angle.y = m_prev_angle.y + DEG(90);
}

void daObjSm_Lift_c::update_model_transform()
{
    FxVec3 t;
    vec3_asr(&t, &m_pos, OBJ_SM_LIFT_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, t.x, t.y, t.z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle.y);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_angle.x);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, DEG(90));
    m_model.mat4x3 = g_scratch_mtx;
}

s32 daObjSm_Lift_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    g_sm_lift_model_file.release();
    g_sm_lift_collision_file.release();
    return 1;
}

s32 daObjSm_Lift_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjSm_Lift_c::behavior()
{
    FxVec3 node_a, node_b, diff, scaled;
    s16 target;
    dActor_c* other;

    if (update_kill_by_mega_char(OBJ_SM_LIFT_MEGA_KILL_ANGLE, 0, 0, 0) != 0)
        return 1;

    if (dec_if_above0_byte(&m_pause_timer) == 0)
        m_moving = 1;

    other = m_touching_player;
    if (other != 0) {
        FxVec3* other_pos = &other->m_pos;
        int dist = vec3_horz_dist(&m_pos, other_pos);
        target = (s16)(FX_MUL(dist,
                              FX_CosIdx(
                                      (u16)(s16)angle_delta(vec3_horz_angle(&m_pos, other_pos), m_angle.y) >> 4
                              ))
                       / 256);
    } else {
        if (m_node_step > 0 && m_node_index == 1) {
            if (vec3_horz_dist(&m_pos, &m_base_pos) < FX32_CONST(16)) {
                m_moving = 0;
                m_pause_timer = OBJ_SM_LIFT_BEHAVIOR_PAUSE_TIMER_FRAMES;
            }
        }
        target = 0;
    }
    approach_linear(m_angle.x, target, OBJ_SM_LIFT_TILT_STEP);

    if (m_moving != 0) {
        int idx2;
        int reached;

        m_sound_id
                = Audio::play_long(m_sound_id, NCS_SEQARC_SCENE, NCS_SE_SCL_LIFTROLLER, m_cam_space_pos, 0);

        PathRef path;
        path.from_id(mPathId);

        {
            int step = m_node_step;
            int cur_idx = m_node_index;
            idx2 = cur_idx - step;
            reached = 0;
            if (step > 0) {
                if (idx2 < 0)
                    idx2 = m_node_count - 1;
            } else {
                if (idx2 >= m_node_count)
                    idx2 = 0;
            }
            path.get_node(node_a, cur_idx);
        }
        path.get_node(node_b, idx2);

        approach_asymptotic_min_step(
                &m_horz_speed, FX32_CONST(10), FX32_CONST(0.125), FX32_CONST(2), FX32_CONST(0.125)
        );

        vec3_sub(&diff, &m_pos, &node_a);
        {
            int len = VEC_Mag(&diff);
            if (len == 0 || len <= m_horz_speed) {
                m_pos.x = node_a.x;
                reached = 1;
                m_pos.y = node_a.y;
                m_pos.z = node_a.z;
            } else {
                int scale = FX_Div(m_horz_speed, len);
                vec3_mul_scalar(&scaled, &diff, scale);
                VEC_Subtract(&m_pos, &scaled, &m_pos);
            }
        }

        if (reached) {
            m_node_index += m_node_step;
            if (m_node_index < 0) {
                if (path.is_looping() != 0) {
                    m_node_index = m_node_count - 1;
                } else {
                    m_pause_timer = OBJ_SM_LIFT_BEHAVIOR_PAUSE_TIMER_FRAMES;
                    m_moving = 0;
                    m_node_step = 1;
                    m_node_index += m_node_step * 2;
                }
            }
            if (m_node_index >= m_node_count) {
                if (path.is_looping() != 0) {
                    m_node_index = 0;
                } else {
                    m_pause_timer = OBJ_SM_LIFT_BEHAVIOR_PAUSE_TIMER_FRAMES;
                    m_moving = 0;
                    m_node_step = -1;
                    m_node_index += m_node_step * 2;
                }
            }
        }
    } else {
        m_horz_speed = 0;
    }

    update_model_transform();

    if (is_clsn_in_range(0, 0) != 0) {
        update_clsn_pos_and_rot();
    }
    m_touching_player = 0;
    return 1;
}

s32 daObjSm_Lift_c::init_resources()
{
    mPathId = param1 & OBJ_SM_LIFT_PATH_ID_PARAM_MASK;
    if (mPathId == OBJ_SM_LIFT_NO_PATH)
        return 0;
    BMDFile* f = dExtSimpleModel_c::load_file(g_sm_lift_model_file);
    m_model.set_file(f, 1, -1);
    update_model_transform();
    update_clsn_pos_and_rot();
    KCLFile* kf = dBgW_Kc::load_file(g_sm_lift_collision_file);
    m_mesh_collider.set_file(kf, m_clsn_mat, FX32_CONST(1.0), m_angle.y, *(CLPSBlock*)&s_obj_sm_lift_clps);
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    m_mesh_collider.set_stood_on_callback(&on_stood_upon);
    m_pause_timer = OBJ_SM_LIFT_INIT_RESOURCES_PAUSE_TIMER_FRAMES;
    m_base_pos.x = m_pos.x;
    m_base_pos.y = m_pos.y;
    m_base_pos.z = m_pos.z;
    m_angle.y -= DEG(90);
    PathRef p;
    p.from_id(mPathId);
    m_node_count = p.count_points();
    m_node_step = 1;
    m_node_index += m_node_step;
    m_touching_player = 0;
    return 1;
}

void daObjSm_Lift_c::handle_player_contact(dActor_c* other)
{
    int isPlayer = other->actor_id_value == ACTOR_PLAYER;
    if (isPlayer)
        m_touching_player = other;
}

void daObjSm_Lift_c::on_stood_upon(dBgW* collider, dActor_c* self, dActor_c* other)
{
    static_cast<daObjSm_Lift_c*>(self)->handle_player_contact(other);
}

daObjSm_Lift_c* da_obj_sm_lift_c_class_init(void)
{
    return new daObjSm_Lift_c;
}

ModelFileRef g_sm_lift_model_file(ASSET_SM_LIFT_BMD);
CollisionFileRef g_sm_lift_collision_file(ASSET_SM_LIFT_KCL);
