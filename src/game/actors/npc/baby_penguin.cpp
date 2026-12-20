#include "game/actors/npc/baby_penguin.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/view_culling.h"
#include "nitro/fx/fx_types.h"
#include "audio/sound_player.h"
#include "engine/math/approach.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"
#include "game/player/player_dialog_ids.h"

#define PG_BBY_NUM_PENGUIN_BABY_ANIMATION_FILES 5

#define PG_BBY_BEHAVIOR_RESPAWN_TIMER_FRAMES 900

#define PG_BBY_MSG_STATE_EATEN_UPDATE 0xb2

#define PG_BBY_POS_SHIFT 3

#define PG_BBY_SHADOW_ALPHA 15
#define PG_BBY_TURN_RATE 0x514
#define PG_BBY_WALK_TURN_RATE 0x2bc
#define PG_BBY_FOOT_FRAME_A 9
#define PG_BBY_FOOT_FRAME_B 0x15
#define PG_BBY_CRY_FRAME_A 0x10
#define PG_BBY_CRY_FRAME_B 0x25
#define EATEN_STEP_SHOW_MESSAGE 1
#define EATEN_STEP_WAIT_TALK_END 2
#define EATEN_STEP_WAIT_SPIT 3
#define PG_BBY_PERCENT 100
#define PG_BBY_IDX_MASK 0xff
#define PG_BBY_BOUNCE_PERCENT 40
#define PG_BBY_CARRY_WARIO_OFFSET 2
#define PG_BBY_GROUND_MAX_DROP FX32_CONST(1.5625)

#define KEEP_STEP_FLEE 0
#define KEEP_STEP_APPROACH 1
#define KEEP_STEP_STAND 2

#define DIVE_STEP_DIVE 0
#define DIVE_STEP_SLIDE 1
#define DIVE_STEP_STAND_UP 2

#define STATE_KEEP_DISTANCE 0
#define STATE_DIVE 1
#define STATE_HELD 2
#define STATE_WALK_TO_MOTHER 3
#define STATE_EATEN 4
#define STATE_SPAT_OUT 5

#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191
#define ACTOR_PENGUIN_MOTHER 257

extern "C" {
extern dClipper g_clipper;
extern Mat4x3 g_view_mtx;

extern ModelFileRef g_penguin_baby_model_file;
extern AnimationFileRef g_penguin_baby_dive_animation_file;
extern AnimationFileRef g_penguin_baby_wait_animation_file;
extern AnimationFileRef g_penguin_baby_stand_up_animation_file;
extern AnimationFileRef g_penguin_baby_slide_animation_file;
extern AnimationFileRef g_penguin_baby_walk_animation_file;
extern SharedFileRef* const g_penguin_baby_animation_files[5];
extern FxVec3 g_penguin_baby_carry_offsets[4];
extern daPgBby_c::MachineState g_penguin_baby_states[6];
}

daPgBby_c* da_pg_bby_c_class_init()
{
    return new daPgBby_c();
}

void daPgBby_c::on_turn_into_egg(daPly_c& player)
{
    mark_for_destruction();
}

s32 daPgBby_c::init_resources()
{
    BMDFile* f = dExtSimpleModel_c::load_file(g_penguin_baby_model_file);
    m_anm_model.set_file(f, 1, -1);
    int i;
    for (i = 0; i < PG_BBY_NUM_PENGUIN_BABY_ANIMATION_FILES; i++) {
        dExtFrameCtrl_c::load_file(*g_penguin_baby_animation_files[i]);
    }
    if (m_shadow_model.init_cylinder() == 0)
        return 0;
    m_cyl_clsn.init(
            this,
            FX32_CONST(40),
            FX32_CONST(80),
            DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT,
            DCC_GRAB | DCC_YOSHI_TONGUE
    );
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_spawn_pos.x = m_pos.x;
    m_spawn_pos.y = m_pos.y;
    m_spawn_pos.z = m_pos.z;
    m_scale.x = FX32_CONST(0.25);
    m_scale.y = FX32_CONST(0.25);
    m_scale.z = FX32_CONST(0.25);
    m_with_mesh_clsn.init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
    m_eating_player = 0;
    m_carrier = 0;
    change_state(STATE_KEEP_DISTANCE);
    update_model_and_shadow();
    return 1;
}

