enum DaSanboCAssetId {
    ASSET_SANBO_BODY_BMD = 0x041a,
    ASSET_SANBO_HEAD_BMD = 0x041b
};

#include "game/game_common.h"
#include "audio/sound_ids.h"
#include "engine/math/calc.h"
#include "game/actors/enemy/pokey.h"
#include "engine/collision/surface_hit.h"
#include "base_types.h"
#include "engine/file/shared_file_ref.h"
#include "game/actor/spawn_params.h"
#include "game/game_decls.h"
#include "game/player/player_actor.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"

#define SANBO_HURT_DAMAGE 2

#define SANBO_ENTER_MEGA_KILL_TIMER_FRAMES 45

#define SANBO_POS_SHIFT 3

#define SANBO_VULN_FLAGS (DCC_MEGA_CHARACTER | DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_YOSHI_TONGUE | DCC_FIRE | 0x20800)
#define SANBO_HIT_MASK (DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | 0x20800)

#define SANBO_SHADOW_ALPHA 15
#define SANBO_COIN_KIND_BLUE 2
#define SANBO_COIN_SPAWN_BEHAVIOR 2
#define SANBO_SEGMENT_PHASE 0x13000
#define SANBO_SEGMENT_RADIUS 0xe000
#define SANBO_SPROUT_DELAY_FRAMES 90
#define SANBO_GROW_STEP 0x12c
#define SANBO_SWAY_STEP 0x500
#define SANBO_SPROUT_BELOW_INDEX 4
#define SANBO_LAST_INSTANT_INDEX 3
#define SANBO_PARTICLE_SCALE_FULL 0x7fff
#define SANBO_WANDER_RANDOM_MASK 0x7fff
#define SANBO_TURN_RATE 0x320

#define STATE_STACKED 0
#define STATE_LEADER 1
#define STATE_KNOCKBACK 2
#define STATE_IN_MOUTH 3
#define STATE_STACKED_GROWING 4
#define STATE_MEGA_KILL 5

#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191
#define ACTOR_BLUE_COIN 290
#define ACTOR_ONIMASU 309

enum { SANBO_HEAD = 0xf0, SANBO_BODY = 0xf1 };

extern "C" {
}

extern ModelFile g_sanbo_head_model_file;
extern ModelFile g_sanbo_body_model_file;
extern daSanbo_c::StateFunc s_sanbo_states[];

daSanbo_c *da_sanbo_c_class_init_sanbo(void) {
    return new daSanbo_c();
}

daSanbo_c *da_sanbo_c_class_init_sanbo_body(void) {
    return new daSanbo_c();
}

static inline int is_actor_id(dActor_c *actor, int id) {
    return actor->actorID == id;
}

void daSanbo_c::on_turn_into_egg(daPly_c &player) {
    if (is_actor_id(this, SANBO_HEAD))
        give_player_coins(player, 1, SANBO_COIN_KIND_BLUE);
    mark_for_destruction();
}

