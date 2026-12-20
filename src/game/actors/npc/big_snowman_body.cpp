#include "game/game_common.h"
#include "audio/sound_ids.h"
#include "game/actors/npc/big_snowman_body.h"
#include "game/actor/spawn_params.h"
#include "game/actors/npc/big_snowman_head.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/player/player_actor.h"
#include "engine/collision/surface_hit.h"
#include "audio/sound_player.h"
#include "engine/particle/particle_engine.h"
#include "engine/collision/view_culling.h"
#include "engine/math/approach.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"
#include "game/player/player_dialog_ids.h"

#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_OFF_SCREEN 0x8

#define ACTOR_PLAYER 191
#define ACTOR_BIG_SNOWMAN_HEAD 273

#define SNM_BDY_UNUSED_TIMER_START 0x5a
#define SNM_BDY_PARAM_MASK 0xff
#define SNM_BDY_TALK_WAIT 21
#define SNM_BDY_MSG_TALK 0xb0
#define SNM_BDY_GROW_STEP 0x11
#define SNM_BDY_TURN_SHIFT 2
#define SNM_BDY_POS_SHIFT 3
#define SNM_BDY_SHADOW_ALPHA 0xf

extern "C" {
extern dClipper g_clipper;
extern Mat4x3 g_view_mtx;
}

enum BgSnmBdyAssetId {
    ASSET_BIG_SNOWMAN_BODY_BMD = 0x02ad
};

ModelFileRef g_bg_snm_bdy_model_file(ASSET_BIG_SNOWMAN_BODY_BMD);

#define SNM_BDY_STATE_WAIT 0
#define SNM_BDY_STATE_TALK 1
#define SNM_BDY_STATE_ROLL 2
#define SNM_BDY_STATE_JUMP_TO_HEAD 3
#define SNM_BDY_STATE_ROLL_OFF 4
#define SNM_BDY_STATE_RESPAWN 5

daBgSnmBdy_c::StateStep g_bg_snm_bdy_states[6] = {
    { &daBgSnmBdy_c::init_wait, &daBgSnmBdy_c::update_wait },
    { &daBgSnmBdy_c::init_talk, &daBgSnmBdy_c::update_talk },
    { &daBgSnmBdy_c::init_roll, &daBgSnmBdy_c::update_roll },
    { &daBgSnmBdy_c::init_jump_to_head, &daBgSnmBdy_c::update_jump_to_head },
    { &daBgSnmBdy_c::init_roll_off, &daBgSnmBdy_c::update_roll_off },
    { &daBgSnmBdy_c::init_respawn, &daBgSnmBdy_c::update_respawn },
};

FxVec3 g_bg_snm_bdy_reach_point(-0xad0000, 0x290000, -0x9d0000);
FxVec3 g_bg_snm_bdy_landing_point(-0x1004000, -0x591000, 0x6fe000);

static inline int FX_Mul(int v1, int v2)
{
    return (int)(((s64)v1 * v2 + 0x800) >> 12);
}

static inline int FX_Mul32x64c(int value, s64 factor)
{
    return (int)(((s64)value * factor + 0x80000000LL) >> 32);
}

#define FX64C_PI 0x00000003243F6A89LL

#define ANGLE_FULL_TURN 0xffff

static inline int is_off_screen(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_OFF_SCREEN) != 0;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

static inline short abs_angle(short angle)
{
    if (angle < 0)
        angle = -angle;
    return angle;
}

daBgSnmBdy_c* da_bg_snm_bdy_c_class_init()
{
    return new daBgSnmBdy_c();
}

SpawnInfo<daBgSnmBdy_c> g_profile_big_snowman_body
        = { da_bg_snm_bdy_c_class_init, 0x0112, 0x0085, 2, 0x82000, 0x82000, 0x01000000, 0x01000000 };

int daBgSnmBdy_c::init_resources()
{
    FxVec3 pos;
    BMDFile* file = dExtSimpleModel_c::load_file(g_bg_snm_bdy_model_file);
    m_model.set_file(file, 1, 1);
    if (m_shadow_model.init_cylinder() == 0)
        return 0;
    m_cylinder.init(this, FX32_CONST(130), FX32_CONST(260), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);
    m_with_mesh_clsn.init(this, FX32_CONST(130), FX32_CONST(130), 0, 0);
    pos.x = m_pos.x;
    pos.y = m_pos.y;
    pos.z = m_pos.z;
    pos.y += FX32_CONST(20);
    dBgCh_Gnd ground;
    ground.set_obj_and_pos(pos, 0);
    if (ground.detect_clsn())
        m_pos.y = ground.clsn_y;
    else
        m_pos.y = pos.y;
    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_home_angle_x = m_angle.x;
    m_home_angle_y = m_angle.y;
    m_home_angle_z = m_angle.z;
    m_unused_timer = SNM_BDY_UNUSED_TIMER_START;
    set_state(SNM_BDY_STATE_WAIT);
    m_talk_player = 0;
    m_shadow_mat = g_identity_matrix4x3;
    update_model();
    m_path.from_id(create_param & SNM_BDY_PARAM_MASK);
    return 1;
}

