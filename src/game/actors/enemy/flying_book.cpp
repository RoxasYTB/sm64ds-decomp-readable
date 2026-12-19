#include "game/actor/spawn_params.h"
#include "game/game_common.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "game/actors/enemy/flying_book.h"
#include "game/actors/enemy/flying_book_spawner.h"
#include "game/actors/object/mansion_trap_door.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/surface_attributes.h"
#include "engine/collision/hitbox.h"
#include "audio/sound_player.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"

#define MFLAG_YOSHI_MOUTH_B 0x40000

namespace cstd {
s16 atan2(s32, s32);
}

enum {
    kPlayerActorId = 0xbf,
    BOOK_SWITCH_ACTOR_ID = 0xd5,
    BLUE_COIN_ACTOR_ID = 0x122,
    SHOOT_BOOK_ACTOR_ID = 0x145,
    KILLER_BOOK_ACTOR_ID = 0x147
};

enum {
    SFX_SWITCH_PUSH = 0xb5,
    SFX_IMPACT = 0xc5,
    SFX_TAKE_OFF = 0x166
};

enum {
    HIT_NONE = 0,
    HIT_ATTACKED = 1,
    HIT_METAL_PLAYER = 2,
    HIT_TOUCHED_PLAYER = -1,
    HIT_STOMPED = -2
};

enum { FLIGHT_SPEED = 0x32000 };

#define BOOK_PARTNER_X_STEP 0x1f4
#define BOOK_PARTNER_X_HALF_STEP 0xfa
#define BOOK_VULN_FLAGS 0x26fe0
#define BOOK_VULN_FLAGS_KILLER 0x2efe0
#define BOOK_SWITCH_RETRACT_FRAMES 10
#define BOOK_TILT_FRAMES 3
#define BOOK_AIM_START 5
#define BOOK_AIM_ROLL_START 9
#define BOOK_AIM_END 19
#define BOOK_AIM_STEP 0x7d0
#define BOOK_RADIUS_SCALE 0x32
#define BOOK_HEIGHT_SCALE 0x64
#define BOOK_PITCH_STEP 0x200
#define BOOK_BLUE_COIN_PARAM 2
#define BOOK_SHADOW_SCALE 0x64
#define BOOK_SHADOW_ALPHA 0xf
#define BOOK_SPIT_OUT_FRAME 5
#define BOOK_GEN_INTERVAL 40

u8 s_book_push_order[4] = {0, 1, 3, 0};

extern "C" ModelFile g_book_model_file;
extern "C" ModelFile g_nom_book_model_file;
extern "C" AnimFile g_book_attack_animation_file;
extern "C" AnimFile g_book_attack_loop_animation_file;

#pragma defer_codegen off

daBook_c::~daBook_c() {}

daBookGen_c::~daBookGen_c() {}

void daBook_c::aim_at_player() {
    daPly_c *player = closest_player();
    if (!player)
        return;
    Vector3 *player_pos = &player->m_pos;
    Vector3 target;
    target.x = player_pos->x;
    target.y = player_pos->y;
    target.z = player_pos->z;
    Vector3 to_player;
    vec3_sub(&to_player, &target, &m_pos);
    m_aim_yaw = cstd::atan2(to_player.x, to_player.z);
    m_aim_pitch = cstd::atan2(to_player.y, vec3_horz_len(&to_player));
    m_aim_roll = DEG(90);
}

void daBook_c::spawn_shoot_book() {
    int bit = ((unsigned int)random_int_internal(&g_actor_rng.value) >> 16) & 1;
    if (m_touched_player == 0)
        return;
    {
        dActor_c *partner = dActor_c::find_with_id(m_linked_actor_id);
        if (partner == 0)
            return;
        {
            struct Vector3 pos;
            struct Vector316 rot;
            int *fp = &partner->m_pos.x;
            int mul = BOOK_PARTNER_X_STEP * bit;
            int x = fp[0];
            int dx = mul - BOOK_PARTNER_X_HALF_STEP;
            pos.x = x;
            {
                int y = fp[1];
                int nx = x + (dx << 12);
                pos.y = y;
                {
                    int z = fp[2];
                    int ny = y + FX32_CONST(65);
                    pos.z = z;
                    pos.x = nx;
                    pos.y = ny;
                }
            }
            pos.z = m_touched_player->m_pos.z;
            rot.y = (short)((bit << 15) + DEG(90));
            rot.x = 0;
            rot.z = 0;
            dActor_c::spawn(SHOOT_BOOK_ACTOR_ID, 0, pos, &rot, m_area_id, -1);
        }
    }
}