int daSanbo_c::init_resources()
{
    int t;

    t = (actorID == SANBO_HEAD);
    if (t != false) {
        BMDFile *m = dExtSimpleModel_c::load_file(g_sanbo_head_model_file);
        m_model.set_file(m, 1, 1);
        dExtSimpleModel_c::load_file(g_sanbo_body_model_file);
        load_blue_coin_model();
        m_instant_sprout = 1;
    } else {
        t = (actorID == SANBO_BODY);
        if (t != false) {
            BMDFile *m = dExtSimpleModel_c::load_file(g_sanbo_body_model_file);
            if (m_model.set_file(m, 1, 1) == 0)
                return 0;
        }
    }

    if (m_shadow_model.init_cylinder() == 0)
        return 0;

    md_cc_ac_c.Init(this, FX32_CONST(60), FX32_CONST(120), DCC_CHAR_PROJECTILE | DCC_ENEMY, SANBO_VULN_FLAGS);
    m_with_mesh_clsn.Init(this, FX32_CONST(60), FX32_CONST(60), 0, 0);

    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_horz_speed = FX32_CONST(3);

    t = (actorID == SANBO_HEAD);
    if (t != false) {
        m_root_pos = m_pos;
        m_scale.x = FX32_ONE;
        m_scale.y = FX32_ONE;
        m_scale.z = FX32_ONE;
        m_prev_segment = 0;
        m_next_segment = 0;
    } else {
        t = (actorID == SANBO_BODY);
        if (t != false) {
            m_scale.x = 0;
            m_scale.y = 0;
            m_scale.z = 0;
            m_prev_segment = (daSanbo_c *)dActor_c::find_with_id(param1);
            m_next_segment = 0;
            m_root_pos = m_prev_segment->m_root_pos;
        }
    }

    change_state(STATE_LEADER);
    m_matrix = IDENTITY_MATRIX4X3;
    update_model_and_shadow();
    return 1;
}

int daSanbo_c::Behavior()
{
    int s = m_state;
    if (s != STATE_KNOCKBACK && s != STATE_MEGA_KILL) {
        if (is_too_far_away_from_player(FX32_CONST(1500)))
            return 1;
    }
    call_state_update();
    make_vanish_luigi_work(md_cc_ac_c);
    update_model_and_shadow();
    return 1;
}

static inline int is_in_yoshi_mouth(dActor_c *actor) {
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
}

int daSanbo_c::Render()
{
    if (is_in_yoshi_mouth(this))
        return 1;
    m_model.Render(&m_scale);
    return 1;
}

void daSanbo_c::on_pending_destroy()
{
    int is_body = actorID;
    is_body = (is_body == SANBO_BODY);
    if (is_body) return;
    daSanbo_c *p = m_next_segment;
    if (!p) return;
    do {
        p->poof_and_destroy();
        p = p->m_next_segment;
    } while (p);
}

int daSanbo_c::cleanup_resources() {
    if (is_actor_id(this, SANBO_HEAD)) {
        unload_blue_coin_model();
        g_sanbo_head_model_file.Release();
        g_sanbo_body_model_file.Release();
    } else {
        if (is_actor_id(this, SANBO_BODY)) {
            g_sanbo_body_model_file.Release();
        }
    }
    return 1;
}

void daSanbo_c::change_state(int a) {
    m_state_functions = s_sanbo_states + (a << 1);
    call_state_enter();
}

void daSanbo_c::call_state_enter() {
    daSanbo_c::StateFunc *p = m_state_functions;
    (this->**p)();
}

void daSanbo_c::call_state_update() {
    daSanbo_c::StateFunc *p = m_state_functions + 1;
    (this->**p)();
}

int daSanbo_c::enter_stacked() {
    m_state = STATE_STACKED;
    return 1;
}

namespace Sound { void play_bank0(unsigned int id, const Vector3 &pos); }

extern "C" {
}

int daSanbo_c::update_stacked_body() {
    daSanbo_c *next = m_next_segment;

    if (!next) {
        change_state(STATE_LEADER);
    } else {
        int vy;
        int clamped;

        m_pos.x = next->m_pos.x;
        m_pos.z = m_next_segment->m_pos.z;

        vy = m_speed.y - FX32_CONST(2);
        clamped = m_terminal_velocity;
        if (vy >= clamped)
            clamped = vy;
        m_speed.y = clamped;
        m_pos.y += m_speed.y;

        if (m_pos.y < m_next_segment->m_pos.y + FX32_CONST(110)) {
            m_pos.y = m_next_segment->m_pos.y + FX32_CONST(110);
            m_speed.y = 0;
        }

        m_angle.y = m_next_segment->m_angle.y;
        m_seg_ang_y = m_next_segment->m_seg_ang_y + SANBO_SEGMENT_PHASE;
        m_offset.x = FX_MUL(FX_SinIdx((u16)m_seg_ang_y >> 4), SANBO_SEGMENT_RADIUS);
        m_offset.y = 0;
        m_offset.z = FX_MUL(FX_CosIdx((u16)m_seg_ang_y >> 4), SANBO_SEGMENT_RADIUS);
    }
    handle_attacks();
    md_cc_ac_c.clear();
    md_cc_ac_c.dCc_c::Update();
    return 1;
}