int daBgSnmBdy_c::behavior()
{
    call_state_behavior();
    m_cylinder.clear();
    m_cylinder.refresh_frame();
    update_model();
    return 1;
}

int daBgSnmBdy_c::render()
{
    m_model.render(&m_scale);
    return 1;
}

void daBgSnmBdy_c::on_pending_destroy()
{ }

int daBgSnmBdy_c::cleanup_resources()
{
    g_bg_snm_bdy_model_file.release();
    return 1;
}

void daBgSnmBdy_c::set_state(int state)
{
    m_state = &g_bg_snm_bdy_states[state];
    call_state_init();
}

void daBgSnmBdy_c::call_state_init()
{
    (this->*m_state->m_init_slot)();
}

void daBgSnmBdy_c::call_state_behavior()
{
    (this->*m_state->m_behavior_slot)();
}

int daBgSnmBdy_c::init_wait()
{
    m_vert_accel = 0;
    m_terminal_velocity = 0;
    m_scale.x = FX32_CONST(0.5);
    m_scale.y = FX32_CONST(0.5);
    m_scale.z = FX32_CONST(0.5);
    m_radius = FX_Mul(m_scale.x, FX32_CONST(130));
    m_cylinder.radius = m_radius;
    m_cylinder.height = m_radius << 1;
    m_with_mesh_clsn.set_radius(m_radius);
    m_with_mesh_clsn.set_height(m_radius);
    set_ranges(m_radius, m_radius, FX32_CONST(4096), FX32_CONST(4096));
    m_flags |= MFLAG_CLIP_BEHAVIOR;
    m_state_value = SNM_BDY_STATE_WAIT;
    return 1;
}

int daBgSnmBdy_c::update_wait()
{
    daPly_c* player = closest_player();
    if (vec3_horz_dist(&m_pos, &player->m_pos) < FX32_CONST(270)) {
        if (player->start_talk(*this, 1)) {
            m_talk_player = player;
            set_state(SNM_BDY_STATE_TALK);
        }
    }
    return 1;
}

int daBgSnmBdy_c::init_talk()
{
    m_substate = 0;
    m_state_timer = SNM_BDY_TALK_WAIT;
    m_state_value = SNM_BDY_STATE_TALK;
    return 1;
}

int daBgSnmBdy_c::update_talk()
{
    FxVec3 message_pos;
    message_pos.x = m_pos.x;
    message_pos.y = m_pos.y;
    message_pos.z = m_pos.z;
    message_pos.y += FX32_CONST(150);
    switch (m_substate) {
        case 0:
            if (m_talk_player->show_message(*this, SNM_BDY_MSG_TALK, &message_pos, 0, 0) == 0)
                break;
            m_substate++;
            break;
        case 1:
            if (m_talk_player->get_talk_state() != PLAYER_TALK_NONE)
                break;
            m_substate++;
            break;
        case 2:
            if (dec_if_above0_short(&m_state_timer) == 0)
                set_state(SNM_BDY_STATE_ROLL);
            break;
    }
    return 1;
}

int daBgSnmBdy_c::init_roll()
{
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_flags &= ~MFLAG_CLIP_BEHAVIOR;
    m_path_node = 0;
    m_horz_speed = 0;
    m_state_value = SNM_BDY_STATE_ROLL;
    return 1;
}