static inline int is_actor_id(dActor_c *actor, int id) {
    return actor->actorID == id;
}

int daBook_c::check_attacks() {
    int r = get_hit_type();
    if (r == HIT_ATTACKED) {
        die();
        return 1;
    }
    if (r == HIT_METAL_PLAYER) {
        Vector3 v;
        v.x = m_pos.x;
        v.y = m_pos.y;
        v.z = m_pos.z;
        m_touched_player->Hurt(v, 0, FX32_CONST(12), 1, 0, 1);
        die();
        return 1;
    }
    if (r == HIT_TOUCHED_PLAYER) {
        if (is_actor_id(this, KILLER_BOOK_ACTOR_ID)) {
            Vector3 v;
            v.x = m_pos.x;
            v.y = m_pos.y;
            v.z = m_pos.z;
            m_touched_player->Hurt(v, 2, FX32_CONST(12), 1, 0, 1);
        } else {
            Vector3 v;
            v.x = m_pos.x;
            v.y = m_pos.y;
            v.z = m_pos.z;
            m_touched_player->Hurt(v, 1, FX32_CONST(12), 1, 0, 1);
        }
        m_coin_type = ENEMY_COIN_NONE;
        die();
        return 1;
    }
    if (r != HIT_STOMPED)
        return 0;
    m_touched_player->Bounce(FX32_CONST(40));
    die();
    return 1;
}

int daBook_c::get_hit_type() {
    u32 id;
    daPly_c *found;
    int t;

    id = md_cc_ac_pos_c.other_owner;
    if (id == 0)
        return HIT_NONE;
    found = static_cast<daPly_c *>(dActor_c::find_with_id(id));
    if (found == 0)
        return HIT_NONE;

    t = (found->actorID == kPlayerActorId);
    if (t == 0)
        return HIT_NONE;

    if ((md_cc_ac_pos_c.hit_flags & DCC_YOSHI_TONGUE) != 0)
        return HIT_NONE;

    if (found->m_is_vanish != 0) {
        t = (actorID == SHOOT_BOOK_ACTOR_ID);
        if (t != 0)
            return HIT_NONE;
    }

    m_touched_player = found;

    if ((md_cc_ac_pos_c.hit_flags & BOOK_VULN_FLAGS) != 0)
        return HIT_ATTACKED;

    if (bumped_underneath_by_player(*found) != 0) {
        Vector3 *p = &found->m_speed;
        Vector3 v(p->x, 0, p->z);
        found->m_speed = v;
        m_touched_player = found;
        return HIT_ATTACKED;
    }

    if (jumped_on_by_player(md_cc_ac_pos_c, *found) != 0) {
        m_touched_player = found;
        return HIT_STOMPED;
    }

    if (found->m_is_metal != 0)
        return HIT_METAL_PLAYER;

    if (found->m_is_vanish != 0) {
        t = (actorID == KILLER_BOOK_ACTOR_ID);
        if (t != 0)
            return HIT_NONE;
    }
    return HIT_TOUCHED_PLAYER;
}