int daSanbo_c::enter_leader() {
    daSanbo_c *head = get_head();
    u8 timer = head->m_instant_sprout;

    if (timer != 0)
        timer = 0;
    else
        timer = SANBO_SPROUT_DELAY_FRAMES;
    m_timer = timer;
    timer = m_timer;
    if (timer == 0) {
        m_scale.x = FX32_ONE;
        m_scale.y = FX32_ONE;
        m_scale.z = FX32_ONE;
    }
    m_state = STATE_LEADER;
    return 1;
}

int daSanbo_c::update_leader() {
    int scale = m_scale.x;
    int copied;

    approach_linear(scale, FX32_ONE, SANBO_GROW_STEP);
    copied = scale;
    m_scale.x = copied;
    m_scale.y = copied;
    m_scale.z = copied;
    m_seg_ang_y = (m_seg_ang_y + SANBO_SWAY_STEP);
    m_offset.x = 0;
    m_offset.y = 0;
    m_offset.z = 0;
    update_wander_yaw();
    if (get_segment_index() < SANBO_SPROUT_BELOW_INDEX) {
        if (dec_if_above0_byte(&m_timer) == 0) {
            dActor_c *spawned = dActor_c::spawn(SANBO_BODY, unique_id, m_pos, &m_angle, m_area_id, -1);
            if (spawned != 0) {
                m_next_segment = (daSanbo_c *)spawned;
                change_state(STATE_STACKED_GROWING);
                if (get_segment_index() >= SANBO_LAST_INSTANT_INDEX)
                    get_head()->m_instant_sprout = 0;
            }
        }
    }
    update_pos(&md_cc_ac_c);
    update_floor_and_walls(&m_with_mesh_clsn);
    handle_attacks();
    md_cc_ac_c.clear();
    md_cc_ac_c.dCc_c::Update();
    if (m_with_mesh_clsn.is_on_ground() != 0) {
        Particle::running_sliding_dust_at(m_pos.x, m_pos.y, m_pos.z);
    }
    return 1;
}

int daSanbo_c::enter_knockback() {
    if (is_actor_id(this, SANBO_HEAD)) {
        dActor_c::spawn(ACTOR_BLUE_COIN, SANBO_COIN_SPAWN_BEHAVIOR, m_pos, (Vector316 *)0, m_area_id, -1);
    }
    unlink_segment();
    m_prev_angle.y = vec3_horz_angle(&m_hit_actor->m_pos, &m_pos);
    m_speed.y = FX32_CONST(20);
    if (m_hit_actor->param1 == PLAYER_CHAR_WARIO)
        m_horz_speed = FX32_CONST(40);
    else
        m_horz_speed = FX32_CONST(20);
    m_state = STATE_KNOCKBACK;
    return 1;
}

int daSanbo_c::update_knockback() {
    struct Vector3 pos;
    Particle::System *p0;
    Particle::System *p1;
    int x;
    int y;
    int z;

    update_pos(&md_cc_ac_c);
    if (m_particle0 != 0 && m_particle1 != 0) {
        x = m_pos.x;
        z = m_pos.z;
        y = m_pos.y + FX32_CONST(60);
        pos.x = x;
        pos.y = y;
        pos.z = z;
        m_particle0 = Particle::System::New(m_particle0, PTCL_DEATH_A, pos.x, pos.y, pos.z, 0, 0);
        m_particle1 =
            Particle::System::new_clean_particle(m_particle1, PTCL_DEATH_B, pos.x, pos.y, pos.z, 0);
        p0 = Particle::System::from_unique_id(m_particle0);
        p1 = Particle::System::from_unique_id(m_particle1);
        if (p0)
            p0->callbackScale = SANBO_PARTICLE_SCALE_FULL;
        if (p1)
            p1->callbackScale = SANBO_PARTICLE_SCALE_FULL;
    }
    m_with_mesh_clsn.update_discrete_no_lava2_veneer();
    if (m_with_mesh_clsn.just_hit_ground() != 0)
        poof_and_destroy();
    return 1;
}