int daBgSnmBdy_c::update_roll()
{
    int growScale;
    int new_scale;
    approach_linear(m_horz_speed, FX32_CONST(40), FX32_CONST(0.25));
    if (dec_if_above0_short(&m_state_timer) == 0) {
        growScale = m_scale.x;
        approach_linear(growScale, FX32_CONST(1.5), SNM_BDY_GROW_STEP);
        new_scale = growScale;
        m_scale.x = new_scale;
        m_scale.y = new_scale;
        m_scale.z = new_scale;
        m_radius = FX_Mul(growScale, FX32_CONST(130));
        m_cylinder.radius = m_radius;
        m_cylinder.height = m_radius << 1;
        m_with_mesh_clsn.set_radius(m_radius);
        m_with_mesh_clsn.set_height(m_radius);
        set_ranges(m_radius, m_radius, FX32_CONST(4096), FX32_CONST(4096));
    }
    if (advance_path() != 0) {
        if (m_player_reached_path != 0 && is_player_near_center() != 0)
            set_state(SNM_BDY_STATE_JUMP_TO_HEAD);
        else
            set_state(SNM_BDY_STATE_ROLL_OFF);
    }
    ParticleFx::running_sliding_dust_at(m_pos.x, m_pos.y, m_pos.z);
    m_sound_id = Audio::play_long(m_sound_id, NCS_SEQARC_SCENE, NCS_SE_SCL_ROCKROLL, m_cam_space_pos, 0);
    update_roll_angle();
    update_pos(&m_cylinder);
    update_ground_collision(&m_with_mesh_clsn);
    hurt_player();
    if (m_player_reached_path == 0) {
        if (vec3_dist(&g_bg_snm_bdy_reach_point, &m_talk_player->m_pos) < FX32_CONST(768))
            m_player_reached_path = 1;
    }
    return 1;
}

int daBgSnmBdy_c::init_jump_to_head()
{
    m_substate = 0;
    m_state_value = SNM_BDY_STATE_JUMP_TO_HEAD;
    return 1;
}

int daBgSnmBdy_c::update_jump_to_head()
{
    switch (m_substate) {
        case 0: {
            int dist_to_landing = vec3_horz_dist(&g_bg_snm_bdy_landing_point, &m_pos);
            update_angle(
                    m_angle.y,
                    vec3_horz_angle(&m_pos, &g_bg_snm_bdy_landing_point),
                    SNM_BDY_TURN_SHIFT,
                    DEG(8.4375)
            );
            m_prev_angle.y = m_angle.y;
            ParticleFx::running_sliding_dust_at(m_pos.x, m_pos.y, m_pos.z);
            m_sound_id
                    = Audio::play_long(m_sound_id, NCS_SEQARC_SCENE, NCS_SE_SCL_ROCKROLL, m_cam_space_pos, 0);
            if (dist_to_landing < FX32_CONST(380)) {
                daBgSnmHed_c* head = (daBgSnmHed_c*)dActor_c::find_with_actor_id(ACTOR_BIG_SNOWMAN_HEAD, 0);
                head->m_body_arriving = 1;
                play_bank3_sound_at(NCS_SE_SCT_GYK_JUMP, &m_cam_space_pos);
                m_speed.y = FX32_CONST(29);
                m_horz_speed = FX32_CONST(14);
                m_substate++;
            }
        } break;
        case 1:
            if (m_with_mesh_clsn.just_hit_ground() != 0) {
                FxVec3 land_pos;
                land_pos.x = m_pos.x;
                land_pos.y = m_pos.y;
                land_pos.z = m_pos.z;
                earthquake(land_pos, FX32_CONST(1500));
                m_pos.x = g_bg_snm_bdy_landing_point.x;
                m_pos.y = g_bg_snm_bdy_landing_point.y;
                m_pos.z = g_bg_snm_bdy_landing_point.z;
                m_angle.x = 0;
                m_angle.y = DEG(-90);
                m_horz_speed = 0;
                m_substate++;
            }
            break;
        case 2:
        default:
            break;
    }

    update_roll_angle();
    update_pos(&m_cylinder);
    update_ground_collision(&m_with_mesh_clsn);
    hurt_player();
    return 1;
}

int daBgSnmBdy_c::init_roll_off()
{
    m_flags &= ~MFLAG_CLIP_BEHAVIOR;
    m_state_value = SNM_BDY_STATE_ROLL_OFF;
    return 1;
}

int daBgSnmBdy_c::update_roll_off()
{
    approach_linear(m_horz_speed, FX32_CONST(40), FX32_CONST(0.25));
    ParticleFx::running_sliding_dust_at(m_pos.x, m_pos.y, m_pos.z);
    m_sound_id = Audio::play_long(m_sound_id, NCS_SEQARC_SCENE, NCS_SE_SCL_ROCKROLL, m_cam_space_pos, 0);
    update_roll_angle();
    update_pos(&m_cylinder);
    update_ground_collision(&m_with_mesh_clsn);
    hurt_player();
    if (m_pos.y < -FX32_CONST(7324.21875))
        set_state(SNM_BDY_STATE_RESPAWN);
    return 1;
}

int daBgSnmBdy_c::init_respawn()
{
    m_flags &= ~MFLAG_CLIP_BEHAVIOR;
    m_state_value = SNM_BDY_STATE_RESPAWN;
    return 1;
}

