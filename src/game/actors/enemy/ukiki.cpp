#pragma defer_codegen off

#include "base_types.h"
#include "game/game_common.h"
#include "game/actors/enemy/ukiki.h"
#include "nitro/fx/fx_types.h"
#include "engine/file/shared_file_ref.h"
#include "engine/save/save_file_decls.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/save/save_file.h"
#include "game/player/player_actor.h"
#include "game/actors/item/cap.h"
#include "game/actors/enemy/ukiki_camera.h"
#include "engine/collision/surface_attributes.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/collision/surface_hit.h"
#include "engine/collision/view_culling.h"
#include "audio/sound_player.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "engine/math/vector3_s16.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"
#include "game/player/player_dialog_ids.h"

#define MKY_MSG_EATEN_CAP_SPAWNED 0xc2
#define MKY_MSG_EATEN_NO_CAP 0xc3
#define MKY_MSG_GRAB_CAP_SPAWNED 0xbe
#define MKY_MSG_GRAB_NO_CAP 0xbf
#define MKY_TURN_STEP_FAST 0xa28
#define MKY_TURN_STEP_SLOW 0x514
#define MKY_PATH_ID_MASK 0xff
#define MKY_CAGE_PUSH_STEP 0x400
#define MKY_CAGE_PUSH_END 0x17ffd
#define MKY_RUN_STEP_FRAME_A 0xa
#define MKY_RUN_STEP_FRAME_B 0xc
#define MKY_WAIT1_SCRATCH_FRAME_A 7
#define MKY_WAIT1_SCRATCH_FRAME_B 0x28
#define MKY_WAIT3_VOICE_FRAME 8
#define MKY_ANIM_IDX_WRAP 0xb
#define MKY_TURN_DIV 2
#define MKY_CARRY_WARIO_ROWS 2
#define MKY_CARRY_INDEX_MASK 0xff
#define MKY_CAP_PITCH (-0x3f00)
#define MKY_HEAD_JOINT 5
#define MKY_PUSH_VEC_Y 0x77a
#define MKY_PUSH_VEC_Z 0x501
#define MKY_CAGE_FACING_YAW (-0x1fb2)
#define MKY_NO_CLSN_ID 0xffffffff
#define MKY_CHOICE_DECLINE 2
#define MKY_CAP_TYPE_TOUCH_WAIT 2
#define MKY_CAP_TYPE_SLIDE_TIMED 5
#define MKY_TALK_CAMERA_HOLD_SCRIPT 2
#define MKY_NUM_PLAYABLE_CAP_OWNERS 3

#define MKY_NUM_MONKEY_ANIM_FILES 10

#define MKY_RETURN_TO_PERCH_RESET_TIMER_FRAMES 150
#define MKY_FLEE_ACTION_FRAMES 30
#define MKY_ST_PUSH_CAGE_MAIN_ACTION_TIMER_FRAMES 120
#define MKY_ST_STAR_EATEN_MAIN_ACTION_TIMER_FRAMES 60
#define MKY_STAR_EATEN_ACTION_FRAMES 60
#define MKY_ST_STAR_GRABBED_MAIN_ACTION_TIMER_FRAMES 60
#define MKY_STAR_GRABBED_ACTION_FRAMES 60
#define MKY_INIT_RESOURCES_RESET_TIMER_FRAMES 150

#define MKY_MSG_ST_PUSH_CAGE_MAIN 0xbd
#define MKY_MSG_ST_STAR_EATEN_MAIN 0xc1
#define MKY_MSG_ST_STAR_GRABBED_MAIN 0xc0

#define MKY_POS_SHIFT 3

#define MKY_SHADOW_ALPHA 15

#define PUSH_STEP_FOLLOW_PATH 0
#define PUSH_STEP_TURN_TO_PLAYER 1
#define PUSH_STEP_TALK 2
#define PUSH_STEP_WAIT_TALK_END 3
#define PUSH_STEP_TURN_TO_CAGE 4
#define PUSH_STEP_JUMP 5
#define PUSH_STEP_LAND 6
#define PUSH_STEP_PUSH 7
#define PUSH_STEP_WAIT_JINGLE 8
#define PUSH_STEP_JUMP_OFF 9
#define PUSH_STEP_WAIT_BASKET_GONE 10

#define KEEP_STEP_FLEE 0
#define KEEP_STEP_APPROACH 1
#define KEEP_STEP_STAND 2

#define THIEF_EATEN_STEP_WAIT_IN_MOUTH 0
#define THIEF_EATEN_STEP_MESSAGE 1
#define THIEF_EATEN_STEP_WAIT_TALK_END 2
#define THIEF_EATEN_STEP_WAIT_SPAT 3

#define STAR_EATEN_STEP_WAIT_IN_MOUTH 0
#define STAR_EATEN_STEP_ASK 1
#define STAR_EATEN_STEP_WAIT_ANSWER 2
#define STAR_EATEN_STEP_WAIT_ASK_AGAIN 3

#define STAR_GRAB_STEP_ASK 0
#define STAR_GRAB_STEP_WAIT_ANSWER 1
#define STAR_GRAB_STEP_WAIT_ASK_AGAIN 2

#define THIEF_GRAB_STEP_TAKE_CAP 0
#define THIEF_GRAB_STEP_MESSAGE 1
#define THIEF_GRAB_STEP_WAIT_TALK_END 2
#define THIEF_GRAB_STEP_RELEASED 3
#define THIEF_GRAB_STEP_TOGGLE_CAP 4
#define THIEF_GRAB_STEP_WAIT_LET_GO 5

#define STATE_FOLLOW 0
#define STATE_KEEP_AWAY 1
#define STATE_JUMP 2
#define STATE_THIEF_GRABBED 3
#define STATE_STAR_GRABBED 4
#define STATE_THIEF_EATEN 5
#define STATE_STAR_EATEN 6
#define STATE_LEAVE_MOUTH 7
#define STATE_PUSH_CAGE 8
#define STATE_WAIT 9
#define STATE_FLEE 10

#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_HM_BASKET 103
#define ACTOR_PLAYER 191
#define ACTOR_MONKEY_THIEF 267
#define ACTOR_MONKEY_STAR 268
#define ACTOR_OBJ_MARIO_CAP 269

extern AnimationFileRef g_monkey_hold_animation_file;
extern AnimationFileRef g_monkey_jump_st_animation_file;
extern AnimationFileRef g_monkey_jump_ed_animation_file;
extern AnimationFileRef g_monkey_run_animation_file;
extern AnimationFileRef g_monkey_wait1_animation_file;
extern AnimationFileRef g_monkey_wait2_animation_file;
extern AnimationFileRef g_monkey_wait3_animation_file;
extern AnimationFileRef g_monkey_wait4_animation_file;

struct MkyOff {
    FxVec3 offset;
    MkyOff(int, int, int, int);
    MkyOff(int, int, int);
#ifndef SM64DS_MOD_OPT
    ~MkyOff();
#endif
};
typedef char MkyOffSizeMustBe0xc[sizeof(MkyOff) == 0xc ? 1 : -1];

extern MkyOff s_mky_carry_offsets[4];

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

static inline int is_ukiki_thief(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_MONKEY_THIEF;
}

static inline int is_ukiki_star(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_MONKEY_STAR;
}

static inline int is_being_eaten(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_A) != 0;
}

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
}

static inline int is_flag_set(dActor_c* actor, u32 flag)
{
    return (actor->m_flags & flag) != 0;
}

static inline int is_playing_anim(daMky_c* mky, SharedFileRef& anim_file)
{
    return mky->m_anm_model.file == anim_file.file_ptr;
}

daMky_c::~daMky_c()
{ }

s32 daMky_c::on_yoshi_try_eat()
{
    return YOSHI_EAT_CARRY;
}