int daSanbo_c::enter_in_mouth() {
    unlink_segment();
    m_horz_speed = 0;
    m_state = STATE_IN_MOUTH;
    return 1;
}

static inline int is_being_eaten(dActor_c *actor) {
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_A) != 0;
}

int daSanbo_c::update_in_mouth() {
    if (!is_being_eaten(this) && !is_in_yoshi_mouth(this))
        poof_and_destroy();
    return 1;
}

int daSanbo_c::enter_stacked_growing() {
    m_state = STATE_STACKED_GROWING;
    return 1;
}

int daSanbo_c::update_stacked_on_growing_body() {
    daSanbo_c *next = m_next_segment;

    if (!next) {
        change_state(STATE_LEADER);
    } else {
        int full_height = FX32_CONST(110);
        int scale = next->m_scale.x;
        int raised = FX_MUL(scale, full_height);

        m_pos.x = next->m_pos.x;
        m_pos.y = raised + m_next_segment->m_pos.y;
        m_pos.z = m_next_segment->m_pos.z;
        m_angle.y = m_next_segment->m_angle.y;
        m_seg_ang_y = m_next_segment->m_seg_ang_y + SANBO_SEGMENT_PHASE;
        m_offset.x = FX_MUL(FX_SinIdx((u16)m_seg_ang_y >> 4), SANBO_SEGMENT_RADIUS);
        m_offset.y = 0;
        m_offset.z = FX_MUL(FX_CosIdx((u16)m_seg_ang_y >> 4), SANBO_SEGMENT_RADIUS);
        if (raised == full_height)
            change_state(STATE_STACKED);
    }
    handle_attacks();
    md_cc_ac_c.clear();
    md_cc_ac_c.dCc_c::Update();
    return 1;
}

int daSanbo_c::enter_mega_kill() {
    int rnd;

    if (is_actor_id(this, SANBO_HEAD)) {
        dActor_c::spawn(ACTOR_BLUE_COIN, SANBO_COIN_SPAWN_BEHAVIOR, m_pos, 0, m_area_id, -1);
    }
    Sound::play_bank0(NCS_SE_PT_HIT_S, m_cam_space_pos);
    unlink_segment();
    m_prev_angle.y = vec3_horz_angle(&m_hit_actor->m_pos, &m_pos);
    rnd = random_int_internal(&g_actor_rng.value);
    m_prev_angle.y = (m_prev_angle.y + ((rnd & SANBO_WANDER_RANDOM_MASK) - DEG(90)));
    m_angle.y = (m_prev_angle.y + DEG(180));
    m_speed.y = FX32_CONST(40);
    m_horz_speed = FX32_CONST(10);
    m_timer = SANBO_ENTER_MEGA_KILL_TIMER_FRAMES;
    Particle::System::new_simple(PTCL_KNOCK_AWAY_A, m_pos.x, m_pos.y + on_aimed_at_with_egg(), m_pos.z);
    Particle::System::new_simple(PTCL_KNOCK_AWAY_B, m_pos.x, m_pos.y + on_aimed_at_with_egg(), m_pos.z);
    m_state = STATE_MEGA_KILL;
    return 1;
}

