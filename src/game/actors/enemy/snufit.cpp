#include "game/actors/enemy/snufit.h"
#include "base_types.h"
#include "game/game_common.h"
#include "game/game_decls.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/approach.h"
#include "game/actor/spawn_params.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"

#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"
#include "game/actor/enemy_defeat_ids.h"

#define YUREI_MUCHO_SHADOW_ALPHA 15
#define YUREI_MUCHO_HIT_MASK (DCC_MEGA_CHARACTER | DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_YOSHI_TONGUE | DCC_FIRE | 0x30800)
#define YUREI_MUCHO_KILL_MODE 3
#define YUREI_MUCHO_TURN_DIVISOR 0xa
#define YUREI_MUCHO_HEAD_BONE 4
#define YUREI_MUCHO_WANDER_RANDOM_MASK 0x1f
#define YUREI_MUCHO_IDLE_BASE_FRAMES 50
#define YUREI_MUCHO_WANDER_MIN_FRAMES 20
#define YUREI_MUCHO_SHOT_FRAME 0xf
#define YUREI_MUCHO_MAX_SHOTS 3
#define YUREI_MUCHO_SHOT_GAP_FRAMES 4
#define YUREI_MUCHO_CHASE_FRAMES 50
#define YUREI_MUCHO_BUMPED_FRAMES 10
#define YUREI_MUCHO_HURT_DAMAGE 2

#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191
#define ACTOR_PROPELLER_HEYHO_FIRE 233

struct Vec3Words {
    int w[3];
};

extern void play_bank3_sound_at_position(unsigned int id, const FxVec3* v);

enum DaYureiMuchoCAssetId {
    ASSET_YUREI_MUCHO_BMD = 0x042d,
    ASSET_YUREI_MUCHO_ATTACK_BCA = 0x042e,
    ASSET_YUREI_MUCHO_BALL_BMD = 0x042f,
    ASSET_YUREI_MUCHO_WAIT_BCA = 0x0430
};

ModelFileRef g_yurei_mucho_ball_model_file(ASSET_YUREI_MUCHO_BALL_BMD);
ModelFileRef g_yurei_mucho_model_file(ASSET_YUREI_MUCHO_BMD);
AnimationFileRef g_yurei_mucho_wait_anim_file(ASSET_YUREI_MUCHO_WAIT_BCA);
AnimationFileRef g_yurei_mucho_attack_anim_file(ASSET_YUREI_MUCHO_ATTACK_BCA);

extern daYurei_Mucho_c::MachineState s_yurei_mucho_idle_state;
extern daYurei_Mucho_c::MachineState s_yurei_mucho_chase_state;
extern daYurei_Mucho_c::MachineState s_shoot_state;
extern daYurei_Mucho_c::MachineState s_bumped_state;

daYurei_Mucho_c* da_yurei_mucho_c_class_init(void)
{
    return new daYurei_Mucho_c();
}

s32 daYurei_Mucho_c::on_yoshi_try_eat()
{
    return YOSHI_EAT_SWALLOW;
}

void daYurei_Mucho_c::on_turn_into_egg(daPly_c& player)
{
    give_player_coins(player, (m_extra_coin_count + 1), 0);
    kill_and_track_in_death_table();
}

s32 daYurei_Mucho_c::on_aimed_at_with_egg()
{
    return 0;
}

int daYurei_Mucho_c::init_resources()
{
    m_anm_model.set_file(dExtSimpleModel_c::load_file(g_yurei_mucho_model_file), 1, -1);
    dExtSimpleModel_c::load_file(g_yurei_mucho_ball_model_file);
    m_shadow_model.init_cylinder();
    dExtFrameCtrl_c::load_file(g_yurei_mucho_wait_anim_file);
    dExtFrameCtrl_c::load_file(g_yurei_mucho_attack_anim_file);
    m_terminal_velocity = -FX32_CONST(30);
    md_cc_ac_c.init(this, FX32_CONST(56), FX32_CONST(126), DCC_ENEMY, YUREI_MUCHO_HIT_MASK);
    m_angle.y = m_prev_angle.y;
    m_with_mesh_clsn.init(this, FX32_CONST(70), 0, 0, 0);
    m_coin_type = ENEMY_COIN_PLAIN;
    m_extra_coin_count = 1;
    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_anm_model.speed = FX32_ONE;
    change_state(&s_yurei_mucho_idle_state);
    return 1;
}

