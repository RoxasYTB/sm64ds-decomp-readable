#include "game/game_common.h"
#include "nitro/fx/fx_types.h"
#include "game/actors/npc/princess_peach.h"
#include "game/actor/game_actor.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/animation/frame_control.h"
#include "engine/collision/hitbox.h"
#include "base_types.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/math/approach.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "game/actor/spawn_params.h"
#include "nitro/fx/fx_coprocessor.h"
#include "game/player/player_dialog_ids.h"

#define PEACH_NUM_ANIMATION_FILES 7

#define PEACH_MSG_AFTER_RESCUE 0xd0

#define PEACH_SHADOW_ALPHA 15
#define PEACH_LOOK_HORZ_STEP 0x250
#define PEACH_TURN_TO_PLAYER_STEP 0x514
#define PEACH_HEAD_BONE 18
#define PEACH_POSE_TALKING 1
#define PEACH_POSE_WALKING 2
#define PEACH_POSE_RUNNING 3
#define PEACH_POSE_JUMPING 4
#define PEACH_TALK_STEP_WAIT_END 2

#define ACTOR_PLAYER 191

struct BMDFile;
struct Vector316;

extern "C" {
int angle_delta(int, int);
}

enum DaPeachCAssetId {
    ASSET_PEACH_JUMP_BCA = 0x03f0,
    ASSET_PEACH_JUMP_END_BCA = 0x03f1,
    ASSET_PEACH_JUMP_LOOP_BCA = 0x03f2,
    ASSET_PEACH_LOW_BMD = 0x03f3,
    ASSET_PEACH_OP_WAIT_BCA = 0x03f4,
    ASSET_PEACH_RUN_BCA = 0x03f6,
    ASSET_PEACH_WAIT_BCA = 0x03f7,
    ASSET_PEACH_WALK_BCA = 0x03f9
};

ModelFileRef g_peach_model_file(ASSET_PEACH_LOW_BMD);
AnimationFileRef g_peach_wait_animation_file(ASSET_PEACH_WAIT_BCA);
AnimationFileRef g_peach_walk_animation_file(ASSET_PEACH_WALK_BCA);
AnimationFileRef g_peach_run_animation_file(ASSET_PEACH_RUN_BCA);
AnimationFileRef g_peach_jump_animation_file(ASSET_PEACH_JUMP_BCA);
AnimationFileRef g_peach_jump_end_animation_file(ASSET_PEACH_JUMP_END_BCA);
AnimationFileRef g_peach_jump_loop_animation_file(ASSET_PEACH_JUMP_LOOP_BCA);
AnimationFileRef g_peach_op_wait_animation_file(ASSET_PEACH_OP_WAIT_BCA);
extern SharedFileRef* const s_peach_animation_files[7] = {
    &g_peach_wait_animation_file,    &g_peach_walk_animation_file,     &g_peach_run_animation_file,
    &g_peach_jump_animation_file,    &g_peach_jump_end_animation_file, &g_peach_jump_loop_animation_file,
    &g_peach_op_wait_animation_file,
};

daPeach_c::StateStep s_peach_states[5] = {
    { &daPeach_c::init_wait, &daPeach_c::update_wait }, { &daPeach_c::init_talk, &daPeach_c::update_talk },
    { &daPeach_c::init_walk, &daPeach_c::update_walk }, { &daPeach_c::init_run, &daPeach_c::update_run },
    { &daPeach_c::init_jump, &daPeach_c::update_jump },
};

#pragma defer_codegen off

void peach_demand_complete_dtor(daPeach_c* peach)
{
    peach->~daPeach_c();
}

void peach_demand_deleting_dtor(daPeach_c* peach)
{
    delete peach;
}