int daSanbo_c::update_mega_kill() {
    if (is_actor_id(this, SANBO_HEAD))
        m_angle.x = (m_angle.x - DEG(22.5));
    update_pos(&md_cc_ac_c);
    m_with_mesh_clsn.update_discrete_no_lava2_veneer();
    if (m_with_mesh_clsn.just_hit_ground() || !dec_if_above0_byte(&m_timer))
        poof_and_destroy();
    return 1;
}

void daSanbo_c::update_model_and_shadow() {
    struct Vector3 cam;
    int head;

    if (m_state == STATE_MEGA_KILL) {
        head = (actorID == SANBO_HEAD);
        if (head) {
            int y;

            vec3_asr(&cam, &m_pos, SANBO_POS_SHIFT);
            matrix4_x3_from_translation(&g_scratch_mtx, cam.x, cam.y, cam.z);

            y = on_aimed_at_with_egg() >> 3;
            matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, y, 0);
            matrix4_x3_apply_in_place_to_rotation_zxy_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);

            y = (-on_aimed_at_with_egg()) >> 3;
            matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, y, 0);
            m_model.mat4x3 = g_scratch_mtx;

            m_matrix.t.x = m_pos.x >> 3;
            m_matrix.t.y = m_pos.y >> 3;
            m_matrix.t.z = m_pos.z >> 3;

            drop_shadow_rad_height(m_shadow_model, m_matrix, FX32_CONST(160), FX32_CONST(700), SANBO_SHADOW_ALPHA);
            return;
        }
    }

    matrix4_x3_from_rotation_y(&m_model.mat4x3, m_angle.y);
    m_model.mat4x3.t.x = (m_pos.x + m_offset.x) >> 3;
    m_model.mat4x3.t.y = (m_pos.y + FX32_CONST(60)) >> 3;
    m_model.mat4x3.t.z = (m_pos.z + m_offset.z) >> 3;

    if (m_next_segment == 0 || m_state == STATE_KNOCKBACK || m_state == STATE_MEGA_KILL) {
        drop_shadow_rad_height(m_shadow_model, m_model.mat4x3, FX32_CONST(130), FX32_CONST(700), SANBO_SHADOW_ALPHA);
    }
}

void daSanbo_c::update_floor_and_walls(dBgCh_Actr *clsn) {
    Vector3 n0;
    Vector3 n1;

    clsn->update_discrete_no_lava2_veneer();
    if (clsn->is_on_ground()) {
        clsn->get_floor_result()->surface.copy_normal_to(n0);
        if (n0.y != 0) {
            int x = FX_MUL(n0.x, m_speed.x);
            int z = FX_MUL(n0.z, m_speed.z);
            int dot = x + z;
            int slope = FX_Div(dot, n0.y);
            m_speed.y = -(slope + FX32_CONST(8));
        }
    }
    if (clsn->is_on_wall()) {
        clsn->get_wall_result()->surface.copy_normal_to(n1);
    }
}

#include "game/actor/actor_decls.h"
#include "game/player/player_decls.h"
static inline int is_player_actor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