int daBgSnmBdy_c::update_respawn()
{
    if (!is_off_screen(this))
        return 1;
    FxVec3 clip_result;
    FxVec3 home_pos;
    vec3_asr(&home_pos, &m_home_pos, SNM_BDY_POS_SHIFT);
    if (g_clipper.transform_and_clip(g_view_mtx, home_pos, FX32_CONST(31.25), clip_result) < FX32_CONST(4500))
        return 1;
    m_pos.x = m_home_pos.x;
    m_pos.y = m_home_pos.y;
    m_pos.z = m_home_pos.z;
    m_angle.x = m_home_angle_x;
    m_angle.y = m_home_angle_y;
    m_angle.z = m_home_angle_z;
    m_prev_angle.x = m_angle.x;
    m_prev_angle.y = m_angle.y;
    m_prev_angle.z = m_angle.z;
    m_talk_player = 0;
    set_state(SNM_BDY_STATE_WAIT);
    return 1;
}

void daBgSnmBdy_c::update_model()
{
    matrix4_x3_from_rotation_xyz_ext(&m_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = (m_pos.y + m_radius) >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
    m_shadow_mat.t.x = m_pos.x >> 3;
    m_shadow_mat.t.y = (m_pos.y + m_radius) >> 3;
    m_shadow_mat.t.z = m_pos.z >> 3;
    drop_shadow_rad_height(m_shadow_model, m_shadow_mat, m_radius << 1, m_radius << 1, SNM_BDY_SHADOW_ALPHA);
}

void daBgSnmBdy_c::update_ground_collision(dBgCh_Actr* mc)
{
    FxVec3 normal;
    dBgPi* floorResult;
    d_bg_ch_actr_update_continuous_veneer(mc);
    if (mc->is_on_ground() == 0)
        return;
    floorResult = mc->get_floor_result();
    floorResult->surface.copy_normal_to(normal);
    if (normal.y == 0)
        return;
    {
        int along_x = FX_Mul(normal.x, m_speed.x);
        int along_z = FX_Mul(normal.z, m_speed.z);
        m_speed.y = -(FX_Div(along_x + along_z, normal.y) + FX32_CONST(8));
    }
}

int daBgSnmBdy_c::hurt_player()
{
    dActor_c* actor;
    u32 id;
    FxVec3 pos;

    id = m_cylinder.other_owner;
    if (id == 0)
        return 0;
    actor = dActor_c::find_with_id(id);
    if (actor == 0 || !is_player_actor(actor))
        return 0;
    if (m_horz_speed != 0) {
        pos.x = m_pos.x;
        pos.y = m_pos.y;
        pos.z = m_pos.z;
        static_cast<daPly_c*>(actor)->hurt(pos, 2, FX32_CONST(12), 1, 0, 1);
    }
    return 1;
}

int daBgSnmBdy_c::advance_path()
{
    FxVec3 node;
    int numNodes;
    m_path.get_node(node, m_path_node);
    int dist = vec3_horz_dist(&m_pos, &node);
    update_angle(m_angle.y, vec3_horz_angle(&m_pos, &node), SNM_BDY_TURN_SHIFT, DEG(8.4375));
    m_prev_angle.y = m_angle.y;
    if (dist < m_radius) {
        numNodes = m_path.count_points();
        m_path_node = m_path_node + 1;
        if (m_path_node >= numNodes - 1)
            return 1;
    }
    return 0;
}

void daBgSnmBdy_c::update_roll_angle()
{
    int circumference = FX_Mul32x64c(m_radius << 1, FX64C_PI);
    fx32 turns = FX_Div(m_horz_speed, circumference);
    m_angle.x = (short)(m_angle.x + FX_Mul(turns, ANGLE_FULL_TURN));
}

int daBgSnmBdy_c::is_player_near_center()
{
    int body_dist = vec3_dist(&g_bg_snm_bdy_landing_point, &m_pos);
    int player_dist = vec3_dist(&g_bg_snm_bdy_landing_point, &m_talk_player->m_pos);
    int body_angle = vec3_horz_angle(&g_bg_snm_bdy_landing_point, &m_pos);
    int player_angle = vec3_horz_angle(&g_bg_snm_bdy_landing_point, &m_talk_player->m_pos);
    int angleDiff = body_angle - player_angle;
    if ((player_dist < body_dist && abs_angle((short)angleDiff) < DEG(9.84375))
        || vec3_dist(&g_bg_snm_bdy_landing_point, &m_talk_player->m_pos) < FX32_CONST(768))
        return 1;
    return 0;
}