int daYurei_Mucho_c::behavior()
{
    if (update_yoshi_eat(m_with_mesh_clsn) != 0) {
        md_cc_ac_c.clear();
        if (m_eaten_by_yoshi != 0) {
            if (m_spit_out_timer == 0) {
                md_cc_ac_c.refresh_frame();
            }
        }
        update_model_transform();
        m_home_pos.x = m_pos.x;
        m_home_pos.y = m_pos.y;
        m_home_pos.z = m_pos.z;
        change_state(&s_yurei_mucho_idle_state);
        return 1;
    }
    if (update_kill_by_invincible_char(m_with_mesh_clsn, m_anm_model, YUREI_MUCHO_KILL_MODE) != 0) {
        return 1;
    }
    if (m_death_state != ENEMY_DEATH_NONE) {
        approach_angle(&m_angle.x, -DEG(90), YUREI_MUCHO_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));
        update_death(m_with_mesh_clsn);
        update_model_transform();
        return 1;
    }
    dec_if_above0_short(&m_state_timer);
    {
        MachineState* q = m_current_state;
        if (q->m_main != 0) {
            (this->*(q->m_main))();
        }
    }
    {
        int fall_speed = m_speed.y + m_vert_accel;
        int clamped = m_terminal_velocity;
        if (fall_speed >= clamped) {
            clamped = fall_speed;
        }
        int keep = m_speed.z;
        m_speed.y = clamped;
        m_speed.z = keep;
    }
    if (m_current_state != &s_shoot_state) {
        int ang;
        fx16 sine;
        int result;
        m_bob_angle += DEG(2.8125);
        ang = m_bob_angle;

        sine = FX_SinIdx((unsigned short)(short)ang >> 4);
        result = FX_MUL(sine, FX32_CONST(70));
        approach_linear(m_pos.y, m_home_pos.y + (result + FX32_CONST(180)), FX32_CONST(3));
    }
    update_pos_with_only_speed(&md_cc_ac_c);
    update_wm_clsn(m_with_mesh_clsn, 0);
    update_model_transform();
    if (m_current_state != &s_bumped_state) {
        m_angle.x = m_prev_angle.x;
        m_angle.y = m_prev_angle.y;
        m_angle.z = m_prev_angle.z;
        handle_collision();
    }
    md_cc_ac_c.clear();
    {
        daPly_c* p = closest_player();
        if (p != 0 && p->m_is_vanish == 0) {
            md_cc_ac_c.refresh_frame();
        }
    }
    m_anm_model.advance();
    return 1;
}

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
}

int daYurei_Mucho_c::render()
{
    if (is_in_yoshi_mouth(this))
        return 1;
    m_anm_model.render(0);
    return 1;
}

void daYurei_Mucho_c::on_pending_destroy()
{ }

int daYurei_Mucho_c::cleanup_resources()
{
    g_yurei_mucho_ball_model_file.release();
    g_yurei_mucho_model_file.release();
    g_yurei_mucho_wait_anim_file.release();
    g_yurei_mucho_attack_anim_file.release();
    return 1;
}

void daYurei_Mucho_c::update_model_transform()
{
    FxVec3 v;

    vec3_asr(&v, &m_pos, 3);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);

    m_anm_model.mat4x3 = g_scratch_mtx;
    m_shot_pos.x = 0;
    m_shot_pos.y = 0;
    m_shot_pos.z = 0;
    g_scratch_mtx = m_anm_model.mat4x3;

    MTX_Concat43(&m_anm_model.data.transforms[YUREI_MUCHO_HEAD_BONE], &g_scratch_mtx, &g_scratch_mtx);

    m_shot_pos.x = g_scratch_mtx.t.x;
    m_shot_pos.y = g_scratch_mtx.t.y;
    m_shot_pos.z = g_scratch_mtx.t.z;
    m_shot_pos.x <<= 3;
    m_shot_pos.y <<= 3;
    m_shot_pos.y -= FX32_CONST(10);
    m_shot_pos.z <<= 3;

    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x >> 3, (m_pos.y - FX32_CONST(24)) >> 3, m_pos.z >> 3);

    m_shadow_mat = g_scratch_mtx;

    drop_shadow_rad_height(
            m_shadow_model, m_shadow_mat, FX32_CONST(100), FX32_CONST(600), YUREI_MUCHO_SHADOW_ALPHA
    );
}