void daPeach_c::update_look_at()
{
    daPly_c* player = closest_player();
    if (player == 0)
        return;
    FxVec3 target;
    FxVec3* player_pos = &player->m_pos;
    target = *player_pos;
    int dist = vec3_horz_dist(&m_pos, &target);
    target.y = target.y - FX32_CONST(30);
    short yaw = vec3_horz_angle(&m_pos, &target);
    short pitch = vec3_vert_angle(&m_pos, &target);
    if (dist < FX32_CONST(350.0) && angle_delta(yaw, m_angle.y) < DEG(67.5)) {
        m_target_look_vert_angle = pitch;
        m_target_look_horz_angle = m_angle.y - yaw;
    } else {
        m_target_look_vert_angle = 0;
        m_target_look_horz_angle = 0;
    }
    approach_linear(m_look_horz_angle, m_target_look_horz_angle, PEACH_LOOK_HORZ_STEP);
    approach_linear(m_look_vert_angle, m_target_look_vert_angle, DEG(1.40625));
}

void daPeach_c::update_ground_collision(dBgCh_Actr* clsn)
{
    FxVec3 floorN;
    FxVec3 wall_n;
    d_bg_ch_actr_update_continuous_veneer(clsn);
    if (clsn->is_on_ground()) {
        clsn->get_floor_result()->surface.copy_normal_to(floorN);
        if (floorN.y != 0) {
            int x = FX_MUL(floorN.x, m_speed.x);
            int z = FX_MUL(floorN.z, m_speed.z);
            m_speed.y = -(FX_Div(x + z, floorN.y) + FX32_CONST(8));
        }
    }
    if (clsn->is_on_wall()) {
        clsn->get_wall_result()->surface.copy_normal_to(wall_n);
    }
}

int daPeach_c::is_touching_player()
{
    unsigned int id = m_cylinder.other_owner;
    void* actor;
    unsigned short kind;
    int alive;
    if (id == 0)
        return id;
    actor = dActor_c::find_with_id(id);
    if (actor == 0)
        return (int)actor;
    kind = ((dActor_c*)actor)->actor_id_value;
    if (kind == ACTOR_PLAYER)
        alive = 1;
    else
        alive = 0;
    switch (alive) {
        case 0:
            return alive;
        default:
            return alive;
    }
}

void daPeach_c::update_model()
{
    matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = m_pos.y >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;
    g_scratch_mtx = m_anm_model.data.transforms[PEACH_HEAD_BONE];
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_look_horz_angle);
    matrix4_x3_apply_in_place_to_rotation_z(&g_scratch_mtx, m_look_vert_angle);
    m_anm_model.data.transforms[PEACH_HEAD_BONE] = g_scratch_mtx;
    drop_shadow_rad_height(
            m_shadow_model, m_anm_model.mat4x3, FX32_CONST(140), FX32_CONST(50), PEACH_SHADOW_ALPHA
    );
}

int daPeach_c::update_jump()
{
    update_pos(&m_cylinder);
    update_ground_collision(&m_with_mesh_clsn);
    is_touching_player();
    return 1;
}