s32 daPgBby_c::behavior()
{
    if (is_too_far_away_from_player(FX32_CONST(2000)) && m_with_mesh_clsn.is_on_ground()) {
        check_respawn();
    } else {
        if (m_mother == 0)
            m_mother = find_with_actor_id(ACTOR_PENGUIN_MOTHER, 0);
        m_respawn_timer = PG_BBY_BEHAVIOR_RESPAWN_TIMER_FRAMES;
        call_state_update();
        update_model_and_shadow();
    }
    return 1;
}

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
}

s32 daPgBby_c::render()
{
    if (is_in_yoshi_mouth(this))
        return 1;
    m_anm_model.render(&m_scale);
    return 1;
}

void daPgBby_c::on_pending_destroy()
{ }

s32 daPgBby_c::cleanup_resources()
{
    g_penguin_baby_model_file.release();

    int i = 0;
    do {
        g_penguin_baby_animation_files[i]->release();
        i++;
    } while (i < PG_BBY_NUM_PENGUIN_BABY_ANIMATION_FILES);

    return 1;
}

void daPgBby_c::change_state(int state)
{
    m_state = &g_penguin_baby_states[state];
    call_state_enter();
}

void daPgBby_c::call_state_enter()
{
    state_func* step = &m_state->enter;
    (this->**step)();
}

void daPgBby_c::call_state_update()
{
    state_func* step = &m_state->update;
    (this->**step)();
}