void daBook_c::update_switch_book() {
    daTrsTrap_c *partner;

    dActor_c::find_with_id(m_linked_actor_id);
    partner = (daTrsTrap_c *)dActor_c::find_with_id(m_linked_actor_id);
    if (partner == 0)
        return;

    switch (m_state) {
    case STATE_SWITCH_WAIT:
        if ((partner->m_book_flags & BOOKSHELF_FLAG_PLAYER_NEAR) == 0)
            return;
        m_state = STATE_SWITCH_RETRACT;
        m_state_timer = 0;
        return;
    case STATE_SWITCH_RETRACT: {
        if (m_state_timer != 0) {
            m_state_timer -= 1;
            return;
        }
        m_pos.z -= FX32_CONST(4);
        if (m_home_pos_z - m_pos.z < FX32_CONST(40))
            return;
        m_pos.z = m_home_pos_z - FX32_CONST(40);
        m_state = STATE_SWITCH_READY;
        md_cc_ac_pos_c.flags &= ~HIT_ATTACKED;
        return;
    }
    case STATE_SWITCH_READY: {
        if (get_hit_type() <= 0)
            return;
        m_state = STATE_SWITCH_PUSH;
        md_cc_ac_pos_c.flags |= HIT_ATTACKED;
        Sound::play_bank0(SFX_SWITCH_PUSH, m_cam_space_pos);
        return;
    }
    case STATE_SWITCH_PUSH: {
        m_pos.z += FX32_CONST(10);
        if (m_pos.z < m_home_pos_z)
            return;
        {
            int idx = param1;
            if ((partner->m_book_flags & BOOKSHELF_BOOKS_MASK) != s_book_push_order[idx])
                spawn_shoot_book();
        }
        m_touched_player = 0;
        partner->on_book_switch((1u << param1) & 0xff);
        m_pos.z = m_home_pos_z;
        m_state = STATE_SWITCH_DONE;
        return;
    }
    case STATE_SWITCH_DONE: {
        if ((partner->m_book_flags & (1 << param1)) == 0) {
            m_state = STATE_SWITCH_RETRACT;
            m_state_timer = BOOK_SWITCH_RETRACT_FRAMES;
            return;
        }
        if (partner->m_state == BOOKSHELF_STATE_SLIDE) {
            m_pos.x += FX32_CONST(5);
            if (m_pos.x < -FX32_CONST(1500))
                return;
            mark_for_destruction();
            return;
        }
        if (partner->m_state != BOOKSHELF_STATE_WAIT_CHIME_END)
            return;
        mark_for_destruction();
        return;
    }
    default:
        return;
    }
}

void daBook_c::state_yoshi_skid() {
    m_with_mesh_clsn.set_radius(FX32_CONST(100));
    if (m_spit_out_timer != 0) {
        m_spit_out_timer--;
        if (m_spit_out_timer != 0)
            md_cc_ac_pos_c.flags |= HIT_ATTACKED;
        else
            md_cc_ac_pos_c.flags &= ~HIT_ATTACKED;
    }
    approach_linear(m_speed.y, 0, FX32_CONST(0.5));
    approach_linear(m_horz_speed, 0, FX32_CONST(0.5));
    if (m_speed.y == 0 && m_horz_speed == 0) {
        m_with_mesh_clsn.set_radius(FX32_CONST(50));
        m_state = m_saved_state;
        if (m_state == STATE_FLY)
            m_state = STATE_WIND_UP;
    }
    update_pos(0);
}

void daBook_c::state_spawned() {
    m_coin_type = ENEMY_COIN_NONE;
    m_state_timer++;
    if (m_state_timer >= BOOK_TILT_FRAMES) {
        m_state = STATE_FLY;
        m_horz_speed = FLIGHT_SPEED;
        md_cc_ac_pos_c.flags &= ~HIT_ATTACKED;
        play_bank3_sound_at(SFX_TAKE_OFF, &m_cam_space_pos);
    }
    approach_linear(m_horz_speed, FLIGHT_SPEED, FX32_ONE);
    update_pos(0);
}

void daBook_c::state_fly() {
    if (m_uses_anm_model != 0) {
        m_anm_model.Advance();
    }
    VEC_Add(&m_pos, &m_speed, &m_pos);
    if (check_attacks() != 0)
        return;
    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
    if (m_with_mesh_clsn.is_on_ground() != 0) {
        m_coin_type = ENEMY_COIN_NONE;
        die();
        play_bank3_sound_at(SFX_IMPACT, &m_cam_space_pos);
        return;
    }
    if (m_with_mesh_clsn.is_on_wall() == 0)
        return;
    {
        Vector3 normal;
        dBgPi *w = m_with_mesh_clsn.get_wall_result();
        w->surface.copy_normal_to(normal);
        short angle = cstd::atan2(normal.x, normal.z);
        if (get_subtraction(m_prev_angle.y, angle) <= DEG(90))
            return;
    }
    m_coin_type = ENEMY_COIN_NONE;
    die();
    play_bank3_sound_at(SFX_IMPACT, &m_cam_space_pos);
}