void daMky_c::return_to_perch()
{
    extern dClipper g_clipper;
    extern Mat4x3 g_view_mtx;
    struct FxVec3 a, b, out, asr;

    if (dec_if_above0_byte(&this->m_reset_timer))
        return;

    dBgCh_Lin rc;

    a.x = this->m_pos.x;
    a.y = this->m_pos.y;
    a.z = this->m_pos.z;
    a.y = a.y + FX32_CONST(50);
    b.x = this->m_pos.x;
    b.y = this->m_pos.y;
    b.z = this->m_pos.z;
    b.y = b.y - FX32_CONST(150);
    rc.set_obj_and_line(a, b, this);

    if (this->m_perch_pos.y - this->m_pos.y > FX32_CONST(150) || rc.detect_clsn()) {
        vec3_asr(&asr, &this->m_perch_pos, MKY_POS_SHIFT);

        if (g_clipper.transform_and_clip(g_view_mtx, asr, FX32_CONST(31.25), out) > FX32_CONST(50000)) {
            this->m_pos = this->m_perch_pos;
            this->m_spawn_pos = this->m_perch_pos;
            this->m_prev_pos = this->m_perch_pos;
            update_model_and_cap();
            this->m_reset_timer = MKY_RETURN_TO_PERCH_RESET_TIMER_FRAMES;
        }
    }
}
void daMky_c::play_run_footstep_sound()
{
    if (!is_playing_anim(this, g_monkey_run_animation_file))
        return;
    int v = (short)((unsigned int)this->m_anm_model.curr_frame << 4 >> 16);
    if (v == MKY_RUN_STEP_FRAME_A || v == MKY_RUN_STEP_FRAME_B)
        play_bank3_sound_at(NCS_SE_SCT_UKY_RUNNING, &this->m_cam_space_pos);
}
void daMky_c::play_idle_sounds()
{
    int frame = (short)(((unsigned)(this->m_anm_model.curr_frame << 4)) >> 16);

    if (is_playing_anim(this, g_monkey_wait1_animation_file)) {
        if (frame == MKY_WAIT1_SCRATCH_FRAME_A || frame == MKY_WAIT1_SCRATCH_FRAME_B)
            play_bank3_sound_at(NCS_SE_SCT_UKY_SCRATCH, &this->m_cam_space_pos);
    } else if (is_playing_anim(this, g_monkey_wait2_animation_file)) {
        if (frame == 1) {
            play_bank3_sound_at(NCS_SE_SCT_KMO_JUMP, &this->m_cam_space_pos);
            play_bank3_sound_at(NCS_SE_SCT_UKY_VOICE1, &this->m_cam_space_pos);
        }
    } else if (is_playing_anim(this, g_monkey_wait3_animation_file)) {
        if (frame == MKY_WAIT3_VOICE_FRAME)
            play_bank3_sound_at(NCS_SE_SCT_UKY_VOICE2, &this->m_cam_space_pos);
    }
}
int daMky_c::cycle_idle_animation()
{
    extern void** s_monkey_idle_anim_files[];
    play_idle_sounds();
    if (this->m_anm_model.will_hit_frame(0) != 0
        || (!is_playing_anim(this, g_monkey_wait1_animation_file)
            && !is_playing_anim(this, g_monkey_wait2_animation_file)
            && !is_playing_anim(this, g_monkey_wait3_animation_file)
            && !is_playing_anim(this, g_monkey_wait4_animation_file))) {
        this->m_anm_model.set_anim(
                (BCAFile*)(s_monkey_idle_anim_files[this->m_anim_idx][1]), ANIM_LOOP, FX32_ONE, 0
        );
        {
            this->m_anm_model.speed = FX32_ONE;
            this->m_anim_idx++;
        }
        if (this->m_anim_idx >= MKY_ANIM_IDX_WRAP)
            this->m_anim_idx = 0;
        return 1;
    }
    return 0;
}
int daMky_c::follow_path()
{
    typedef short s16;

    struct FxVec3 v;
    int d;
    s16 ang;
    int* p;
    int n;
    m_path_ptr.get_node(v, m_path_node);
    d = vec3_horz_dist(&this->m_pos, &v);
    ang = vec3_horz_angle(&this->m_pos, &v);
    update_angle(this->m_angle.y, ang, MKY_TURN_DIV, DEG(5.625));
    this->m_prev_angle.y = this->m_angle.y;
    if (d < this->m_horz_speed) {
        n = m_path_ptr.count_points();
        p = &m_path_node;
        n = n - 1;
        *p = *p + 1;
        if (m_path_node >= n)
            return 1;
    }
    return 0;
}
int daMky_c::handle_contact()
{
    daPly_c* player;

    if (is_being_eaten(this) && this->m_state != STATE_JUMP) {
        this->m_player = m_eating_player;
        if (is_ukiki_thief(this))
            change_state(STATE_THIEF_EATEN);
        else if (is_ukiki_star(this))
            change_state(STATE_STAR_EATEN);
        return 1;
    }

    if (this->md_cc_ac_c.other_owner == 0)
        return 0;

    if ((this->md_cc_ac_c.hit_flags & DCC_FIRE) && this->m_state != STATE_JUMP) {
        this->m_player = this->closest_player();
        this->m_prev_state = this->m_state;
        change_state(STATE_JUMP);
        return 1;
    }

    player = (daPly_c*)dActor_c::find_with_id(this->md_cc_ac_c.other_owner);
    if (player == 0 || !is_player_actor(player))
        return 0;

    if (player->m_is_underwater != 0)
        return 0;
    if (player->m_is_metal != 0)
        return 0;
    if (player->m_is_vanish != 0)
        return 0;
    if (player->m_has_wings != 0)
        return 0;

    if (this->md_cc_ac_c.hit_flags & DCC_GRAB) {
        if (player->try_grab(*this)) {
            this->m_player = player;
            if (is_ukiki_thief(this))
                change_state(STATE_THIEF_GRABBED);
            else if (is_ukiki_star(this))
                change_state(STATE_STAR_GRABBED);
        }
    }
    return 1;
}
int daMky_c::update_safe_pos()
{
    if (this->m_with_mesh_clsn.is_on_ground() != 0) {
        dBgCh_Gnd rg;
        FxVec3 v;
        int y, z, x, s;
        y = this->m_pos.y;
        z = this->m_pos.z;
        x = this->m_pos.x;
        s = y + FX32_CONST(30);
        v.x = x;
        v.y = s;
        v.z = z;
        rg.set_obj_and_pos(v, this);
        if (rg.detect_clsn_slot0() == 0 || this->m_pos.y - rg.clsn_y > FX32_CONST(2)) {
            this->m_pos = this->m_spawn_pos;
            return 1;
        }
        this->m_spawn_pos = this->m_pos;
    }
    return 0;
}
int daMky_c::revert_off_ledge()
{
#define ABS(x) ((x) < 0 ? -(x) : (x))
    if (this->m_with_mesh_clsn.is_on_ground() != 0) {
        dBgCh_Gnd rg;
        FxVec3 pos;
        {
            int y = this->m_pos.y;
            int z = this->m_pos.z;
            int x = this->m_pos.x;
            int y2 = y + FX32_CONST(30);
            pos.x = x;
            pos.y = y2;
            pos.z = z;
        }
        rg.set_obj_and_pos(pos, this);
        if (rg.detect_clsn() == 0 || ABS(rg.clsn_y - this->m_pos.y) > FX32_ONE) {
            this->m_horz_speed = 0;
            this->m_pos.x = this->m_prev_pos.x;
            this->m_pos.y = this->m_prev_pos.y;
            this->m_pos.z = this->m_prev_pos.z;
            return 1;
        }
    }
    return 0;
}
void daMky_c::update_floor_and_walls(dBgCh_Actr* w)
{
    if (is_flag_set(this, ACTOR_FLAG_CARRIED))
        return;
    if (is_ukiki_thief(this) && this->m_state != STATE_WAIT)
        d_bg_ch_actr_update_continuous_no_lava_veneer(&this->m_with_mesh_clsn);
    else
        d_bg_ch_actr_update_continuous_veneer(&this->m_with_mesh_clsn);
    if (w->is_on_ground() != 0) {
        FxVec3 n;
        w->get_floor_result()->surface.copy_normal_to(n);
        if (n.y != 0) {
            int s = FX_MUL(n.x, this->m_speed.x) + FX_MUL(n.z, this->m_speed.z);
            this->m_speed.y = -(FX_Div(s, n.y) + FX32_CONST(8));
        }
    }
    if (w->is_on_wall() != 0) {
        FxVec3 wn;
        w->get_wall_result()->surface.copy_normal_to(wn);
    }
}
void daMky_c::update_model_and_cap()
{
    int idx;
    Mat4x3* res;
    dActor_c* obj;
    unsigned int id;
    ShortVec3 rot;
    FxVec3 trans;

    if (is_flag_set(this, ACTOR_FLAG_HELD) && this->m_player && this->m_player->m_carry_matrix) {
        idx = 0;
        if (this->m_player->is_front_sliding() || this->m_player->lost_grabbed_object()) {
            idx = 1;
        }
        if (this->m_player->create_param == PLAYER_CHAR_WARIO) {
            idx = (idx + MKY_CARRY_WARIO_ROWS) & MKY_CARRY_INDEX_MASK;
        }
        res = update_carry(*this->m_player, s_mky_carry_offsets[idx].offset);
        m_anm_model.mat4x3 = *res;
    } else {
        matrix4_x3_from_rotation_y(&this->m_anm_model.mat4x3, this->m_angle.y);
        this->m_anm_model.mat4x3.t.x = this->m_pos.x >> 3;
        this->m_anm_model.mat4x3.t.y = this->m_pos.y >> 3;
        this->m_anm_model.mat4x3.t.z = this->m_pos.z >> 3;
    }

    if (!is_in_yoshi_mouth(this)) {
        drop_shadow_rad_height(
                this->m_shadow_model,
                this->m_anm_model.mat4x3,
                FX32_CONST(90),
                FX32_CONST(400),
                MKY_SHADOW_ALPHA
        );
    }

    id = this->m_cap_unique_id;
    if (id == 0)
        return;

    obj = dActor_c::find_with_id(id);

    trans = FxVec3(FX32_CONST(0.625), 0, -FX32_CONST(2.9375));
    rot.x = MKY_CAP_PITCH;
    rot.y = 0;
    rot.z = -FX32_CONST(4);

    MatrixStack::copy(m_anm_model.mat4x3);
    MatrixStack::concat(m_anm_model.data.transforms[MKY_HEAD_JOINT]);
    MatrixStack::trans_m(trans);
    MatrixStack::xy_zrot_m(rot.x, rot.y, rot.z);
    m_cap_mtx = MatrixStack::get();

    obj->m_carry_matrix = &m_cap_mtx;
    obj->m_pos.x = this->m_pos.x;
    obj->m_pos.y = this->m_pos.y;
    obj->m_pos.z = this->m_pos.z;
}