int daPgBby_c::state_keep_distance_enter()
{
    m_sub_state = KEEP_STEP_FLEE;
    m_anm_model.set_anim((BCAFile*)g_penguin_baby_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    mStateId = STATE_KEEP_DISTANCE;
    return 1;
}

int daPgBby_c::state_keep_distance_update()
{
    daPly_c* player;
    int dist;
    short angle;
    int frame;

    player = closest_player();
    dist = vec3_dist(&m_pos, &player->m_pos);
    switch (m_sub_state) {
        case KEEP_STEP_FLEE:
            angle = (vec3_horz_angle(&m_pos, &player->m_pos) + DEG(180));
            approach_linear(m_angle.y, angle, PG_BBY_TURN_RATE);
            m_prev_angle.y = m_angle.y;
            m_horz_speed = FX32_CONST(5);
            if (dist >= FX32_CONST(450)) {
                m_sub_state = KEEP_STEP_STAND;
            }
            break;
        case KEEP_STEP_APPROACH:
            angle = vec3_horz_angle(&m_pos, &player->m_pos);
            approach_linear(m_angle.y, angle, PG_BBY_TURN_RATE);
            m_prev_angle.y = m_angle.y;
            m_horz_speed = FX32_CONST(5);
            if (dist > FX32_CONST(900)) {
                m_sub_state = KEEP_STEP_STAND;
            } else if (dist < FX32_CONST(450)) {
                m_sub_state = KEEP_STEP_STAND;
            }
            break;
        case KEEP_STEP_STAND:
            m_horz_speed = 0;
            if (dist < FX32_CONST(350)) {
                m_sub_state = KEEP_STEP_FLEE;
            } else if (dist >= FX32_CONST(550)) {
                if (dist < FX32_CONST(900)) {
                    m_sub_state = KEEP_STEP_APPROACH;
                }
            }
            break;
    }
    if (m_horz_speed != 0) {
        m_anm_model.set_anim((BCAFile*)g_penguin_baby_walk_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    } else {
        m_anm_model.set_anim((BCAFile*)g_penguin_baby_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    }
    m_anm_model.speed = FX32_ONE;
    m_anm_model.advance();
    check_dive();
    check_near_mother();
    update_pos(&m_cyl_clsn);
    update_floor_and_walls(&m_with_mesh_clsn);
    guard_step_height();
    check_carrier_contact();
    m_cyl_clsn.clear();
    m_cyl_clsn.refresh_frame();
    if (m_anm_model.file == (BCAFile*)g_penguin_baby_walk_animation_file.file_ptr) {
        frame = (((u32)m_anm_model.curr_frame << 4) >> 16);
        if (frame == PG_BBY_FOOT_FRAME_A || frame == PG_BBY_FOOT_FRAME_B) {
            play_bank3_sound_at(NCS_SE_SCT_SPN_WALK, &m_cam_space_pos);
        }
    }
    return 1;
}

int daPgBby_c::state_dive_enter()
{
    m_horz_speed = FX32_CONST(25);
    m_speed.y = FX32_CONST(12);
    m_anm_model.set_anim((BCAFile*)g_penguin_baby_dive_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    m_sub_state = DIVE_STEP_DIVE;
    mStateId = STATE_DIVE;
    return 1;
}

int daPgBby_c::state_dive_update()
{
    switch (m_sub_state) {
        case DIVE_STEP_DIVE:
            if (m_anm_model.finished()) {
                m_anm_model.set_anim(
                        (BCAFile*)g_penguin_baby_slide_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
                );
                m_anm_model.speed = FX32_ONE;
                m_sub_state++;
            }
            break;
        case DIVE_STEP_SLIDE:
            m_horz_speed -= FX32_CONST(3);
            if (m_horz_speed < 0) {
                m_anm_model.set_anim(
                        (BCAFile*)g_penguin_baby_stand_up_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
                );
                m_horz_speed = 0;
                m_sub_state++;
            }
            break;
        case DIVE_STEP_STAND_UP:
            if (m_anm_model.finished()) {
                change_state(STATE_KEEP_DISTANCE);
            }
            break;
    }
    m_anm_model.advance();
    update_pos(&m_cyl_clsn);
    update_floor_and_walls(&m_with_mesh_clsn);
    guard_step_height();
    check_carrier_contact();
    m_cyl_clsn.clear();
    m_cyl_clsn.refresh_frame();
    return 1;
}

int daPgBby_c::state_held_enter()
{
    m_anm_model.set_anim((BCAFile*)g_penguin_baby_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_ONE;
    mStateId = STATE_HELD;
    return 1;
}

static inline int is_flag_set(dActor_c* actor, u32 bit)
{
    return (actor->m_flags & bit) != 0;
}

int daPgBby_c::state_held_update()
{
    m_angle.y = m_carrier->m_angle.y;
    m_prev_angle.y = m_angle.y;
    if (!is_flag_set(this, ACTOR_FLAG_HELD) || is_flag_set(this, ACTOR_FLAG_DROPPED)) {
        daPly_c* carrier = m_carrier;
        FxVec3 from;
        int y = carrier->m_pos.y;
        int z = carrier->m_pos.z;
        int x = carrier->m_pos.x;
        int above_y = y + FX32_CONST(50);
        from.x = x;
        from.y = above_y;
        from.z = z;
        detect_raycast_clsn(from, m_pos, true);
        m_carrier = 0;
        change_state(STATE_KEEP_DISTANCE);
    }
    m_anm_model.advance();
    m_cyl_clsn.clear();
    if (create_param == 0) {
        u32 frame = (u32)(m_anm_model.curr_frame << 4) >> 16;
        if (frame == PG_BBY_CRY_FRAME_A || frame == PG_BBY_CRY_FRAME_B) {
            play_bank3_sound_at(NCS_SE_SCT_SPN_VOICE, &m_cam_space_pos);
        }
    }
    return 1;
}

int daPgBby_c::state_walk_to_mother_enter()
{
    m_anm_model.set_anim((BCAFile*)g_penguin_baby_walk_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_ONE;
    m_horz_speed = FX32_CONST(5);
    mStateId = STATE_WALK_TO_MOTHER;
    return 1;
}

int daPgBby_c::state_walk_to_mother_update()
{
    int dist = vec3_dist(&m_pos, &m_mother->m_pos);
    short tgt = m_angle.y;
    if (dist > FX32_CONST(220)) {
        tgt = vec3_horz_angle(&m_pos, &m_mother->m_pos);
    } else if (dist < FX32_CONST(200)) {
        tgt = (vec3_horz_angle(&m_pos, &m_mother->m_pos) + DEG(180));
    }
    approach_linear(m_angle.y, tgt, PG_BBY_WALK_TURN_RATE);
    m_prev_angle.y = m_angle.y;
    m_anm_model.advance();
    update_pos(&m_cyl_clsn);
    update_floor_and_walls(&m_with_mesh_clsn);
    guard_step_height();
    check_carrier_contact();
    m_cyl_clsn.clear();
    m_cyl_clsn.refresh_frame();
    {
        int frame = ((unsigned)(m_anm_model.curr_frame << 4) >> 16);
        if (frame == PG_BBY_FOOT_FRAME_A || frame == PG_BBY_FOOT_FRAME_B) {
            play_bank3_sound_at(NCS_SE_SCT_SPN_WALK, &m_cam_space_pos);
        }
    }
    return 1;
}

int daPgBby_c::state_eaten_enter()
{
    m_sub_state = 0;
    m_horz_speed = 0;
    m_cyl_clsn.clear();
    mStateId = STATE_EATEN;
    return 1;
}

int daPgBby_c::state_eaten_update()
{
    switch (m_sub_state) {
        case 0: {
            u32 flags = m_flags;
            int in_mouth = (flags & MFLAG_YOSHI_MOUTH_B) != 0;
            if (in_mouth) {
                m_sub_state++;
            } else {
                int talking = (flags & MFLAG_YOSHI_MOUTH_A) != 0;
                if (talking)
                    break;
                if (in_mouth)
                    break;
                m_eating_player = 0;
                change_state(STATE_KEEP_DISTANCE);
            }
            break;
        }
        case EATEN_STEP_SHOW_MESSAGE: {
            if (m_carrier->show_message(*this, PG_BBY_MSG_STATE_EATEN_UPDATE, 0, 0, 0)) {
                play_bank3_sound_at(NCS_SE_SCT_SPN_VOICE, &m_cam_space_pos);
                m_sub_state++;
            }
            int spat = (m_flags & ACTOR_FLAG_SPAT_OUT) != 0;
            if (spat) {
                change_state(STATE_SPAT_OUT);
            }
            break;
        }
        case EATEN_STEP_WAIT_TALK_END:
            if (m_carrier->get_talk_state() == PLAYER_TALK_NONE) {
                m_carrier->drop_actor();
                m_sub_state++;
            }
            break;
        case EATEN_STEP_WAIT_SPIT: {
            int spat = (m_flags & ACTOR_FLAG_SPAT_OUT) != 0;
            if (spat) {
                change_state(STATE_SPAT_OUT);
            }
            break;
        }
    }
    return 1;
}

int daPgBby_c::state_spat_out_enter()
{
    FxVec3 from;
    FxVec3* fromp;
    daPly_c* eater;
    s32* pos_x;
    s32* pos_y;
    s32* pos_z;
    s16 angle;
    u16 index;
    int dist;
    int round;
    int store;
    int x;
    int y;
    int z;
    int above_y;

    m_flags &= ~ACTOR_FLAG_SPAT_OUT;
    m_horz_speed = FX32_CONST(10);
    m_speed.y = 0;

    eater = m_eating_player;
    pos_x = &m_pos.x;
    angle = eater->m_angle.y;
    dist = FX32_CONST(80);
    round = FX32_CONST(0.5);
    m_angle.y = angle;
    angle = m_angle.y;
    pos_y = &m_pos.y;
    pos_z = &m_pos.z;
    m_prev_angle.y = angle;

    eater = m_eating_player;
    {
        s32* src = &eater->m_pos.x;
        s32 src_x = src[0];
        fromp = &from;
        m_pos.x = src_x;
        s32 src_y = src[1];
        store = 1;
        m_pos.y = src_y;
        s32 src_z = src[2];
        m_pos.z = src_z;
    }

    index = m_angle.y;
    angle = FX_SinIdx(index >> 4);
    *pos_x = *pos_x + (int)(((s64)angle * dist + round) >> 12);
    *pos_y = *pos_y + dist;

    index = m_angle.y;
    angle = FX_CosIdx(index >> 4);
    *pos_z = *pos_z + (int)(((s64)angle * dist + round) >> 12);

    eater = m_eating_player;
    y = eater->m_pos.y;
    z = eater->m_pos.z;
    above_y = y + dist;
    x = eater->m_pos.x;
    from.x = x;
    from.y = above_y;
    from.z = z;
    detect_raycast_clsn(*fromp, m_pos, store);

    m_eating_player = 0;
    m_with_mesh_clsn.set_lim_mov_flag();
    mStateId = STATE_SPAT_OUT;
    return 1;
}

int daPgBby_c::state_spat_out_update()
{
    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
    if (m_with_mesh_clsn.just_hit_ground()) {
        m_speed.y = (m_speed.y * -PG_BBY_BOUNCE_PERCENT) / PG_BBY_PERCENT;
    } else if (m_with_mesh_clsn.is_on_ground()) {
        m_speed.y = 0;
        m_with_mesh_clsn.clear_lim_mov_flag();
        change_state(STATE_KEEP_DISTANCE);
    }
    update_pos(&m_cyl_clsn);
    check_carrier_contact();
    m_cyl_clsn.clear();
    m_cyl_clsn.refresh_frame();
    return 1;
}

void daPgBby_c::update_model_and_shadow()
{
    int idx;
    Mat4x3* carry;
    FxVec3 v;
    int shadow_height;
    int shadow_radius;

    if (m_carrier && is_flag_set(this, ACTOR_FLAG_CARRIED) && m_carrier->m_carry_matrix) {
        idx = 0;
        if (m_carrier->is_front_sliding() || m_carrier->lost_grabbed_object()) {
            idx = 1;
        }
        if (m_carrier->create_param == PLAYER_CHAR_WARIO) {
            idx = (idx + PG_BBY_CARRY_WARIO_OFFSET) & PG_BBY_IDX_MASK;
        }
        carry = update_carry(*m_carrier, g_penguin_baby_carry_offsets[idx]);
        m_anm_model.mat4x3 = *carry;
    } else {
        matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
        m_anm_model.mat4x3.t.x = m_pos.x >> 3;
        m_anm_model.mat4x3.t.y = m_pos.y >> 3;
        m_anm_model.mat4x3.t.z = m_pos.z >> 3;
    }

    if (is_in_yoshi_mouth(this)) {
        return;
    }

    shadow_height = FX32_CONST(180);
    shadow_radius = FX32_CONST(90);
    if (m_carrier && is_flag_set(this, ACTOR_FLAG_CARRIED)) {
        v.x = m_pos.x;
        v.y = m_pos.y;
        v.z = m_pos.z;
        v.y -= FX32_CONST(10);
        dBgCh_Gnd ground;
        ground.set_obj_and_pos(v, 0);
        if (ground.detect_clsn()) {
            shadow_height = m_pos.y - ground.clsn_y;
            if (shadow_height < FX32_CONST(1.0))
                shadow_height = FX32_CONST(1.0);
            shadow_radius = shadow_radius - FX_MUL(shadow_height, FX32_CONST(0.09375));
            if (shadow_radius < FX32_CONST(1.0))
                shadow_radius = FX32_CONST(1.0);
            if (shadow_radius > FX32_CONST(90))
                shadow_radius = FX32_CONST(90);
            shadow_height = shadow_height + FX32_CONST(40);
        }
    }

    drop_shadow_rad_height(
            m_shadow_model, m_anm_model.mat4x3, shadow_radius, shadow_height, PG_BBY_SHADOW_ALPHA
    );
}

void daPgBby_c::update_floor_and_walls(dBgCh_Actr* clsn)
{
    FxVec3 floor_normal;
    FxVec3 wall_normal;
    if (is_flag_set(this, ACTOR_FLAG_CARRIED))
        return;
    d_bg_ch_actr_update_continuous_veneer(clsn);
    if (clsn->is_on_ground()) {
        clsn->get_floor_result()->surface.copy_normal_to(floor_normal);
        if (floor_normal.y != 0) {
            int x = FX_MUL(floor_normal.x, m_speed.x);
            int y = FX_MUL(floor_normal.z, m_speed.z);
            m_speed.y = -(FX_Div(x + y, floor_normal.y) + FX32_CONST(8));
        }
    }
    if (clsn->is_on_wall()) {
        clsn->get_wall_result()->surface.copy_normal_to(wall_normal);
    }
}

static inline int Abs(int v)
{
    return v < 0 ? -v : v;
}

int daPgBby_c::guard_step_height()
{
    FxVec3 v;

    if (m_with_mesh_clsn.is_on_ground()) {
        dBgCh_Gnd ground;
        {
            int z = m_pos.z;
            int y = m_pos.y + FX32_CONST(30);
            int x = m_pos.x;
            v.x = x;
            v.y = y;
            v.z = z;
        }
        ground.set_obj_and_pos(v, this);
        if (ground.detect_clsn() == 0 || Abs(ground.clsn_y - m_pos.y) > PG_BBY_GROUND_MAX_DROP) {
            m_pos.x = m_prev_pos.x;
            m_pos.y = m_prev_pos.y;
            m_pos.z = m_prev_pos.z;
            return 1;
        }
    }
    return 0;
}

int daPgBby_c::check_carrier_contact()
{
    daPly_c* a;
    int is_type;
    int flag;
    if (m_cyl_clsn.other_owner == 0)
        return 0;
    a = static_cast<daPly_c*>(dActor_c::find_with_id(m_cyl_clsn.other_owner));
    if (a == 0 || (is_type = (a->actor_id_value == ACTOR_PLAYER)) == 0)
        return 0;
    flag = ((m_flags & MFLAG_YOSHI_MOUTH_A) != 0);
    if (flag) {
        m_carrier = a;
        change_state(STATE_EATEN);
    } else if ((m_cyl_clsn.hit_flags & DCC_GRAB) && a->try_grab(*this)) {
        m_carrier = a;
        change_state(STATE_HELD);
    }
    return 1;
}

void daPgBby_c::check_dive()
{
    daPly_c* player = closest_player();
    if (player->is_diving())
        change_state(STATE_DIVE);
}

void daPgBby_c::check_near_mother()
{
    dActor_c* mother = m_mother;
    if (mother == 0)
        return;
    if (vec3_dist(&m_pos, &mother->m_pos) >= FX32_CONST(400))
        return;
    change_state(STATE_WALK_TO_MOTHER);
}

void daPgBby_c::check_respawn()
{
    FxVec3 out;
    FxVec3 scaled_pos;
    if (mStateId == STATE_WALK_TO_MOTHER)
        return;
    if ((unsigned)m_pos.y > (unsigned)(-FX32_CONST(6144))) {
        if (vec3_dist(&m_spawn_pos, &m_pos) < FX32_CONST(400))
            return;
        if (dec_if_above0_short(&m_respawn_timer) != 0)
            return;
    }
    vec3_asr(&scaled_pos, &m_spawn_pos, PG_BBY_POS_SHIFT);
    if (g_clipper.transform_and_clip(g_view_mtx, scaled_pos, FX32_CONST(31.25), out) <= FX32_CONST(50000))
        return;
    m_pos.x = m_spawn_pos.x;
    m_pos.y = m_spawn_pos.y;
    m_pos.z = m_spawn_pos.z;
}

s32 daPgBby_c::on_yoshi_try_eat()
{
    return YOSHI_EAT_CARRY;
}

enum BabyPenguinAsset {
    ASSET_PENGUIN_CHILD_BMD = 0x03ff,
    ASSET_PENGUIN_DIVE_BCA = 0x0400,
    ASSET_PENGUIN_SLIDER_BCA = 0x0403,
    ASSET_PENGUIN_STAND_UP_BCA = 0x0405,
    ASSET_PENGUIN_WAIT1_BCA = 0x0406,
    ASSET_PENGUIN_WALK_BCA = 0x0408
};

ModelFileRef g_penguin_baby_model_file(ASSET_PENGUIN_CHILD_BMD);
AnimationFileRef g_penguin_baby_wait_animation_file(ASSET_PENGUIN_WAIT1_BCA);
AnimationFileRef g_penguin_baby_walk_animation_file(ASSET_PENGUIN_WALK_BCA);
AnimationFileRef g_penguin_baby_dive_animation_file(ASSET_PENGUIN_DIVE_BCA);
AnimationFileRef g_penguin_baby_slide_animation_file(ASSET_PENGUIN_SLIDER_BCA);
AnimationFileRef g_penguin_baby_stand_up_animation_file(ASSET_PENGUIN_STAND_UP_BCA);

SharedFileRef* const g_penguin_baby_animation_files[5] = {
    &g_penguin_baby_wait_animation_file,     &g_penguin_baby_walk_animation_file,
    &g_penguin_baby_dive_animation_file,     &g_penguin_baby_slide_animation_file,
    &g_penguin_baby_stand_up_animation_file,
};

daPgBby_c::MachineState g_penguin_baby_states[6] = {
    { &daPgBby_c::state_keep_distance_enter, &daPgBby_c::state_keep_distance_update },
    { &daPgBby_c::state_dive_enter, &daPgBby_c::state_dive_update },
    { &daPgBby_c::state_held_enter, &daPgBby_c::state_held_update },
    { &daPgBby_c::state_walk_to_mother_enter, &daPgBby_c::state_walk_to_mother_update },
    { &daPgBby_c::state_eaten_enter, &daPgBby_c::state_eaten_update },
    { &daPgBby_c::state_spat_out_enter, &daPgBby_c::state_spat_out_update },
};

FxVec3 g_penguin_baby_carry_offsets[4] = {
    FxVec3(0x1c000, 0, 0x1e000),
    FxVec3(0x1c000, 0, 0x1e000),
    FxVec3(0x2b000, 0, 0x1e000),
    FxVec3(0x30000, 0, 0x32000),
};

extern "C" {
SpawnInfo<daPgBby_c> g_profile_penguin_baby = {
    da_pg_bby_c_class_init, 0x0100, 0x0072, 0x00808282, 0x00028000, 0x00028000, 0x01000000, 0x01000000,
};
}