int daPeach_c::init_jump()
{
    m_anm_model.set_anim((BCAFile*)g_peach_jump_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.set_flags(ANIM_PLAY_ONCE);
    m_horz_speed = FX32_CONST(4);
    m_speed.y = FX32_CONST(10);
    m_state_value = PEACH_POSE_JUMPING;
    return 1;
}

int daPeach_c::update_run()
{
    return 1;
}

int daPeach_c::init_run()
{
    m_anm_model.set_anim((BCAFile*)g_peach_run_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_horz_speed = FX32_CONST(4);
    m_state_value = PEACH_POSE_RUNNING;
    return 1;
}

int daPeach_c::update_walk()
{
    short ang_y = m_angle.y;
    m_prev_angle.y = ang_y;
    update_pos(&m_cylinder);
    update_ground_collision(&m_with_mesh_clsn);
    is_touching_player();
    return 1;
}

int daPeach_c::init_walk()
{
    m_anm_model.set_anim((BCAFile*)g_peach_walk_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_horz_speed = FX32_CONST(1.5);
    m_state_value = PEACH_POSE_WALKING;
    return 1;
}

int daPeach_c::update_talk()
{
    FxVec3 msg_pos;
    switch (m_talk_state) {
        case 0:
            if (m_talk_player->start_talk(*this, 1) != 0)
                m_talk_state += 1;
            break;
        case 1:
            if (approach_linear(
                        m_angle.y, vec3_horz_angle(&m_pos, &m_talk_player->m_pos), PEACH_TURN_TO_PLAYER_STEP
                )
                != 0) {
                msg_pos.x = m_pos.x;
                msg_pos.y = m_pos.y;
                msg_pos.z = m_pos.z;
                msg_pos.y = msg_pos.y + FX32_CONST(160);
                if (m_talk_player->show_message(*this, PEACH_MSG_AFTER_RESCUE, &msg_pos, 0, 0) != 0)
                    m_talk_state += 1;
            }
            break;
        case PEACH_TALK_STEP_WAIT_END:
            if (m_talk_player->get_talk_state() == PLAYER_TALK_NONE)
                set_state(0);
            break;
    }
    return 1;
}

int daPeach_c::init_talk()
{
    m_anm_model.set_anim((BCAFile*)g_peach_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.curr_frame = 0;
    m_anm_model.advance();
    m_talk_state = 1;
    m_state_value = PEACH_POSE_TALKING;
    return 1;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

int daPeach_c::update_wait()
{
    if (m_cylinder.hit_flags & DCC_TOUCHED) {
        dActor_c* a = dActor_c::find_with_id(m_cylinder.other_owner);
        if (a) {
            if (is_player_actor(a)) {
                m_talk_player = (daPly_c*)a;
                if (m_talk_player->start_talk(*this, false)) {
                    set_state(1);
                }
            }
        }
    }
    return 1;
}

int daPeach_c::init_wait()
{
    m_anm_model.set_anim((BCAFile*)g_peach_op_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_state_value = 0;
    return 1;
}

void daPeach_c::call_state_behavior()
{
    (this->*m_state->m_behavior_slot)();
}

void daPeach_c::call_state_init()
{
    (this->*m_state->m_init_slot)();
}

void daPeach_c::set_state(int state)
{
    m_state = &s_peach_states[state];
    call_state_init();
}

int daPeach_c::cleanup_resources()
{
    g_peach_model_file.release();
    s32 i = 0;
    do {
        s_peach_animation_files[i]->release();
        i++;
    } while (i < PEACH_NUM_ANIMATION_FILES);
    return 1;
}

void daPeach_c::on_pending_destroy()
{ }

int daPeach_c::render()
{
    m_anm_model.dExtSimpleModel_c::render(0);
    return 1;
}

int daPeach_c::behavior()
{
    call_state_behavior();
    update_look_at();
    if (m_state_value != PEACH_POSE_TALKING)
        m_anm_model.advance();
    m_anm_model.update_verts();
    m_cylinder.clear();
    m_cylinder.refresh_frame();
    update_model();
    return 1;
}

int daPeach_c::init_resources()
{
    BMDFile* f = dExtSimpleModel_c::load_file(g_peach_model_file);
    m_anm_model.set_file(f, 1, -1);
    for (int i = 0; i < PEACH_NUM_ANIMATION_FILES; i++)
        dExtFrameCtrl_c::load_file(*s_peach_animation_files[i]);
    if (m_shadow_model.init_cylinder() == 0)
        return 0;
    m_cylinder.init(
            this, FX32_CONST(144), FX32_CONST(192), DCC_TOUCH | DCC_PLAYER_INTERACT | DCC_CHAR_PROJECTILE, 0
    );
    m_with_mesh_clsn.init(this, FX32_CONST(64), FX32_CONST(64), (Vector316*)0, (Vector316*)0);
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    set_state(0);
    update_model();
    return 1;
}

daPeach_c* da_peach_c_class_init(void)
{
    return new daPeach_c();
}

SpawnInfo<daPeach_c> g_profile_peach_princess
        = { da_peach_c_class_init, 0x00ba, 0x00ac, 0x00000003, 0x64000, 0x64000, 0x01000000, 0x01000000 };