int daMky_c::st_flee_main()
{
    short ang = this->horz_angle_to_c_player() + DEG(180);
    approach_linear(this->m_angle.y, ang, MKY_TURN_STEP_FAST);
    this->m_prev_angle.y = this->m_angle.y;
    if (dec_if_above0_byte(&this->m_action_timer) == 0)
        change_state(STATE_FOLLOW);
    this->m_anm_model.advance();
    if (is_ukiki_thief(this)) {
        this->update_pos(&this->md_cc_ac_c);
        update_safe_pos();
        update_floor_and_walls(&this->m_with_mesh_clsn);
        handle_contact();
    } else {
        this->update_pos(&this->md_cc_ac_c);
        update_floor_and_walls(&this->m_with_mesh_clsn);
        handle_contact();
        revert_off_ledge();
    }
    this->md_cc_ac_c.clear();
    this->md_cc_ac_c.refresh_frame();
    play_run_footstep_sound();
    return 1;
}
int daMky_c::st_flee_init()
{
    m_anm_model.set_anim((BCAFile*)g_monkey_run_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    this->m_anm_model.speed = FX32_ONE;
    m_horz_speed = FX32_CONST(19);
    m_action_timer = MKY_FLEE_ACTION_FRAMES;
    m_state = STATE_FLEE;
    return 1;
}

int daMky_c::st_wait_main()
{
    cycle_idle_animation();
    this->m_anm_model.advance();
    this->update_pos(&this->md_cc_ac_c);
    update_floor_and_walls(&this->m_with_mesh_clsn);
    handle_contact();
    this->md_cc_ac_c.clear();
    this->md_cc_ac_c.refresh_frame();

    if (is_ukiki_star(this)) {
        if (vec3_dist(&this->m_perch_pos, &this->m_pos) < FX32_CONST(1300)) {
            if (this->m_pos.y > this->m_perch_pos.y - FX32_CONST(300)) {
                change_state(STATE_KEEP_AWAY);
            }
        }
    } else {
        if (this->m_with_mesh_clsn.is_on_ground()) {
            dBgPi res = *m_with_mesh_clsn.get_sphere_result();
            if (res.get_clsn_id() == -1 || res.get_owner() == 0) {
                change_state(STATE_FOLLOW);
            }
        }
    }
    return 1;
}
int daMky_c::st_wait_init()
{
    m_horz_speed = 0;
    m_state = STATE_WAIT;
    return 1;
}

int daMky_c::st_push_cage_main()
{
    dActor_c* cage = dActor_c::find_with_actor_id(ACTOR_HM_BASKET, 0);
    daPly_c* player = this->closest_player();
    FxVec3 v;
    v.x = FX32_CONST(0.594);
    v.y = MKY_PUSH_VEC_Y;
    v.z = MKY_PUSH_VEC_Z;

    switch (this->m_sub_state) {
        case PUSH_STEP_FOLLOW_PATH:
            if (follow_path() != 0) {
                this->m_anm_model.set_anim(
                        (BCAFile*)g_monkey_wait2_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
                );
                this->m_anm_model.speed = FX32_ONE;
                this->m_horz_speed = 0;
                this->m_sub_state++;
            }
            play_run_footstep_sound();
            break;
        case PUSH_STEP_TURN_TO_PLAYER:
            approach_linear(this->m_angle.y, vec3_horz_angle(&this->m_pos, &player->m_pos), DEG(4.21875));
            if (vec3_dist(&this->m_pos, &player->m_pos) < FX32_CONST(150)) {
                if (player->start_talk(*this, 1) != 0) {
                    {
                        this->m_sub_state++;
                    }
                }
            }
            play_idle_sounds();
            break;
        case PUSH_STEP_TALK: {
            FxVec3 sp = this->m_pos;
            sp.y += FX32_CONST(80);
            if (player->show_message(*this, MKY_MSG_ST_PUSH_CAGE_MAIN, &sp, 1, 0) != 0) {
                this->m_anm_model.set_anim(
                        (BCAFile*)g_monkey_wait3_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
                );
                this->m_anm_model.set_flags(ANIM_LOOP);
                play_bank3_sound_at(NCS_SE_SCT_UKY_VOICE0, &this->m_cam_space_pos);
                this->m_sub_state++;
            }
            break;
        }
        case PUSH_STEP_WAIT_TALK_END:
            if (player->get_talk_state() == PLAYER_TALK_HELD) {
                player->has_finished_talking();
                this->m_anm_model.set_anim(
                        (BCAFile*)g_monkey_run_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
                );
                this->m_sub_state++;
            }
            break;
        case PUSH_STEP_TURN_TO_CAGE:
            if (approach_linear(this->m_angle.y, MKY_CAGE_FACING_YAW, DEG(5.625)) != 0) {
                this->m_anm_model.set_anim(
                        (BCAFile*)g_monkey_jump_st_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
                );
                this->m_prev_angle.y = this->m_angle.y;
                this->m_horz_speed = FX32_CONST(15);
                this->m_speed.y = FX32_CONST(47);
                play_bank3_sound_at(NCS_SE_SCT_KMO_JUMP, &this->m_cam_space_pos);
                this->m_sub_state++;
            }
            break;
        case PUSH_STEP_JUMP:
            if (this->m_with_mesh_clsn.just_hit_ground() != 0) {
                this->m_anm_model.set_anim(
                        (BCAFile*)g_monkey_jump_ed_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
                );
                this->m_horz_speed = 0;
                this->m_sub_state++;
            }
            break;
        case PUSH_STEP_LAND:
            if (this->m_anm_model.finished() != 0) {
                this->m_anm_model.set_anim(
                        (BCAFile*)g_monkey_wait2_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
                );
                this->m_anm_model.speed = FX32_ONE;
                cage->m_horz_speed = FX32_CONST(0.25);
                Audio::play_sub(NCS_BGM_NAZO, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), 0);
                this->m_action_timer = MKY_ST_PUSH_CAGE_MAIN_ACTION_TIMER_FRAMES;
                this->m_sub_state++;
            }
        case PUSH_STEP_PUSH: {
            this->m_cage_push_progress += MKY_CAGE_PUSH_STEP;
            if (this->m_cage_push_progress > MKY_CAGE_PUSH_END) {
                {
                    this->m_sub_state++;
                }
            }
        }
        case PUSH_STEP_WAIT_JINGLE:
            if (dec_if_above0_byte(&this->m_action_timer) == 0) {
                Audio::play_sub(NCS_BGM_NAZO, SOUND_VOLUME_MAX, 0, FX32_CONST(21.4), 0);
                this->m_sub_state++;
            }
            break;
        case PUSH_STEP_JUMP_OFF:
            this->m_anm_model.set_anim(
                    (BCAFile*)g_monkey_jump_st_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
            );
            cage->m_vert_accel = -FX32_CONST(2);
            cage->m_terminal_velocity = -FX32_CONST(60);
            this->m_sub_state++;
            break;
        case PUSH_STEP_WAIT_BASKET_GONE:
            if (dActor_c::find_with_actor_id(ACTOR_HM_BASKET, 0) == 0) {
                mark_for_destruction();
            }
            break;
        default:
            break;
    }

    this->m_anm_model.advance();
    update_pos(&this->md_cc_ac_c);
    update_floor_and_walls(&this->m_with_mesh_clsn);
    this->md_cc_ac_c.clear();
    return 1;
}
int daMky_c::st_push_cage_init()
{
    this->m_anm_model.set_anim((BCAFile*)g_monkey_run_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    this->m_anm_model.speed = FX32_ONE;
    this->m_path_ptr.from_id(this->create_param & MKY_PATH_ID_MASK);
    m_path_node = 1;
    m_sub_state = PUSH_STEP_FOLLOW_PATH;
    this->m_horz_speed = FX32_CONST(6);
    m_state = STATE_PUSH_CAGE;
    return 1;
}

int daMky_c::st_leave_mouth_main()
{
    d_bg_ch_actr_update_continuous_veneer(&this->m_with_mesh_clsn);
    if (this->m_with_mesh_clsn.just_hit_ground() || this->m_with_mesh_clsn.is_on_ground()) {
        this->m_speed.y = 0;
        if (is_ukiki_thief(this)) {
            dBgPi res = *m_with_mesh_clsn.get_sphere_result();
            if (res.get_clsn_id() != MKY_NO_CLSN_ID)
                change_state(STATE_WAIT);
            else
                change_state(this->m_prev_state);
        } else if (is_ukiki_star(this)) {
            if (vec3_dist(&this->m_perch_pos, &this->m_pos) < FX32_CONST(1300)
                && this->m_pos.y > this->m_perch_pos.y - FX32_CONST(300)) {
                change_state(this->m_prev_state);
            } else {
                change_state(STATE_WAIT);
            }
        }
    }

    this->m_anm_model.advance();
    this->update_pos(&this->md_cc_ac_c);
    handle_contact();
    this->md_cc_ac_c.clear();
    return 1;
}
int daMky_c::st_leave_mouth_init()
{
    typedef unsigned char u8;
    typedef unsigned short u16;
    typedef short s16;
    int* pos;
    int* py;
    int* pz;
    struct FxVec3 v;
    daPly_c* other;
    u16 ang;
    s16 s;
    int mul = FX32_CONST(75);
    m_flags &= ~ACTOR_FLAG_SPAT_OUT;
    this->m_anm_model.set_anim(
            (BCAFile*)g_monkey_jump_st_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
    );
    this->m_horz_speed = FX32_CONST(10);
    this->m_speed.y = 0;
    other = this->m_player;
    pos = &m_pos.x;
    s = other->m_angle.y;
    this->m_angle.y = s;
    s = this->m_angle.y;
    py = &m_pos.y;
    pz = &m_pos.z;
    this->m_prev_angle.y = s;
    other = this->m_player;
    {
        int* op = &other->m_pos.x;
        int t0 = op[0];
        m_pos.x = t0;
        int t1 = op[1];
        this->m_pos.y = t1;
        int t2 = op[2];
        this->m_pos.z = t2;
    }
    ang = this->m_angle.y;
    s = FX_SinIdx(ang >> 4);
    *pos = (*pos) + FX_MUL(s, mul);
    *py = (*py) + FX32_CONST(80);
    ang = this->m_angle.y;
    s = FX_CosIdx(ang >> 4);
    *pz = (*pz) + FX_MUL(s, mul);
    other = this->m_player;
    {
        int oy = other->m_pos.y;
        int oz = other->m_pos.z;
        mul = oy + FX32_CONST(80);
        v.x = other->m_pos.x;
        v.y = mul;
        v.z = oz;
    }
    this->detect_raycast_clsn(v, *reinterpret_cast<FxVec3*>(pos), 1);
    m_eating_player = 0;
    this->m_player = 0;
    this->m_state = STATE_LEAVE_MOUTH;
    return 1;
}

int daMky_c::st_star_eaten_main()
{
    extern u8 g_msg_choice_result;
    if (is_in_yoshi_mouth(this))
        m_pos = m_player->m_pos;

    if (is_flag_set(this, ACTOR_FLAG_SPAT_OUT)) {
        this->m_prev_state = STATE_KEEP_AWAY;
        change_state(STATE_LEAVE_MOUTH);
        return 1;
    }

    switch (this->m_sub_state) {
        case STAR_EATEN_STEP_WAIT_IN_MOUTH: {
            if (is_in_yoshi_mouth(this)) {
                m_pos = m_player->m_pos;
                m_sub_state++;
            } else if (!is_being_eaten(this) && !is_in_yoshi_mouth(this)) {
                m_eating_player = 0;
                change_state(this->m_prev_state);
            }
            break;
        }
        case STAR_EATEN_STEP_ASK:
            if (vec3_dist(&this->m_perch_pos, &this->m_pos) < FX32_CONST(1300)
                && this->m_pos.y > this->m_perch_pos.y - FX32_CONST(300)) {
                if (this->m_player->show_message(*this, MKY_MSG_ST_STAR_EATEN_MAIN, 0, 0, 0) != 0) {
                    play_bank3_sound_at(NCS_SE_SCT_UKY_VOICE0, &this->m_cam_space_pos);
                    this->m_sub_state++;
                }
            }
            m_pos = m_player->m_pos;
            m_action_timer = MKY_ST_STAR_EATEN_MAIN_ACTION_TIMER_FRAMES;
            break;
        case STAR_EATEN_STEP_WAIT_ANSWER:
            if (this->m_player->get_talk_state() == PLAYER_TALK_NONE) {
                u8 g = g_msg_choice_result;
                if (g == 1) {
                    this->m_player->drop_actor();
                    this->m_prev_state = STATE_PUSH_CAGE;
                    change_state(STATE_LEAVE_MOUTH);
                } else if (g == MKY_CHOICE_DECLINE) {
                    this->m_sub_state++;
                }
            }
            break;
        case STAR_EATEN_STEP_WAIT_ASK_AGAIN:
            if (dec_if_above0_byte(&this->m_action_timer) == 0) {
                this->m_sub_state = STAR_EATEN_STEP_ASK;
            }
            break;
    }
    return 1;
}
int daMky_c::st_star_eaten_init()
{
    this->m_flags &= ~ACTOR_FLAG_SPAT_OUT;
    if (vec3_dist(&this->m_perch_pos, &this->m_pos) < FX32_CONST(1300)
        && m_pos.y > m_perch_pos.y - FX32_CONST(300)) {
        m_sub_state = STAR_EATEN_STEP_WAIT_IN_MOUTH;
        this->spawn_sound_obj(1);
    } else {
        m_sub_state = STAR_EATEN_STEP_WAIT_ASK_AGAIN;
    }
    m_horz_speed = 0;
    m_action_timer = MKY_STAR_EATEN_ACTION_FRAMES;
    this->md_cc_ac_c.clear();
    m_prev_state = m_state;
    m_state = STATE_STAR_EATEN;
    return 1;
}

int daMky_c::st_thief_eaten_main()
{
    if (is_in_yoshi_mouth(this)) {
        int* p = &this->m_player->m_pos.x;
        this->m_pos.x = p[0];
        this->m_pos.y = p[1];
        this->m_pos.z = p[2];
    }

    switch (this->m_sub_state) {
        case THIEF_EATEN_STEP_WAIT_IN_MOUTH: {
            if (is_in_yoshi_mouth(this)) {
                if (this->m_has_spawned_cap != 0) {
                    ::dActor_c* a = ::dActor_c::find_with_id(this->m_cap_unique_id);
                    a->m_eating_player = m_player;
                    a->m_flags |= MFLAG_YOSHI_MOUTH_B;
                }
                this->m_sub_state++;
            } else if (!is_being_eaten(this) && !is_in_yoshi_mouth(this)) {
                m_eating_player = 0;
                change_state(this->m_prev_state);
            }
            break;
        }
        case THIEF_EATEN_STEP_MESSAGE: {
            s16 msg = (this->m_has_spawned_cap != 0) ? MKY_MSG_EATEN_CAP_SPAWNED : MKY_MSG_EATEN_NO_CAP;
            if (this->m_player->show_message(*this, msg, 0, 0, 0) != 0) {
                play_bank3_sound_at(NCS_SE_SCT_UKY_VOICE0, &this->m_cam_space_pos);
                this->m_sub_state++;
            }
            if (is_flag_set(this, ACTOR_FLAG_SPAT_OUT))
                change_state(STATE_LEAVE_MOUTH);
            break;
        }
        case THIEF_EATEN_STEP_WAIT_TALK_END:
            if (this->m_player->get_talk_state() == PLAYER_TALK_NONE) {
                this->m_player->drop_actor();
                this->m_sub_state++;
            }
            break;
        case THIEF_EATEN_STEP_WAIT_SPAT: {
            if (is_flag_set(this, ACTOR_FLAG_SPAT_OUT)) {
                if (this->m_has_spawned_cap != 0) {
                    spawn(ACTOR_OBJ_MARIO_CAP,
                          (this->m_cap_player_no << 8) | MKY_CAP_TYPE_SLIDE_TIMED,
                          this->m_player->m_pos,
                          0,
                          this->m_area_id,
                          -1);
                    ((fBase_c*)::dActor_c::find_with_id(this->m_cap_unique_id))->mark_for_destruction();
                    this->m_cap_unique_id = 0;
                    this->m_has_spawned_cap = 0;
                    this->m_prev_state = STATE_FLEE;
                }
                change_state(STATE_LEAVE_MOUTH);
            }
            break;
        }
    }

    return 1;
}
int daMky_c::st_thief_eaten_init()
{
    this->m_flags &= ~ACTOR_FLAG_SPAT_OUT;
    m_sub_state = THIEF_EATEN_STEP_WAIT_IN_MOUTH;
    this->m_horz_speed = 0;
    this->md_cc_ac_c.clear();
    this->m_with_mesh_clsn.clear_ground_flag();
    m_prev_state = m_state;
    m_state = STATE_THIEF_EATEN;
    return 1;
}

int daMky_c::st_star_grabbed_main()
{
    extern dCamera_c* g_camera;
    extern unsigned char g_msg_choice_result;

    this->m_angle.y = this->m_player->m_angle.y;
    this->m_prev_angle.y = this->m_angle.y;

    if (!is_flag_set(this, ACTOR_FLAG_HELD) || is_flag_set(this, ACTOR_FLAG_DROPPED)) {
        daPly_c* other = this->m_player;
        FxVec3 v;
        int oy = other->m_pos.y;
        int oz = other->m_pos.z;
        int vy = oy + FX32_CONST(50);
        v.x = other->m_pos.x;
        v.y = vy;
        v.z = oz;
        this->detect_raycast_clsn(v, this->m_pos, 1);

        if (vec3_dist(&this->m_perch_pos, &this->m_pos) < FX32_CONST(1300)
            && this->m_pos.y > this->m_perch_pos.y - FX32_CONST(300)) {
            change_state(STATE_KEEP_AWAY);
        } else {
            change_state(STATE_WAIT);
        }
        this->m_player = 0;
        return 1;
    }

    switch (this->m_sub_state) {
        case STAR_GRAB_STEP_ASK:
            if (vec3_dist(&this->m_perch_pos, &this->m_pos) < FX32_CONST(1300)
                && this->m_pos.y > this->m_perch_pos.y - FX32_CONST(300)) {
                if (this->m_player->start_talk(*this, 1) != 0) {
                    FxVec3 camPos;
                    {
                        FxVec3* src = &g_camera->pos;
                        camPos.x = src->x;
                        camPos.y = src->y;
                        camPos.z = src->z;
                    }
                    short ang = vec3_horz_angle(&camPos, &this->m_player->m_pos);
                    {
                        FxVec3* op = &this->m_player->m_pos;
                        MatrixStack::trans_s(op->x, op->y, op->z);
                    }
                    MatrixStack::yrot_m(ang);
                    MatrixStack::trans_m(0, 0, -FX32_CONST(100));

                    FxVec3 msg_pos;
                    msg_pos.x = MatrixStack::get().t.x;
                    msg_pos.y = MatrixStack::get().t.y;
                    msg_pos.z = MatrixStack::get().t.z;
                    msg_pos.y = this->m_pos.y + FX32_CONST(100);

                    if (this->m_player->show_message(
                                *this, MKY_MSG_ST_STAR_GRABBED_MAIN, &msg_pos, 0, MKY_TALK_CAMERA_HOLD_SCRIPT
                        )
                        != 0) {
                        play_bank3_sound_at(NCS_SE_SCT_UKY_VOICE0, &this->m_cam_space_pos);
                        this->m_sub_state++;
                    }
                }
            }
            this->m_action_timer = MKY_ST_STAR_GRABBED_MAIN_ACTION_TIMER_FRAMES;
            break;
        case STAR_GRAB_STEP_WAIT_ANSWER:
            if (this->m_player->get_talk_state() == PLAYER_TALK_NONE) {
                unsigned char g = g_msg_choice_result;
                if (g == 1) {
                    this->m_player->drop_actor();
                    change_state(STATE_PUSH_CAGE);
                } else if (g == MKY_CHOICE_DECLINE) {
                    this->m_sub_state++;
                }
            }
            break;
        case STAR_GRAB_STEP_WAIT_ASK_AGAIN:
            if (dec_if_above0_byte(&this->m_action_timer) == 0)
                this->m_sub_state = STAR_GRAB_STEP_ASK;
            break;
    }

    this->m_anm_model.advance();
    this->md_cc_ac_c.clear();
    return 1;
}
int daMky_c::st_star_grabbed_init()
{
    this->m_anm_model.set_anim((BCAFile*)g_monkey_hold_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    this->m_anm_model.speed = FX32_ONE;
    if (vec3_dist(&this->m_perch_pos, &this->m_pos) < FX32_CONST(1300)
        && this->m_pos.y > m_perch_pos.y - FX32_CONST(300)) {
        m_sub_state = STAR_GRAB_STEP_ASK;
        this->spawn_sound_obj(1);
    } else {
        m_sub_state = STAR_GRAB_STEP_WAIT_ASK_AGAIN;
    }
    m_action_timer = MKY_STAR_GRABBED_ACTION_FRAMES;
    m_state = STATE_STAR_GRABBED;
    return 1;
}

int daMky_c::st_thief_grabbed_main()
{
    typedef short s16;
    typedef signed char s8;
    typedef unsigned char u8;
    typedef unsigned int u32;
    typedef int s32;

    extern dCamera_c* g_camera;
    int msg;
    s16 a = this->m_player->m_angle.y;
    this->m_angle.y = a;
    this->m_prev_angle.y = this->m_angle.y;

    switch (this->m_sub_state) {
        case THIEF_GRAB_STEP_TAKE_CAP:
            if (this->m_has_spawned_cap != 0) {
                {
                    daPly_c* p = this->m_player;
                    int t = (p->m_character == p->create_param);
                    t = (t != 0);
                    this->m_player_was_own_character = t;
                }
                if (this->m_player_was_own_character == 0) {
                    daPly_c* p = this->m_player;
                    p->m_has_no_cap = 1;
                } else {
                    SaveImage::player_lose_cap();
                }
                {
                    daPly_c* p = this->m_player;
                    void* spawned;
                    this->m_cap_player_no = p->create_param;
                    msg = this->m_area_id;
                    spawned
                            = spawn(ACTOR_OBJ_MARIO_CAP,
                                    (this->m_cap_player_no << 8) | MKY_CAP_TYPE_TOUCH_WAIT,
                                    this->m_pos,
                                    0,
                                    msg,
                                    -1);
                    this->m_cap_unique_id = ((dActor_c*)spawned)->unique_id;
                }
            } else {
                if (this->m_player_was_own_character != 0)
                    sound_play_bank2_2_d(NCS_SE_SYS_SMALL_HAPPY);
            }
            this->m_sub_state++;
        case THIEF_GRAB_STEP_MESSAGE: {
            s16 ang;
            FxVec3 camPos;
            FxVec3 msg_pos;
            {
                u8 fl = this->m_has_spawned_cap;
                msg = fl ? MKY_MSG_GRAB_CAP_SPAWNED : MKY_MSG_GRAB_NO_CAP;
                dCamera_c* cam_base = g_camera;
                FxVec3* src = &cam_base->pos;
                camPos.x = src->x;
                camPos.y = src->y;
                camPos.z = src->z;
                ang = vec3_horz_angle(&camPos, &this->m_player->m_pos);
            }
            {
                int* op = &this->m_player->m_pos.x;
                MatrixStack::trans_s(op[0], op[1], op[2]);
            }
            MatrixStack::yrot_m(ang);
            MatrixStack::trans_m(0, 0, -FX32_CONST(100));
            {
                int msg_arg = (msg << 16) >> 16;
                int my = MatrixStack::get().t.y;
                int mx = MatrixStack::get().t.x;
                int mz = MatrixStack::get().t.z;
                msg_pos.x = mx;
                msg_pos.y = my;
                msg_pos.z = mz;
                msg_pos.y = this->m_pos.y + FX32_CONST(100);
                if (this->m_player->show_message(*this, msg_arg, &msg_pos, 0, MKY_TALK_CAMERA_HOLD_SCRIPT)
                    != 0) {
                    play_bank3_sound_at(NCS_SE_SCT_UKY_VOICE0, &this->m_cam_space_pos);
                    this->m_sub_state++;
                }
            }
            break;
        }
        case THIEF_GRAB_STEP_WAIT_TALK_END:
            if (this->m_player->get_talk_state() == PLAYER_TALK_NONE) {
                if (this->m_has_spawned_cap != 0) {
                    this->m_flags &= ~ACTOR_FLAG_NOT_THROWABLE;
                    this->m_player->drop_actor();
                    this->m_flags |= ACTOR_FLAG_NOT_THROWABLE;
                } else {
                    this->m_player->drop_actor();
                }
                this->m_sub_state++;
            }
            break;
        case THIEF_GRAB_STEP_RELEASED: {
            if (!is_flag_set(this, ACTOR_FLAG_HELD)) {
                if (this->m_has_spawned_cap != 0) {
                    if (this->m_player_was_own_character == 0) {
                        daPly_c* p = this->m_player;
                        p->set_new_hat_character(p->m_character, 0, 0);
                    }
                    this->m_prev_state = STATE_KEEP_AWAY;
                    change_state(STATE_JUMP);
                } else {
                    dActor_c* act = dActor_c::find_with_id(this->m_cap_unique_id);
                    act->m_carry_matrix = 0;
                    {
                        int* src = &this->m_player->m_pos.x;
                        act->m_pos.x = src[0];
                        act->m_pos.y = src[1];
                        act->m_pos.z = src[2];
                    }
                    this->m_cap_unique_id = 0;
                    change_state(STATE_FLEE);
                }
                this->m_player = 0;
            }
            break;
        }
        case THIEF_GRAB_STEP_TOGGLE_CAP: {
            daPly_c* p = this->m_player;
            if (p->m_is_metal == 0 && p->m_is_vanish == 0 && p->m_has_wings == 0) {
                this->m_sub_state = THIEF_GRAB_STEP_TAKE_CAP;
                this->m_has_spawned_cap ^= 1;
                break;
            }
        }
        case THIEF_GRAB_STEP_WAIT_LET_GO:
            if (!is_flag_set(this, ACTOR_FLAG_HELD) || is_flag_set(this, ACTOR_FLAG_DROPPED)) {
                change_state(STATE_FLEE);
                this->m_player = 0;
            }
            break;
        default:
            break;
    }

    this->m_anm_model.advance();
    this->md_cc_ac_c.clear();
    return 1;
}
int daMky_c::st_thief_grabbed_init()
{
    this->m_anm_model.set_anim((BCAFile*)g_monkey_hold_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    this->m_anm_model.speed = FX32_ONE;
    if (m_has_spawned_cap == 0 && SaveImage::has_player_lost_cap()) {
        m_sub_state = THIEF_GRAB_STEP_WAIT_LET_GO;
    } else {
        daPly_c* p = this->m_player;
        if (p->m_is_metal != 0 || p->m_is_vanish != 0 || p->m_has_wings != 0) {
            m_sub_state = THIEF_GRAB_STEP_TOGGLE_CAP;
        } else {
            m_sub_state = THIEF_GRAB_STEP_TAKE_CAP;
            this->m_has_spawned_cap ^= 1;
        }
    }
    m_state = STATE_THIEF_GRABBED;
    return 1;
}

int daMky_c::st_jump_main()
{
    this->m_anm_model.advance();
    this->update_pos(&this->md_cc_ac_c);
    update_floor_and_walls(&this->m_with_mesh_clsn);
    if (this->m_with_mesh_clsn.just_hit_ground() != 0) {
        this->m_with_mesh_clsn.clear_lim_mov_flag();
        this->m_anm_model.set_anim((BCAFile*)g_monkey_run_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
        this->m_anm_model.speed = FX32_ONE;
        this->m_spawn_pos = this->m_pos;
        change_state(this->m_prev_state);
    }
    this->md_cc_ac_c.clear();
    handle_contact();
    return 1;
}
int daMky_c::st_jump_init()
{
    typedef short s16;

    daPly_c* p;

    p = this->m_player;
    if (p == 0)
        p = this->closest_player();

    if (is_ukiki_thief(this)) {
        this->m_angle.y = vec3_horz_angle(&this->m_pos, &this->m_perch_pos);
    } else if (vec3_dist(&this->m_perch_pos, &this->m_pos) < FX32_CONST(1300)
               && this->m_pos.y > this->m_perch_pos.y - FX32_CONST(300)) {
        this->m_angle.y = vec3_horz_angle(&this->m_pos, &p->m_pos);
    } else {
        this->m_angle.y = vec3_horz_angle(&this->m_pos, &this->m_perch_pos);
    }

    this->m_prev_angle.y = this->m_angle.y;
    this->m_horz_speed = FX32_CONST(13);
    this->m_speed.y = is_ukiki_thief(this) ? FX32_CONST(35) : FX32_CONST(30);

    this->m_with_mesh_clsn.set_lim_mov_flag();
    this->m_anm_model.set_anim(
            (BCAFile*)g_monkey_jump_st_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
    );
    play_bank3_sound_at(NCS_SE_SCT_UKY_VOICE0, &this->m_cam_space_pos);
    play_bank3_sound_at(NCS_SE_SCT_KMO_JUMP, &this->m_cam_space_pos);
    this->m_state = STATE_JUMP;
    return 1;
}

int daMky_c::st_keep_away_main()
{
    typedef short s16;

    daPly_c* p;
    fx32 dist;
    s16 angle;
    int on_wall;

    p = this->m_player;
    if (p == 0)
        p = this->closest_player();

    dist = vec3_dist(&this->m_pos, &p->m_pos);

    if ((is_ukiki_star(this) && vec3_dist(&this->m_perch_pos, &p->m_pos) > FX32_CONST(1300))
        || p->m_pos.y < this->m_perch_pos.y - FX32_CONST(300)) {
        this->m_sub_state = KEEP_STEP_STAND;
    }

    switch (this->m_sub_state) {
        case KEEP_STEP_FLEE:
            angle = vec3_horz_angle(&this->m_pos, &p->m_pos) + DEG(180);
            this->m_horz_speed = FX32_CONST(19);
            if (dist >= FX32_CONST(500))
                this->m_sub_state = KEEP_STEP_STAND;
            break;
        case KEEP_STEP_APPROACH:
            angle = vec3_horz_angle(&this->m_pos, &p->m_pos);
            this->m_horz_speed = FX32_CONST(12);
            if (dist < FX32_CONST(400))
                this->m_sub_state = KEEP_STEP_FLEE;
            else if (dist < FX32_CONST(500))
                this->m_sub_state = KEEP_STEP_STAND;
            break;
        case KEEP_STEP_STAND:
            angle = vec3_horz_angle(&this->m_pos, &p->m_pos);
            this->m_horz_speed = 0;
            if (dist < FX32_CONST(400))
                this->m_sub_state = KEEP_STEP_FLEE;
            else if (dist >= FX32_CONST(600))
                this->m_sub_state = KEEP_STEP_APPROACH;
            break;
    }

    approach_linear(this->m_angle.y, angle, MKY_TURN_STEP_FAST);
    this->m_prev_angle.y = this->m_angle.y;
    if (this->m_horz_speed != 0)
        this->m_anm_model.set_anim((BCAFile*)g_monkey_run_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    else
        cycle_idle_animation();

    this->m_anm_model.advance();

    if (is_ukiki_thief(this)) {
        update_pos(&this->md_cc_ac_c);
        on_wall = (update_safe_pos() | this->m_with_mesh_clsn.is_on_wall()) != 0;
        update_floor_and_walls(&this->m_with_mesh_clsn);
        handle_contact();
    } else {
        update_pos(&this->md_cc_ac_c);
        update_floor_and_walls(&this->m_with_mesh_clsn);
        handle_contact();
        on_wall = (revert_off_ledge() | this->m_with_mesh_clsn.is_on_wall()) != 0;
    }

    if (this->m_state == STATE_KEEP_AWAY && on_wall && dist < FX32_CONST(300)) {
        if (p->m_horz_speed > FX32_CONST(9) || p->is_in_air() != 0) {
            this->m_prev_state = STATE_KEEP_AWAY;
            change_state(STATE_JUMP);
        }
    }

    this->md_cc_ac_c.clear();
    if (this->m_state == STATE_KEEP_AWAY)
        this->md_cc_ac_c.refresh_frame();
    play_run_footstep_sound();
    return 1;
}
int daMky_c::st_keep_away_init()
{
    m_sub_state = KEEP_STEP_FLEE;
    m_state = STATE_KEEP_AWAY;
    return 1;
}

int daMky_c::st_follow_main()
{
    typedef short s16;
    int dist = this->dist_to_c_player();
    if (dist > FX32_CONST(350)) {
        this->m_horz_speed = FX32_CONST(12);
        this->m_anm_model.set_anim((BCAFile*)g_monkey_run_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    } else if (dist <= FX32_CONST(250)) {
        this->m_horz_speed = 0;
        cycle_idle_animation();
    }
    approach_linear(this->m_angle.y, this->horz_angle_to_c_player(), MKY_TURN_STEP_SLOW);
    this->m_prev_angle.y = this->m_angle.y;
    this->m_anm_model.speed = FX32_ONE;
    this->m_anm_model.advance();
    if (is_ukiki_thief(this)) {
        this->update_pos(&this->md_cc_ac_c);
        update_safe_pos();
        update_floor_and_walls(&this->m_with_mesh_clsn);
        handle_contact();
    } else {
        this->update_pos(&this->md_cc_ac_c);
        update_floor_and_walls(&this->m_with_mesh_clsn);
        handle_contact();
        revert_off_ledge();
    }
    this->md_cc_ac_c.clear();
    this->md_cc_ac_c.refresh_frame();
    play_run_footstep_sound();
    return 1;
}
int daMky_c::st_follow_init()
{
    m_state = STATE_FOLLOW;
    return 1;
}

void daMky_c::call_state_update()
{
    (this->*m_state_desc->update)();
}
void daMky_c::call_state_enter()
{
    (this->*m_state_desc->enter)();
}
void daMky_c::change_state(int idx)
{
    extern StateProcs s_mky_states[];

    this->m_state_desc = &s_mky_states[idx];
    call_state_enter();
}
extern ModelFileRef g_monkey_model_file;

extern "C" {
extern ModelFileRef g_mario_cap_model_file;
extern ModelFileRef g_luigi_cap_model_file;
extern ModelFileRef g_wario_cap_model_file;
extern SharedFileRef* s_monkey_anim_files[10];
}

s32 daMky_c::cleanup_resources()
{
    int i;
    g_mario_cap_model_file.release();
    g_luigi_cap_model_file.release();
    g_wario_cap_model_file.release();
    g_monkey_model_file.release();
    for (i = 0; i < MKY_NUM_MONKEY_ANIM_FILES; i++)
        s_monkey_anim_files[i]->release();
    return 1;
}

void daMky_c::on_pending_destroy()
{ }

s32 daMky_c::render()
{
    if (is_in_yoshi_mouth(this))
        return 1;
    m_anm_model.dExtSimpleModel_c::render(0);
    return 1;
}

s32 daMky_c::behavior()
{
    if (is_too_far_away_from_player(FX32_CONST(1500)) != 0 && m_state != STATE_PUSH_CAGE) {
        if (is_ukiki_thief(this) && m_has_spawned_cap == 0 && SaveImage::has_player_lost_cap() != 0) {
            daPly_c* pl = closest_player();
            unsigned cp = pl->create_param;
            if (cp < MKY_NUM_PLAYABLE_CAP_OWNERS) {
                dActor_c* spawned;
                m_cap_player_no = cp;
                spawned
                        = spawn(ACTOR_OBJ_MARIO_CAP,
                                (m_cap_player_no << 8) | MKY_CAP_TYPE_TOUCH_WAIT,
                                m_pos,
                                0,
                                m_area_id,
                                -1);
                m_cap_unique_id = spawned->unique_id;
                m_has_spawned_cap = 1;
                change_state(STATE_KEEP_AWAY);
            }
        }
        return_to_perch();
    } else {
        call_state_update();
        m_anm_model.update_verts();
        update_model_and_cap();
    }
    return 1;
}

s32 daMky_c::init_resources()
{
    int i;

    dExtSimpleModel_c::load_file(g_mario_cap_model_file);
    dExtSimpleModel_c::load_file(g_luigi_cap_model_file);
    dExtSimpleModel_c::load_file(g_wario_cap_model_file);
    m_anm_model.set_file(dExtSimpleModel_c::load_file(g_monkey_model_file), 1, 1);
    for (i = 0; i < MKY_NUM_MONKEY_ANIM_FILES; i++)
        dExtFrameCtrl_c::load_file(*s_monkey_anim_files[i]);
    if (m_shadow_model.init_cylinder() == 0)
        return 0;
    m_anm_model.set_anim((BCAFile*)g_monkey_wait1_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_ONE;
    md_cc_ac_c.init(
            this,
            FX32_CONST(40),
            FX32_CONST(100),
            DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT,
            DCC_GRAB | DCC_YOSHI_TONGUE | DCC_FIRE
    );
    m_with_mesh_clsn.init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_perch_pos = m_pos;
    m_perch_pos.y += FX32_CONST(100);
    m_spawn_pos = m_pos;
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    m_player = 0;
    m_cap_unique_id = 0;
    m_reset_timer = MKY_INIT_RESOURCES_RESET_TIMER_FRAMES;
    if (is_ukiki_thief(this)) {
        if (SaveImage::has_player_lost_cap() != 0) {
            daPly_c* player = closest_player();
            if (player->create_param < PLAYER_CHAR_YOSHI) {
                dActor_c* spawned;
                m_cap_player_no = player->create_param;
                spawned
                        = spawn(ACTOR_OBJ_MARIO_CAP,
                                (m_cap_player_no << 8) | MKY_CAP_TYPE_TOUCH_WAIT,
                                m_pos,
                                0,
                                m_area_id,
                                -1);
                m_cap_unique_id = spawned->unique_id;
                m_has_spawned_cap = 1;
                change_state(STATE_KEEP_AWAY);
            } else {
                change_state(STATE_FOLLOW);
            }
        } else {
            change_state(STATE_FOLLOW);
        }
    } else if (is_ukiki_star(this)) {
        change_state(STATE_KEEP_AWAY);
    }
    update_model_and_cap();
    return 1;
}

void daMky_c::on_turn_into_egg(daPly_c& player)
{
    mark_for_destruction();
}

daMky_c* da_mky_c_class_init_monkey_star()
{
    return new daMky_c();
}

daMky_c* da_mky_c_class_init_monkey_thief()
{
    return new daMky_c();
}

enum {
    ASSET_MONKEY_BMD = 0x03aa,
    ASSET_MONKEY_HOLD_BCA = 0x03ab,
    ASSET_MONKEY_JUMP_ED_BCA = 0x03ac,
    ASSET_MONKEY_JUMP_ST_BCA = 0x03ad,
    ASSET_MONKEY_RUN_BCA = 0x03ae,
    ASSET_MONKEY_RUN_ED_BCA = 0x03af,
    ASSET_MONKEY_RUN_ST_BCA = 0x03b0,
    ASSET_MONKEY_WAIT1_BCA = 0x03b1,
    ASSET_MONKEY_WAIT2_BCA = 0x03b2,
    ASSET_MONKEY_WAIT3_BCA = 0x03b3,
    ASSET_MONKEY_WAIT4_BCA = 0x03b4
};

ModelFileRef g_monkey_model_file(ASSET_MONKEY_BMD);
AnimationFileRef g_monkey_hold_animation_file(ASSET_MONKEY_HOLD_BCA);
AnimationFileRef g_monkey_jump_st_animation_file(ASSET_MONKEY_JUMP_ST_BCA);
AnimationFileRef g_monkey_jump_ed_animation_file(ASSET_MONKEY_JUMP_ED_BCA);
AnimationFileRef g_monkey_run_st_animation_file(ASSET_MONKEY_RUN_ST_BCA);
AnimationFileRef g_monkey_run_animation_file(ASSET_MONKEY_RUN_BCA);
AnimationFileRef g_monkey_run_ed_animation_file(ASSET_MONKEY_RUN_ED_BCA);
AnimationFileRef g_monkey_wait1_animation_file(ASSET_MONKEY_WAIT1_BCA);
AnimationFileRef g_monkey_wait2_animation_file(ASSET_MONKEY_WAIT2_BCA);
AnimationFileRef g_monkey_wait3_animation_file(ASSET_MONKEY_WAIT3_BCA);
AnimationFileRef g_monkey_wait4_animation_file(ASSET_MONKEY_WAIT4_BCA);

extern "C" daMky_c::StateProcs s_mky_states[11] = {
    { &daMky_c::st_follow_init, &daMky_c::st_follow_main },
    { &daMky_c::st_keep_away_init, &daMky_c::st_keep_away_main },
    { &daMky_c::st_jump_init, &daMky_c::st_jump_main },
    { &daMky_c::st_thief_grabbed_init, &daMky_c::st_thief_grabbed_main },
    { &daMky_c::st_star_grabbed_init, &daMky_c::st_star_grabbed_main },
    { &daMky_c::st_thief_eaten_init, &daMky_c::st_thief_eaten_main },
    { &daMky_c::st_star_eaten_init, &daMky_c::st_star_eaten_main },
    { &daMky_c::st_leave_mouth_init, &daMky_c::st_leave_mouth_main },
    { &daMky_c::st_push_cage_init, &daMky_c::st_push_cage_main },
    { &daMky_c::st_wait_init, &daMky_c::st_wait_main },
    { &daMky_c::st_flee_init, &daMky_c::st_flee_main },
};

inline MkyOff::MkyOff(int px, int py, int pz, int)
{
    offset.x = px;
    offset.y = py;
    offset.z = pz;
}
inline MkyOff::MkyOff(int px, int py, int pz)
{
    unsigned int* p = (unsigned int*)this;
    p[0] = px;
    p[1] = py;
    p[2] = pz;
}

MkyOff s_mky_carry_offsets[4] = {
    MkyOff(0x1c000, -0x42000, 0x18000, 0),
    MkyOff(0x1c000, -0x28000, 0x28000),
    MkyOff(0x2b000, -0x42000, 0x18000),
    MkyOff(0x30000, -0x1e000, 0x1e000),
};