void daSanbo_c::handle_attacks() {
    unsigned int hit_id;
    dActor_c *other;
    int radius;
    int angle;
    int index;
    s16 sine;
    int dist;
    s16 cosine;
    int dist2;
    unsigned int flags;
    int state;
    daSanbo_c *prev;
    struct Vector3 pos;
    Vector3 vv1;
    Vector3 vv2;
    Vector3 vv3;
    Vector3 vv4;
    Vector3 vv5;
    int x;
    int y;
    int z;

    if (find_egg(md_cc_ac_c) != 0 ||
        find_explosion_actor(md_cc_ac_c) != 0) {
        Sound::play_bank0(NCS_SE_PT_HIT_S, m_cam_space_pos);
        unlink_segment();
        {
            if (is_actor_id(this, SANBO_HEAD))
                dActor_c::spawn(ACTOR_BLUE_COIN, SANBO_COIN_SPAWN_BEHAVIOR, m_pos, 0, m_area_id, -1);
        }
        poof_and_destroy();
        return;
    }

    hit_id = md_cc_ac_c.other_owner;
    if (hit_id == 0)
        return;

    other = dActor_c::find_with_id(hit_id);
    if (other == 0)
        return;

    if (m_state == STATE_LEADER) {
        if (is_actor_id(other, ACTOR_ONIMASU)) {
            radius = md_cc_ac_c.radius;
            if (vec3_horz_dist(&m_pos, &other->m_pos) < radius + FX32_CONST(425)) {
                angle = vec3_horz_angle(&other->m_pos, &m_pos);
                index = (unsigned short)angle >> 4;
                sine = FX_SinIdx(index);
                dist = md_cc_ac_c.radius + FX32_CONST(425);
                m_pos.x = other->m_pos.x + FX_MUL(dist, sine);
                cosine = FX_CosIdx(index);
                dist2 = md_cc_ac_c.radius + FX32_CONST(425);
                m_pos.z = other->m_pos.z + FX_MUL(dist2, cosine);
            }
        }
    }

    {
        if (!is_player_actor(other))
            return;
    }

    flags = md_cc_ac_c.hit_flags;
    if (!(flags & DCC_YOSHI_TONGUE)) {
        daPly_c *player = (daPly_c *)other;

        if (flags & DCC_FIRE) {
            x = m_pos.x;
            z = m_pos.z;
            y = m_pos.y + FX32_CONST(60);
            pos.x = x;
            pos.y = y;
            pos.z = z;
            m_particle0 = Particle::System::New(m_particle0, PTCL_DEATH_A, pos.x, pos.y, pos.z, 0, 0);
            m_particle1 =
                Particle::System::new_clean_particle(m_particle1, PTCL_DEATH_B, pos.x, pos.y, pos.z, 0);
            Sound::play_bank0(NCS_SE_PT_HIT_S, m_cam_space_pos);
            m_hit_actor = player;
            change_state(STATE_KNOCKBACK);
        } else if ((flags & SANBO_HIT_MASK) || player->is_on_shell() != 0 ||
                   player->m_is_metal != 0) {
            Sound::play_bank0(NCS_SE_PT_HIT_S, m_cam_space_pos);
            m_hit_actor = player;
            change_state(STATE_KNOCKBACK);
        } else if (md_cc_ac_c.hit_flags & DCC_MEGA_CHARACTER) {
            m_hit_actor = player;
            player->inc_mega_kill_count();
            change_state(STATE_MEGA_KILL);
        } else {
            state = m_state;
            if (state == 0) {
                prev = m_prev_segment;
                if (prev == 0) {
                    if (m_speed.y == 0) {
                        vv1.x = m_pos.x;
                        vv1.y = m_pos.y;
                        vv1.z = m_pos.z;
                        player->Hurt(vv1, SANBO_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
                    }
                } else if (m_speed.y == 0 && prev->m_speed.y == 0) {
                    vv2.x = m_pos.x;
                    vv2.y = m_pos.y;
                    vv2.z = m_pos.z;
                    player->Hurt(vv2, SANBO_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
                }
            } else if (state == 1) {
                if (m_prev_segment == 0) {
                    if (m_with_mesh_clsn.is_on_ground() != 0) {
                        vv3.x = m_pos.x;
                        vv3.y = m_pos.y;
                        vv3.z = m_pos.z;
                        player->Hurt(vv3, SANBO_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
                    }
                } else if (m_with_mesh_clsn.is_on_ground() != 0 && m_prev_segment->m_speed.y == 0) {
                    vv4.x = m_pos.x;
                    vv4.y = m_pos.y;
                    vv4.z = m_pos.z;
                    player->Hurt(vv4, SANBO_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
                }
            } else {
                vv5.x = m_pos.x;
                vv5.y = m_pos.y;
                vv5.z = m_pos.z;
                player->Hurt(vv5, SANBO_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
            }
        }
    }

    {
        int in_mouth = (m_flags & MFLAG_YOSHI_MOUTH_A) != 0;
        if (in_mouth)
            change_state(STATE_IN_MOUTH);
    }
}

void daSanbo_c::update_wander_yaw() {
    daPly_c *player = closest_non_vanish_player();
    const Vector3 *target;
    int dist;
    short ang;
    int turn;

    if (player) {
        dist = vec3_horz_dist(&m_root_pos, &player->m_pos);
        if (dist < FX32_CONST(1000))
            target = &player->m_pos;
        else
            target = &m_root_pos;
    } else {
        target = &m_root_pos;
    }
    dist = vec3_horz_dist(&m_pos, target);
    ang = vec3_horz_angle(&m_pos, target);
    approach_linear(m_angle.y, ang, SANBO_TURN_RATE);
    turn = calc_shy_away_angle(dist);
    m_prev_angle.y = (m_angle.y + turn);
}

int daSanbo_c::calc_shy_away_angle(int x) {
    if (x > FX32_CONST(400))
        return 0;
    int rate = FX_Div(FX32_CONST(4), FX32_CONST(200));
    int drop = FX_MUL(rate, x);
    s16 r = DEG(180) - drop;
    return r;
}

void daSanbo_c::poof_and_destroy() {
    poof_dust();
    mark_for_destruction();
}

int daSanbo_c::get_segment_index() {
    daSanbo_c *seg = m_prev_segment;
    int count = 0;

    if (seg == 0)
        return count;
    do {
        seg = seg->m_prev_segment;
        count = count + 1;
    } while (seg != 0);
    return count;
}

void daSanbo_c::unlink_segment() {
    daSanbo_c *next;
    daSanbo_c *prev;

    if (is_actor_id(this, SANBO_HEAD))
        return;
    next = m_next_segment;
    prev = m_prev_segment;
    prev->m_next_segment = next;
    next = m_next_segment;
    if (next)
        next->m_prev_segment = m_prev_segment;
}

daSanbo_c *daSanbo_c::get_head() {
    daSanbo_c *prev = m_prev_segment;

    if (prev == 0)
        return this;
    while (prev) {
        unsigned int not_head = (prev->actorID != SANBO_HEAD) ? 1u : 0u;
        if (!not_head)
            return prev;
        prev = prev->m_prev_segment;
    }
    return 0;
}

int daSanbo_c::on_aimed_at_with_egg()
{
    return FX32_CONST(60);
}

int daSanbo_c::on_yoshi_try_eat()
{
    return YOSHI_EAT_SWALLOW;
}

ModelFile g_sanbo_head_model_file(ASSET_SANBO_HEAD_BMD);
ModelFile g_sanbo_body_model_file(ASSET_SANBO_BODY_BMD);

daSanbo_c::StateFunc s_sanbo_states[12] = {
    &daSanbo_c::enter_stacked,        &daSanbo_c::update_stacked_body,
    &daSanbo_c::enter_leader,         &daSanbo_c::update_leader,
    &daSanbo_c::enter_knockback,      &daSanbo_c::update_knockback,
    &daSanbo_c::enter_in_mouth,        &daSanbo_c::update_in_mouth,
    &daSanbo_c::enter_stacked_growing, &daSanbo_c::update_stacked_on_growing_body,
    &daSanbo_c::enter_mega_kill,       &daSanbo_c::update_mega_kill,
};
SpawnInfo<daSanbo_c> g_profile_sanbo = {
    da_sanbo_c_class_init_sanbo, 0xf0, 0x5f, 0x10000002, 0x1f4000, 0x1f4000, 0x1000000, 0x1000000};
SpawnInfo<daSanbo_c> g_profile_sanbo_body = {da_sanbo_c_class_init_sanbo_body,
                                             0xf1,
                                             0x60,
                                             0x10000002,
                                             0x1f4000,
                                             0x1f4000,
                                             0x1000000,
                                             0x1000000};