int daYurei_Mucho_c::change_state(MachineState* s)
{
    m_current_state = s;
    MachineState* q = m_current_state;
    if (q->m_enter == 0) {
        return 1;
    }
    return (this->*(q->m_enter))();
}

int daYurei_Mucho_c::enter_idle()
{
    m_target_angle = (((u32)random_int_internal(&g_actor_rng.value) >> 8) << 0xc);
    m_state_timer
            = ((((u32)random_int_internal(&g_actor_rng.value) >> 8) & YUREI_MUCHO_WANDER_RANDOM_MASK)
               + YUREI_MUCHO_IDLE_BASE_FRAMES);
    m_anm_model.set_anim((BCAFile*)g_yurei_mucho_wait_anim_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daYurei_Mucho_c::update_idle()
{
    FxVec3 in;
    FxVec3 dp;
    daPly_c* pl;
    int* pos;

    in.x = 0;
    in.y = 0;
    in.z = 0;

    if (vec3_dist(&m_pos, &m_home_pos) > FX32_CONST(500) || m_with_mesh_clsn.is_on_wall() != 0) {
        m_target_angle = vec3_horz_angle(&m_pos, &m_home_pos);
        if (m_state_timer < YUREI_MUCHO_WANDER_MIN_FRAMES)
            m_state_timer = YUREI_MUCHO_WANDER_MIN_FRAMES;
    }

    approach_angle(&m_prev_angle.y, m_target_angle, YUREI_MUCHO_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));
    approach_angle(&m_prev_angle.x, 0, 1, DEG(7.03125), DEG(7.03125));

    in.z = FX32_CONST(10);
    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
    MTX_MultVec43(&in, &g_scratch_mtx, &m_speed);

    if (m_state_timer == 0) {
        change_state(&s_yurei_mucho_idle_state);
        return 1;
    }

    pl = closest_non_vanish_player();
    if (pl != 0) {
        pos = &pl->m_pos.x;
        dp.x = pos[0];
        dp.y = pos[1];
        dp.z = pos[2];

        if (vec3_dist(&m_pos, &dp) < FX32_CONST(1000)) {
            m_state_timer = YUREI_MUCHO_WANDER_MIN_FRAMES;
            change_state(&s_yurei_mucho_chase_state);
        }
    }

    return 1;
}

int daYurei_Mucho_c::enter_chase()
{
    m_speed.x = 0;
    m_speed.y = 0;
    m_speed.z = 0;
    return 1;
}

int daYurei_Mucho_c::update_chase()
{
    short pitch = 0;
    daPly_c* p = closest_non_vanish_player();
    if (p != 0) {
        VecFx32 player_pos = p->m_pos;
        FxVec3 v;
        FxVec3 a;
        a.x = player_pos.x;
        a.y = player_pos.y;
        a.z = player_pos.z;
        m_target_angle = vec3_horz_angle(&m_pos, &a);
        FxVec3 b;
        b.x = player_pos.x;
        b.y = player_pos.y;
        b.z = player_pos.z;
        pitch = vec3_vert_angle(&m_pos, &b);
        if (vec3_dist(&m_pos, &player_pos) >= FX32_CONST(500)) {
            m_speed.x = 0;
            m_speed.y = 0;
            m_speed.z = 0;
        } else {
            v.z = 0;
            v.z = -FX32_ONE;
            v.x = 0;
            v.y = 0;
            matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
            MTX_MultVec43(&v, &g_scratch_mtx, &m_speed);
        }
    } else {
        m_state_timer = pitch;
    }
    approach_angle(&m_prev_angle.y, m_target_angle, 1, DEG(7.03125), DEG(7.03125));
    approach_angle(&m_prev_angle.x, pitch, 1, DEG(7.03125), DEG(7.03125));
    if (m_state_timer == 0)
        change_state(&s_shoot_state);
    return 1;
}

short daYurei_Mucho_c::enter_shoot()
{
    m_shot_count = 0;
    m_anm_model.set_anim((BCAFile*)g_yurei_mucho_attack_anim_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    m_state_timer = 0;
    return 1;
}

int daYurei_Mucho_c::update_shoot()
{
    FxVec3 player_pos, shot_speed, shot_vel, shot_pos, target;
    daPly_c* pl = closest_non_vanish_player();
    if (pl != 0) {
        *(Vec3Words*)(&player_pos) = *(Vec3Words*)(&pl->m_pos.x);
        target = player_pos;
        m_target_angle = vec3_horz_angle(&m_pos, &target);
        approach_angle(&m_prev_angle.y, m_target_angle, 1, DEG(7.03125), DEG(7.03125));

        if ((((u32)m_anm_model.curr_frame << 4) >> 16) >= YUREI_MUCHO_SHOT_FRAME && m_state_timer == 0
            && m_shot_count < YUREI_MUCHO_MAX_SHOTS) {
            void* spawned = dActor_c::spawn(ACTOR_PROPELLER_HEYHO_FIRE, 1, m_shot_pos, 0, m_area_id, -1);
            if (spawned != 0) {
                dActor_c* shot = (dActor_c*)spawned;
                play_bank3_sound_at_position(NCS_SE_SCT_MCH_SHOT, &m_cam_space_pos);
                shot_speed.x = 0;
                shot_speed.y = 0;
                shot_speed.z = FX32_CONST(30);
                shot_vel.x = 0;
                shot_vel.y = 0;
                shot_vel.z = 0;
                matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
                matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_angle.x);
                MTX_MultVec43(&shot_speed, &g_scratch_mtx, &shot_vel);
                shot->m_speed.x = shot_vel.x;
                shot->m_speed.y = shot_vel.y;
                shot->m_speed.z = shot_vel.z;
                m_shot_count += 1;
                m_state_timer = YUREI_MUCHO_SHOT_GAP_FRAMES;
            }
        }
    }

    if (m_anm_model.finished() != 0) {
        if (pl != 0) {
            FxVec3* dsrc = &pl->m_pos;
            shot_pos.x = dsrc->x;
            shot_pos.y = dsrc->y;
            shot_pos.z = dsrc->z;
            if (vec3_dist(&m_pos, &shot_pos) > FX32_CONST(1000)) {
                m_state_timer = 0;
                change_state(&s_yurei_mucho_idle_state);
            } else {
                m_state_timer = YUREI_MUCHO_CHASE_FRAMES;
                m_anm_model.set_anim((BCAFile*)g_yurei_mucho_wait_anim_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
                change_state(&s_yurei_mucho_chase_state);
            }
        } else {
            m_state_timer = 0;
            change_state(&s_yurei_mucho_idle_state);
        }
    }
    return 1;
}

int daYurei_Mucho_c::enter_bumped()
{
    m_speed.x = 0;
    m_speed.y = 0;
    m_speed.z = 0;
    m_speed.y = FX32_CONST(50);
    m_vert_accel = -FX32_CONST(5);
    m_state_timer = YUREI_MUCHO_BUMPED_FRAMES;
    m_flags = 0;
    return 1;
}

int daYurei_Mucho_c::update_bumped()
{
    approach_angle(&m_angle.x, -DEG(90), YUREI_MUCHO_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));
    approach_linear(m_angle.x, -DEG(90), DEG(2.8125));
    if (m_state_timer == 0)
        kill_with_coins();
    return 1;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

void daYurei_Mucho_c::handle_collision()
{
    Vector316 v;
    FxVec3 hv;
    daPly_c* p;
    int flags;
    unsigned int id;

    id = md_cc_ac_c.other_owner;
    if (id == 0)
        return;
    p = (daPly_c*)dActor_c::find_with_id(id);
    if (p == 0)
        return;
    flags = md_cc_ac_c.hit_flags;

    if (flags & DCC_FIRE) {
        m_death_state = ENEMY_DEATH_FIRE;
        kill_by_attack(p, 0);
        play_bank3_sound_at_position(NCS_SE_SCT_HNA_DOWN, &m_cam_space_pos);
        return;
    }
    if (flags & (DCC_DIVE | DCC_EGG)) {
        m_death_state = ENEMY_DEATH_PUNCH;
        kill_by_attack(p, 0);
        play_bank3_sound_at_position(NCS_SE_SCT_HNA_DOWN, &m_cam_space_pos);
        return;
    }
    if (flags & (DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_EXPLOSION)) {
        m_death_state = ENEMY_DEATH_KICK;
        kill_by_attack(p, 0);
        play_bank3_sound_at_position(NCS_SE_SCT_HNA_DOWN, &m_cam_space_pos);
        return;
    }
    if (bumped_underneath_by_player(*p) == 1) {
        play_bank3_sound_at_position(NCS_SE_SCT_HNA_DOWN, &m_cam_space_pos);
        change_state(&s_bumped_state);
        return;
    }
    if (flags & DCC_MEGA_CHARACTER) {
        v.x = -FX32_CONST(2);
        v.y = 0;
        v.z = 0;
        kill_by_invincible_char(v, *p, 0);
        play_bank3_sound_at_position(NCS_SE_SCT_HNA_DOWN, &m_cam_space_pos);
        return;
    }
    if (flags & DCC_PUNCH) {
        m_death_state = ENEMY_DEATH_PUNCH;
        kill_by_attack(p, 0);
        play_bank3_sound_at_position(NCS_SE_SCT_HNA_DOWN, &m_cam_space_pos);
        return;
    }
    if (flags & DCC_GROUND_POUND) {
        m_death_state = ENEMY_DEATH_STOMP;
        kill_by_attack(p, 0);
        play_bank3_sound_at_position(NCS_SE_SCT_HNA_DOWN, &m_cam_space_pos);
        return;
    }
    {
        if (!is_player_actor(p))
            return;
    }
    if (p->m_is_metal == 1 || p->is_on_shell() == 1) {
        kill_with_coins();
        return;
    }
    if (jumped_on_by_player(md_cc_ac_c, *p)) {
        p->bounce_off(FX32_CONST(40));
        m_death_state = ENEMY_DEATH_STOMP;
        kill_by_attack(p, 0);
        play_bank3_sound_at_position(NCS_SE_SCT_HNA_DOWN, &m_cam_space_pos);
        return;
    }
    hv.x = m_pos.x;
    hv.y = m_pos.y;
    hv.z = m_pos.z;
    p->hurt(hv, YUREI_MUCHO_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
}

void daYurei_Mucho_c::kill_with_coins()
{
    FxVec3 v;
    small_poof_dust();
    v.x = m_pos.x;
    v.y = m_pos.y;
    v.z = m_pos.z;
    spawn_coins(v, m_extra_coin_count + 1, FX32_CONST(10), 0);
    kill_and_track_in_death_table();
    play_bank3_sound_at_position(NCS_SE_SCT_HNA_DOWN, &m_cam_space_pos);
}

typedef int (daYurei_Mucho_c::*yurei_mucho_state_fn)();

daYurei_Mucho_c::MachineState s_yurei_mucho_idle_state
        = { &daYurei_Mucho_c::enter_idle, &daYurei_Mucho_c::update_idle };
daYurei_Mucho_c::MachineState s_yurei_mucho_chase_state
        = { &daYurei_Mucho_c::enter_chase, &daYurei_Mucho_c::update_chase };
daYurei_Mucho_c::MachineState s_shoot_state
        = { (yurei_mucho_state_fn)&daYurei_Mucho_c::enter_shoot, &daYurei_Mucho_c::update_shoot };
daYurei_Mucho_c::MachineState s_bumped_state = { &daYurei_Mucho_c::enter_bumped, &daYurei_Mucho_c::update_bumped };

SpawnInfo<daYurei_Mucho_c> g_profile_yurei_mucho = {
    da_yurei_mucho_c_class_init, 0x00ec, 0x005b, 0x10000003, 0x64000, 0xc8000, 0x01000000, 0x01000000
};