void daBook_c::state_wind_up() {
    if (check_attacks())
        return;

    m_anm_model.Advance();

    {
        if (approach_linear(m_horz_speed, FX32_CONST(10), FX32_CONST(0.625)) == 0)
            return;
    }

    if (m_anm_model.Finished()) {
        m_anm_model.set_anim((BCAFile *)g_book_attack_loop_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
        m_state = STATE_FLY;
        m_horz_speed = 0;
        aim_at_player();

        m_prev_angle.x = -m_aim_pitch;
        m_angle.x = m_prev_angle.x;
        m_prev_angle.y = m_aim_yaw;
        m_angle.y = m_prev_angle.y;

        {
            s32 r = FX_MUL(FX_CosIdx((u16)m_angle.x >> 4), FLIGHT_SPEED);
            m_speed.x = FX_MUL(r, FX_SinIdx((u16)m_angle.y >> 4));
            m_speed.y = FX_MUL(FX_SinIdx((u16)m_angle.x >> 4), -FLIGHT_SPEED);
            m_speed.z = FX_MUL(r, FX_CosIdx((u16)m_angle.y >> 4));
        }
        return;
    }

    m_state_timer++;
    if (m_state_timer < BOOK_AIM_START)
        return;

    aim_at_player();
    approach_linear(m_angle.y, m_aim_yaw, BOOK_AIM_STEP);
    approach_linear(m_angle.x, -m_aim_pitch, BOOK_AIM_STEP);

    if (m_state_timer < BOOK_AIM_ROLL_START)
        return;

    approach_linear(m_angle.z, m_aim_roll, BOOK_AIM_STEP);

    if (m_state_timer < BOOK_AIM_END)
        return;

    approach_linear(m_uniform_scale, FX32_CONST(1.5), FX32_CONST(0.1));
    md_cc_ac_pos_c.radius = m_uniform_scale * BOOK_RADIUS_SCALE;
    md_cc_ac_pos_c.height = m_uniform_scale * BOOK_HEIGHT_SCALE;
    m_clsn_offset.y = m_uniform_scale * -BOOK_RADIUS_SCALE;
    {
        s32 v = m_uniform_scale;
        m_scale.x = v;
        m_scale.y = v;
        m_scale.z = v;
    }
}

void daBook_c::state_tilt_back() {
    int r = check_attacks();
    if (r)
        return;
    if (approach_linear(m_angle.x, DEG(-45), BOOK_PITCH_STEP)) {
        int s;
        m_horz_speed = 0;
        s = m_anm_model.set_file((BMDFile *)g_book_model_file.file_ptr, 1, -1);
        if (s == 0)
            return;
        m_state = STATE_WIND_UP;
        m_anm_model.set_anim((BCAFile *)g_book_attack_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        m_uses_anm_model = 1;
        m_state_timer = 0;
        m_pos.y += FX32_CONST(50);
        m_clsn_offset.y = -FX32_CONST(25);
    }
    update_pos(0);
}

void daBook_c::state_wait() {
    Vector3 v;
    daPly_c *p = closest_player();
    {
        int *s = &p->m_pos.x;
        v.x = s[0];
        v.y = s[1];
        v.z = s[2];
    }
    if (vec3_dist(&m_pos, &v) >= FX32_CONST(400))
        return;
    {
        short ang = vec3_horz_angle(&m_pos, &v);
        if (get_subtraction(m_prev_angle.y, ang) >= DEG(67.5))
            return;
    }
    m_state = STATE_TILT_BACK;
    m_horz_speed = FX32_CONST(5);
    m_state_timer = 0;
    {
        u32 *p234 = &md_cc_ac_pos_c.flags;
        *p234 = *p234 & ~1;
    }
    play_bank3_sound_at(SFX_TAKE_OFF, &m_cam_space_pos);
}

void daBook_c::update_flying_book() {
    switch (m_state) {
    case STATE_WAIT:
        state_wait();
        break;
    case STATE_TILT_BACK:
        state_tilt_back();
        break;
    case STATE_WIND_UP:
        state_wind_up();
        break;
    case STATE_FLY:
        state_fly();
        break;
    case STATE_SPAWNED:
        state_spawned();
        break;
    case STATE_YOSHI_SKID:
        state_yoshi_skid();
        break;
    }
}

void daBook_c::die() {
    if (m_coin_type) {
        int param = m_area_id;
        dActor_c::spawn(BLUE_COIN_ACTOR_ID, BOOK_BLUE_COIN_PARAM, m_pos, 0, param, -1);
    }
    poof_dust();
    mark_for_destruction();
}

void daBook_c::update_model_matrix() {
    Matrix4x3 *m = (m_uses_anm_model != 0) ? &m_anm_model.mat4x3 : &m_model.mat4x3;
    matrix4_x3_from_rotation_zxy_ext(m, m_angle.x, m_angle.y, m_angle.z);
    m->t.x = m_pos.x >> 3;
    m->t.y = m_pos.y >> 3;
    m->t.z = m_pos.z >> 3;
    if (!is_actor_id(this, KILLER_BOOK_ACTOR_ID))
        return;
    m_shadow_mat.t.x = m_pos.x >> 3;
    m_shadow_mat.t.y = m_home_pos_y >> 3;
    m_shadow_mat.t.z = m_pos.z >> 3;
    drop_shadow_rad_height(m_shadow_model, m_shadow_mat, m_scale.x * BOOK_SHADOW_SCALE, FX32_CONST(300), BOOK_SHADOW_ALPHA);
}

int daBook_c::cleanup_resources() {
    g_book_model_file.Release();
    g_nom_book_model_file.Release();
    g_book_attack_animation_file.Release();
    g_book_attack_loop_animation_file.Release();
    unload_blue_coin_model();
    return 1;
}

int daBookGen_c::cleanup_resources() {
    g_book_model_file.Release();
    g_nom_book_model_file.Release();
    unload_blue_coin_model();
    return 1;
}

int daBook_c::Render() {
    bool is_hidden = m_flags & MFLAG_YOSHI_MOUTH_B;
    if (is_hidden != 0)
        return 1;

    if (m_uses_anm_model != 0)
        m_anm_model.Render(&m_scale);
    else
        m_model.Render(&m_scale);

    return 1;
}

int daBook_c::Behavior() {
    make_vanish_luigi_work_by_ptr(&md_cc_ac_pos_c);
    if (update_yoshi_eat(m_with_mesh_clsn) != 0) {
        if (m_eaten_by_yoshi != 0 && m_spit_out_timer == BOOK_SPIT_OUT_FRAME) {
            m_saved_state = m_state;
            m_state = STATE_YOSHI_SKID;
            m_eaten_by_yoshi = 0;
            m_speed.y = 0;
            m_horz_speed = FX32_CONST(8);
        }
        update_model_matrix();
        return 1;
    }
    switch (m_kind) {
    case KIND_FLYING_BOOK:
        update_flying_book();
        break;
    case KIND_SWITCH_BOOK:
        update_switch_book();
        break;
    }
    update_model_matrix();
    md_cc_ac_pos_c.clear();
    md_cc_ac_pos_c.set_pos_relative_to_actor(m_clsn_offset);
    md_cc_ac_pos_c.Update();
    return 1;
}

int daBookGen_c::Behavior() {
    if (m_spawn_timer > BOOK_GEN_INTERVAL) {
        daPly_c *player = closest_player();
        if (player != 0) {
            Vector3 target;
            Vector3 *ps = &player->m_pos;
            target = *ps;

            if (vec3_horz_dist(&m_pos, &target) < FX32_CONST(600)) {
                short angle = vec3_horz_angle(&m_pos, &target);
                if (get_subtraction(m_angle.y, angle) < DEG(45)) {
                    signed char sc = m_area_id;
                    dActor_c::spawn(SHOOT_BOOK_ACTOR_ID, 0, m_pos, &m_prev_angle, sc, -1);
                    m_spawn_timer = 0;
                }
            }
        }
    } else {
        m_spawn_timer++;
    }
    return 1;
}

int daBook_c::init_resources() {
    dExtSimpleModel_c::load_file(g_book_model_file);
    dExtSimpleModel_c::load_file(g_nom_book_model_file);
    dExtFrameCtrl_c::load_file(g_book_attack_animation_file);
    dExtFrameCtrl_c::load_file(g_book_attack_loop_animation_file);
    load_blue_coin_model();

    if (m_shadow_model.init_cylinder() == 0)
        return 0;

    m_with_mesh_clsn.Init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);

    m_clsn_offset.x = 0;
    m_clsn_offset.y = 0;
    m_clsn_offset.z = 0;
    md_cc_ac_pos_c.Init(this, m_clsn_offset, FX32_CONST(25), FX32_CONST(50), HIT_ATTACKED | DCC_ENEMY, 0);

    m_linked_actor_id = 0;
    m_touched_player = 0;
    m_scale.x = FX32_CONST(0.5);
    m_scale.y = FX32_CONST(0.5);
    m_scale.z = FX32_CONST(0.5);
    m_home_pos_x = m_pos.x;
    m_home_pos_y = m_pos.y;
    m_home_pos_z = m_pos.z;

    if (m_model.set_file((BMDFile *)g_nom_book_model_file.file_ptr, 1, -1) == 0)
        return 0;

    m_shadow_mat = IDENTITY_MATRIX4X3;
    m_uses_anm_model = 0;
    m_angle.y += DEG(180);
    m_uniform_scale = FX32_CONST(0.5);

    if (is_actor_id(this, SHOOT_BOOK_ACTOR_ID)) {
        m_kind = KIND_FLYING_BOOK;
        m_state = STATE_SPAWNED;
        m_coin_type = ENEMY_COIN_NONE;
        md_cc_ac_pos_c.vuln_flags |= BOOK_VULN_FLAGS;
    } else if (is_actor_id(this, KILLER_BOOK_ACTOR_ID)) {
        m_kind = KIND_FLYING_BOOK;
        m_state = STATE_WAIT;
        m_coin_type = ENEMY_COIN_BLUE;
        md_cc_ac_pos_c.vuln_flags |= BOOK_VULN_FLAGS_KILLER;
    } else if (is_actor_id(this, BOOK_SWITCH_ACTOR_ID)) {
        m_kind = KIND_SWITCH_BOOK;
        m_state = STATE_SWITCH_WAIT;
        m_coin_type = ENEMY_COIN_NONE;
        md_cc_ac_pos_c.flags |= DCC_CHAR_PROJECTILE;
        md_cc_ac_pos_c.vuln_flags |= DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK;
        m_scale.x = FX32_ONE;
        m_scale.y = FX32_CONST(0.5);
        m_scale.z = FX32_CONST(0.5);
    } else {
        return 0;
    }
    return 1;
}

int daBookGen_c::init_resources() {
    m_spawn_timer = 0;
    dExtSimpleModel_c::load_file(g_book_model_file);
    dExtSimpleModel_c::load_file(g_nom_book_model_file);
    load_blue_coin_model();
    return 1;
}

s32 daBook_c::on_aimed_at_with_egg() {
    if (is_actor_id(this, KILLER_BOOK_ACTOR_ID))
        return 0;
    return FX32_CONST(25);
}

s32 daBook_c::on_yoshi_try_eat() {
    return is_actor_id(this, KILLER_BOOK_ACTOR_ID) ? YOSHI_EAT_HURTS : YOSHI_EAT_NONE;
}

daBook_c *da_book_c_class_init_book_switch() {
    return new daBook_c;
}

daBookGen_c *da_book_gen_c_class_init() {
    return new daBookGen_c;
}

daBook_c *da_book_c_class_init_killer_book() {
    return new daBook_c;
}

daBook_c *da_book_c_class_init_shoot_book() {
    return new daBook_c;
}

enum DaBookCAssetId {
    ASSET_BOOK_BMD = 0x02c8,
    ASSET_BOOK_ATTACK_BCA = 0x02c9,
    ASSET_BOOK_ATTACK_LOOP_BCA = 0x02ca,
    ASSET_NOM_BOOK_BMD = 0x02cb
};

ModelFile g_book_model_file(ASSET_BOOK_BMD);
ModelFile g_nom_book_model_file(ASSET_NOM_BOOK_BMD);
AnimFile g_book_attack_animation_file(ASSET_BOOK_ATTACK_BCA);
AnimFile g_book_attack_loop_animation_file(ASSET_BOOK_ATTACK_LOOP_BCA);

extern "C" SpawnInfo<daBook_c> g_profile_killer_book = {da_book_c_class_init_killer_book,
                                                        327,
                                                        328,
                                                        0x10000002,
                                                        0x00064000,
                                                        0x00064000,
                                                        0x01000000,
                                                        0x01000000};

extern "C" SpawnInfo<daBookGen_c> g_profile_book_generator = {
    da_book_gen_c_class_init, 328, 329, 0x00000001, 0x00064000, 0x00064000, 0x01000000, 0x01000000};

extern "C" SpawnInfo<daBook_c> g_profile_book_switch = {da_book_c_class_init_book_switch,
                                                        213,
                                                        54,
                                                        0x00000002,
                                                        0x00064000,
                                                        0x00064000,
                                                        0x01000000,
                                                        0x01000000};

extern "C" SpawnInfo<daBook_c> g_profile_shoot_book = {da_book_c_class_init_shoot_book,
                                                       325,
                                                       327,
                                                       0x00000002,
                                                       0x00064000,
                                                       0x00064000,
                                                       0x01000000,
                                                       0x01000000};
