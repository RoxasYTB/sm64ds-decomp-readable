#pragma defer_codegen off

#include "game/actors/enemy/mr_i.h"
#include "game/stage/area_ids.h"
#include "audio/sound_ids.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/game_common.h"
#include "base_types.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/particle/particle_engine.h"
#include "engine/collision/terrain_query_ground.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/approach.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"

#define BLINK_STEP_IDLE 0
#define BLINK_STEP_CLOSE_1 1
#define BLINK_STEP_OPEN_1 2
#define BLINK_STEP_WAIT_OPEN_1 3
#define BLINK_STEP_CLOSE_2 4
#define BLINK_STEP_OPEN_2 5
#define BLINK_STEP_WAIT_OPEN_2 6
#define BLINK_STEP_DONE 7

#define DIE_STEP_WOBBLE 0
#define DIE_STEP_PLAY_ANIM 1
#define DIE_STEP_SHRINK 2
#define DIE_STEP_DESPAWN 3

#define STATE_WAIT 0
#define STATE_ATTACK 1
#define STATE_DIE 2

#define MFLAG_CLIP_BEHAVIOR 0x1

#define EYKN_SHADOW_SCALE 0xb4
#define EYKN_SHADOW_ALPHA 0xf
#define EYKN_DEATH_SPIN_ACCEL 300
#define EYKN_DEATH_SPIN_TURN 131070
#define EYKN_DEATH_PTCL_SCALE 0x7fff
#define EYKN_WOBBLE_DECAY 0x1b
#define EYKN_SHRINK_TARGET 0xa4
#define EYKN_SHRINK_STEP 0xa4
#define EYKN_BODY_RADIUS_SCALE 0x55
#define EYKN_PARAM_MASK 0xf
#define EYKN_STAR_SPAWN_KIND 4
#define EYKN_STAR_MARKER 2
#define EYKN_DEATH_SPIN_SPEED 0x2500
#define EYKN_WOBBLE_AMP 0x500
#define EYKN_SHOT_DELAY 83
#define EYKN_UNUSED_TIMER_START 0xf0
#define EYKN_LEVEL_OUT_STEP 0x320
#define EYKN_TURN_SPEED 0xc8
#define EYKN_NUM_TEXTURE_SEQUENCES 2

ModelFileRef g_eykn_model_file(0x02f7);
TexPatternFileRef g_eykn_close_texture_sequence_file(0x02f8);
TexPatternFileRef g_eykn_open_texture_sequence_file(0x02fb);
AnimationFileRef g_eykn_death_animation_file(0x02f9);

daEykn_c::MachineState g_eykn_states[3] = {
    { &daEykn_c::st_wait_init, &daEykn_c::st_wait_main },
    { &daEykn_c::st_attack_init, &daEykn_c::st_attack_main },
    { &daEykn_c::st_die_init, &daEykn_c::st_die_main },
};

extern "C" {
int angle_delta(int a, int b);

extern s8 g_current_sublevel;
extern ModelFileRef g_abuku_model_file;
extern SharedFileRef* const g_eykn_texture_sequence_files[2]
        = { &g_eykn_close_texture_sequence_file, &g_eykn_open_texture_sequence_file };
extern SharedFileRef* const g_eykn_death_animation_file_ptr = &g_eykn_death_animation_file;
}

enum {
    YOSHI_EGG = 9,
    PLAYER = 0xbf,
    SMALL_MR_I = 0x106,
    BIG_MR_I = 0x107,
    MR_I_BEAM = 0x108,
    BLUE_COIN = 0x122,
    CIRCLE_FRAMES = 0x2e,
    DIZZY_YAW = 0x17fff,
    BIG_TURN_LIMIT = 0x190,
    SMALL_TURN_LIMIT = 0x320,
    WATCH_FOV = 0x190,
    WATCH_RANGE = 0x5dc000,
    KILL_HIT = 0x40000,
    DEATH_PTCL0 = 0x13a,
    DEATH_PTCL1 = 0x13b
};

daEykn_c::~daEykn_c()
{ }

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

int daEykn_c::update_circling()
{
    int delta;
    int limit;

    delta = (short)(m_angle.y - m_turn_ref_angle_y);
    if (is_actor_id(this, BIG_MR_I))
        limit = BIG_TURN_LIMIT;
    else
        limit = SMALL_TURN_LIMIT;

    if (delta > limit) {
        if (m_circle_angle >= 0) {
            m_circle_angle += delta;
            m_circle_timer = CIRCLE_FRAMES;
        } else {
            if (m_circle_timer == 0)
                m_circle_angle = 0;
            dec_if_above0_byte(&m_circle_timer);
        }
    } else if (delta < -limit) {
        if (m_circle_angle <= 0) {
            m_circle_angle += delta;
            m_circle_timer = CIRCLE_FRAMES;
        } else {
            if (m_circle_timer == 0)
                m_circle_angle = 0;
            dec_if_above0_byte(&m_circle_timer);
        }
    } else {
        if (m_circle_timer == 0)
            m_circle_angle = 0;
        dec_if_above0_byte(&m_circle_timer);
    }

    if (m_circle_angle > DIZZY_YAW || m_circle_angle < -DIZZY_YAW) {
        m_circle_angle = 0;
        m_circle_timer = CIRCLE_FRAMES;
        return 1;
    }
    return 0;
}

int daEykn_c::update_eye_anim()
{
    switch (m_sub_state) {
        case BLINK_STEP_IDLE:
            return 0;
        case BLINK_STEP_CLOSE_1:
        case BLINK_STEP_CLOSE_2:
            m_texture_sequence.set_file(
                    *(BTPFile*)g_eykn_close_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
            );
            m_texture_sequence.set_flags(ANIM_PLAY_ONCE);
            m_texture_sequence.speed = FX32_ONE;
            m_texture_sequence.curr_frame = 0;
            m_sub_state++;
        case BLINK_STEP_OPEN_1:
        case BLINK_STEP_OPEN_2:
            if (m_texture_sequence.finished() != 0) {
                m_texture_sequence.set_file(
                        *(BTPFile*)g_eykn_open_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
                );
                m_texture_sequence.set_flags(ANIM_PLAY_ONCE);
                m_texture_sequence.speed = FX32_ONE;
                m_texture_sequence.curr_frame = 0;
                m_sub_state++;
            }
            m_texture_sequence.advance();
            return 0;
        case BLINK_STEP_WAIT_OPEN_1:
        case BLINK_STEP_WAIT_OPEN_2:
            if (m_texture_sequence.finished() != 0)
                m_sub_state++;
            m_texture_sequence.advance();
            return 0;
        case BLINK_STEP_DONE:
            m_sub_state = BLINK_STEP_IDLE;
            return 1;
        default:
            return 0;
    }
}

void daEykn_c::reset_eye_anim()
{
    m_texture_sequence.set_file(
            *(BTPFile*)g_eykn_close_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
    );
    m_texture_sequence.set_flags(ANIM_PLAY_ONCE);
    m_texture_sequence.speed = FX32_ONE;
    m_texture_sequence.curr_frame = 0;
    m_sub_state = BLINK_STEP_IDLE;
}

int daEykn_c::start_eye_anim()
{
    if (m_sub_state == BLINK_STEP_IDLE) {
        m_sub_state++;
        return 1;
    }

    return 0;
}

void daEykn_c::look_for_player()
{
    daPly_c* p = closest_non_vanish_player();
    if (p == 0)
        return;
    if (vec3_dist(&m_pos, &p->m_pos) > WATCH_RANGE)
        return;
    if (angle_delta(vec3_horz_angle(&m_pos, &p->m_pos), m_angle.y) > WATCH_FOV)
        return;
    int px = p->m_pos.x;
    int pz = p->m_pos.z;
    int py = p->m_pos.y + FX32_CONST(140);
    FxVec3 v;
    v.x = px;
    v.y = py;
    v.z = pz;
    if (detect_raycast_clsn(v, m_pos, false) != 0)
        return;
    m_target = p;
    m_circle_timer = CIRCLE_FRAMES;
    set_state(STATE_ATTACK);
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == PLAYER;
}

void daEykn_c::check_attacks()
{
    dActor_c* egg = find_egg(md_cc_ac_pos_c);
    if ((egg != 0 && is_actor_id(egg, YOSHI_EGG)) || find_explosion_actor(md_cc_ac_pos_c) != 0) {
        Audio::play_bank0(NCS_SE_PT_HIT_S, m_cam_space_pos);
        set_state(STATE_DIE);
        return;
    }

    if (md_cc_ac_pos_c.other_owner == 0)
        return;

    daPly_c* f = static_cast<daPly_c*>(find_with_id(md_cc_ac_pos_c.other_owner));
    if (f == 0)
        return;

    if (!is_player_actor(f))
        return;

    if (md_cc_ac_pos_c.hit_flags & KILL_HIT) {
        mParticleID0 = ParticleFx::EffectSystem::New(mParticleID0, DEATH_PTCL0, m_pos.x, m_pos.y, m_pos.z, 0, 0);
        mParticleID1 = ParticleFx::EffectSystem::new_clean_particle(
                mParticleID1, DEATH_PTCL1, m_pos.x, m_pos.y, m_pos.z, 0
        );
        set_state(STATE_DIE);
        return;
    }

    FxVec3 hv;
    hv.x = m_pos.x;
    hv.y = m_pos.y;
    hv.z = m_pos.z;
    f->hurt(hv, 2, FX32_CONST(12), 1, 0, 1);
}

void daEykn_c::update_model_transform()
{
    matrix4_x3_from_rotation_xyz_ext(&m_anm_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = m_pos.y >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;
    m_shadow_mat.t.x = m_pos.x >> 3;
    m_shadow_mat.t.y = m_pos.y >> 3;
    m_shadow_mat.t.z = m_pos.z >> 3;
    drop_shadow_rad_height(
            m_shadow_model, m_shadow_mat, m_scale * EYKN_SHADOW_SCALE, m_shadow_height, EYKN_SHADOW_ALPHA
    );
}

int daEykn_c::st_die_main()
{
    u32 id0;

    approach_linear(m_horz_speed, m_death_spin_speed, EYKN_DEATH_SPIN_ACCEL);
    m_angle.y = (m_angle.y + m_horz_speed);
    m_death_spin_angle += m_horz_speed;
    if (m_death_spin_angle / EYKN_DEATH_SPIN_TURN != 0) {
        play_bank3_sound_at(NCS_SE_SCT_EYE_ROLL, &m_cam_space_pos);
    }
    m_death_spin_angle %= EYKN_DEATH_SPIN_TURN;

    id0 = mParticleID0;
    if (id0 != 0 && mParticleID1 != 0) {
        ParticleFx::EffectSystem* p0;
        ParticleFx::EffectSystem* p1;
        mParticleID0 = ParticleFx::EffectSystem::New(id0, DEATH_PTCL0, m_pos.x, m_pos.y, m_pos.z, 0, 0);
        mParticleID1 = ParticleFx::EffectSystem::new_clean_particle(
                mParticleID1, DEATH_PTCL1, m_pos.x, m_pos.y, m_pos.z, 0
        );
        p0 = ParticleFx::EffectSystem::from_unique_id(mParticleID0);
        p1 = ParticleFx::EffectSystem::from_unique_id(mParticleID1);
        if (p0 != 0) {
            p0->callback_scale = EYKN_DEATH_PTCL_SCALE;
        }
        if (p1 != 0) {
            p1->callback_scale = EYKN_DEATH_PTCL_SCALE;
        }
    }

    switch (m_sub_state) {
        case DIE_STEP_WOBBLE: {
            s16 sinv = FX_SinIdx(m_wobble_phase >> 4);
            m_angle.x = (FX_MUL(m_wobble_amp, sinv));
            m_wobble_phase = ((s16)m_wobble_phase + DEG(315));
            approach_linear(m_wobble_amp, 0, EYKN_WOBBLE_DECAY);
            if (dec_if_above0_byte(&m_sub_timer) == 0) {
                m_sub_state++;
            }
            break;
        }
        case DIE_STEP_PLAY_ANIM:
            m_anm_model.advance();
            if (m_anm_model.finished() != 0) {
                m_sub_state++;
            }
            break;
        case DIE_STEP_SHRINK: {
            int scale;
            if (approach_linear(m_scale, EYKN_SHRINK_TARGET, EYKN_SHRINK_STEP) != 0) {
                m_sub_state++;
            }
            scale = m_scale;
            dActor_c::m_scale.x = scale;
            dActor_c::m_scale.y = scale;
            dActor_c::m_scale.z = scale;
            if (is_actor_id(this, SMALL_MR_I)) {
                md_cc_ac_pos_c.radius = m_scale * EYKN_BODY_RADIUS_SCALE;
            } else {
                if (is_actor_id(this, BIG_MR_I)) {
                    md_cc_ac_pos_c.radius = m_scale * EYKN_BODY_RADIUS_SCALE;
                }
            }
            break;
        }
        case DIE_STEP_DESPAWN: {
            if (is_actor_id(this, SMALL_MR_I)) {
                int yadj, zcopy, y, z, x;
                FxVec3 pos;
                y = m_pos.y;
                z = m_pos.z;
                yadj = FX32_CONST(120);
                yadj = y + yadj;
                zcopy = z;
                x = m_pos.x;
                pos.x = x;
                pos.z = zcopy;
                pos.y = yadj;
                spawn(BLUE_COIN, 2, pos, 0, m_area_id, -1);
                poof_dust();
            } else {
                if (is_actor_id(this, BIG_MR_I)) {
                    unsigned char star = (create_param & EYKN_PARAM_MASK);
                    untrack_and_spawn_star(m_star_track_id, star, m_pos, EYKN_STAR_SPAWN_KIND);
                    ParticleFx::EffectSystem::new_simple(PTCL_TRIPLE_POOF_A, m_pos.x, m_pos.y, m_pos.z);
                    ParticleFx::EffectSystem::new_simple(PTCL_TRIPLE_POOF_B, m_pos.x, m_pos.y, m_pos.z);
                    ParticleFx::EffectSystem::new_simple(PTCL_TRIPLE_POOF_C, m_pos.x, m_pos.y, m_pos.z);
                }
            }
            play_bank3_sound_at(NCS_SE_SCT_ENEMYDOWN, &m_cam_space_pos);
            if (g_current_sublevel == SUBLEVEL_EX_L_MAP) {
                kill_and_track_in_death_table();
            } else {
                mark_for_destruction();
            }
            break;
        }
    }
    return 1;
}

int daEykn_c::st_die_init()
{
    short diff = m_angle.y - m_turn_ref_angle_y;
    m_horz_speed = diff;
    if (m_horz_speed > 0)
        m_death_spin_speed = EYKN_DEATH_SPIN_SPEED;
    else
        m_death_spin_speed = -EYKN_DEATH_SPIN_SPEED;
    m_anm_model.set_anim((BCAFile*)g_eykn_death_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.set_flags(ANIM_PLAY_ONCE);
    m_anm_model.speed = FX32_CONST(2.5);
    m_anm_model.curr_frame = 0;
    m_sub_state = DIE_STEP_WOBBLE;
    m_sub_timer = CIRCLE_FRAMES;
    m_wobble_phase = 0;
    play_bank3_sound_at(NCS_SE_SCT_EYE_ROLL, &m_cam_space_pos);
    m_flags &= ~MFLAG_CLIP_BEHAVIOR;
    mStateID = STATE_DIE;
    m_wobble_amp = EYKN_WOBBLE_AMP;
    return 1;
}

int daEykn_c::st_attack_main()
{
    Vector316 rot;
    FxVec3 target1;
    FxVec3 target2;
    FxVec3 pos;
    FxVec3 target3;
    s16 ang;

    {
        daPly_c* pl;
        s32 py;
        s32 pz;
        s32 yoff;

        pl = m_target;
        py = pl->m_pos.y;
        pz = pl->m_pos.z;
        yoff = py + FX32_CONST(120);
        target1.x = pl->m_pos.x;
        target1.y = yoff;
        target1.z = pz;
    }

    vec3_horz_angle(&m_pos, &target1);
    ang = vec3_vert_angle(&m_pos, &target1);
    update_angle(m_angle.x, ang, 2, DEG(4.395));
    ang = vec3_horz_angle(&m_pos, &target1);
    update_angle(m_angle.y, ang, 2, DEG(12.634));

    if ((s16)(m_angle.y - m_turn_ref_angle_y) == 0) {
        if (dec_if_above0_byte(&m_shot_timer) == 0 && start_eye_anim() != 0)
            m_shot_timer = EYKN_SHOT_DELAY;
        m_unused_timer = EYKN_UNUSED_TIMER_START;
    }

    if (m_sub_state == BLINK_STEP_DONE) {
        daPly_c* pl2;
        s32 py2;
        s32 pz2;
        s32 yoff2;

        pl2 = m_target;
        py2 = pl2->m_pos.y;
        pz2 = pl2->m_pos.z;
        yoff2 = py2 + FX32_CONST(75);
        target2.x = pl2->m_pos.x;
        target2.y = yoff2;
        target2.z = pz2;

        {
            s32 px;
            s32 pz;
            s32 scale;
            s32 round;
            s16 s;
            int param;

            px = m_pos.x;
            scale = FX32_CONST(80.0);
            pos.x = px;
            pos.y = m_pos.y;
            pz = m_pos.z;
            round = 0x800;
            pos.z = pz;

            {
                unsigned short rx = *(unsigned short*)&m_angle.x;
                unsigned short ry = *(unsigned short*)&m_angle.y;
                rot.y = ry;
                rot.x = rx;
                unsigned short rz = *(unsigned short*)&m_angle.z;
                rot.z = rz;
            }

            s = FX_SinIdx((u16)m_angle.y >> 4);
            pos.x = px + (s32)(((s64)s * scale + round) >> 12);

            s = FX_CosIdx((u16)m_angle.y >> 4);
            pos.z = pz + (s32)(((s64)s * scale + round) >> 12);

            rot.x = vec3_vert_angle(&pos, &target2);

            if (is_actor_id(this, BIG_MR_I))
                param = 1;
            else
                param = 0;
            spawn(MR_I_BEAM, param, pos, &rot, m_area_id, -1);
            play_bank3_sound_at(NCS_SE_SCT_EYE_SHOT, &m_cam_space_pos);
            m_circle_timer = CIRCLE_FRAMES;
            m_unused_timer = EYKN_UNUSED_TIMER_START;
            m_shot_timer = EYKN_SHOT_DELAY;
            m_circle_angle = 0;
            reset_eye_anim();
        }
    }

    update_eye_anim();

    {
        daPly_c* p3;
        s32 y3;
        s32 z3;
        s32 yoff3;

        p3 = m_target;
        y3 = p3->m_pos.y;
        z3 = p3->m_pos.z;
        yoff3 = y3 + FX32_CONST(140);
        target3.x = p3->m_pos.x;
        target3.y = yoff3;
        target3.z = z3;
    }

    if (update_circling() != 0) {
        set_state(STATE_DIE);
    } else if (vec3_dist(&m_pos, &target1) > WATCH_RANGE) {
        set_state(STATE_WAIT);
    } else if (m_target->m_is_vanish != 0) {
        set_state(STATE_WAIT);
    } else if (detect_raycast_clsn(target3, m_pos, false) != 0) {
        set_state(STATE_WAIT);
    }

    check_attacks();
    return 1;
}

int daEykn_c::st_attack_init()
{
    m_unused_timer = EYKN_UNUSED_TIMER_START;
    m_shot_timer = 0;
    m_circle_angle = 0;
    mStateID = STATE_ATTACK;
    reset_eye_anim();
    return 1;
}

int daEykn_c::st_wait_main()
{
    approach_linear(m_angle.x, 0, EYKN_LEVEL_OUT_STEP);
    m_angle.y = m_angle.y + m_horz_speed;
    look_for_player();
    check_attacks();
    return 1;
}

int daEykn_c::st_wait_init()
{
    short v = m_angle.y - m_turn_ref_angle_y;
    if (v >= 0)
        m_horz_speed = EYKN_TURN_SPEED;
    else
        m_horz_speed = -EYKN_TURN_SPEED;
    reset_eye_anim();
    m_target = 0;
    mStateID = STATE_WAIT;
    return 1;
}

void daEykn_c::run_state()
{
    (this->*m_state->exec)();
}

void daEykn_c::run_state_init()
{
    (this->*m_state->m_init_slot)();
}

void daEykn_c::set_state(int state)
{
    m_state = &g_eykn_states[state];
    run_state_init();
}

s32 daEykn_c::cleanup_resources()
{
    unload_blue_coin_model();
    g_abuku_model_file.release();
    g_eykn_model_file.release();
    for (s32 i = 0; i < EYKN_NUM_TEXTURE_SEQUENCES; ++i) {
        g_eykn_texture_sequence_files[i]->release();
    }
    g_eykn_death_animation_file_ptr->release();
    return 1;
}

void daEykn_c::on_pending_destroy()
{ }

int daEykn_c::render()
{
    m_texture_sequence.refresh_frame(m_anm_model.data);
    m_anm_model.render(&this->dActor_c::m_scale);
    return 1;
}

int daEykn_c::behavior()
{
    run_state();
    make_vanish_luigi_work_by_ptr(&md_cc_ac_pos_c);
    m_turn_ref_angle_y = m_angle.y;
    md_cc_ac_pos_c.clear();
    md_cc_ac_pos_c.refresh_frame();
    update_model_transform();
    return 1;
}

s32 daEykn_c::init_resources()
{
    BMDFile* bmd;
    load_blue_coin_model();

    dExtSimpleModel_c::load_file(g_abuku_model_file);
    bmd = dExtSimpleModel_c::load_file(g_eykn_model_file);
    (&m_anm_model)->set_file(bmd, 1, 1);

    int i;
    for (i = 0; i < EYKN_NUM_TEXTURE_SEQUENCES; i++) {
        SharedFileRef* seq = g_eykn_texture_sequence_files[i];
        dExtAnmTexPat_c::load_file(*seq);
        BMDFile* bmd2 = (BMDFile*)g_eykn_model_file.file_ptr;
        BTPFile* btp = (BTPFile*)seq->file_ptr;
        dExtAnmTexPat_c::prepare(*bmd2, *btp);
    }

    dExtFrameCtrl_c::load_file(*g_eykn_death_animation_file_ptr);

    if (!m_shadow_model.init_cylinder())
        return 0;

    if (is_actor_id(this, SMALL_MR_I)) {
        FxVec3 v;
        v.x = 0;
        v.y = -FX32_CONST(75);
        v.z = 0;
        md_cc_ac_pos_c.init(
                this, v, FX32_CONST(85), FX32_CONST(150), DCC_CHAR_PROJECTILE | DCC_ENEMY, DCC_EGG | DCC_FIRE
        );
        dActor_c::m_scale.x = FX32_ONE;
        dActor_c::m_scale.y = FX32_ONE;
        dActor_c::m_scale.z = FX32_ONE;
        m_scale = FX32_CONST(1.0);
    } else {
        if (is_actor_id(this, BIG_MR_I)) {
            FxVec3 v;
            v.x = 0;
            v.y = -FX32_CONST(150);
            v.z = 0;
            md_cc_ac_pos_c.init(
                    this, v, FX32_CONST(170), FX32_CONST(300), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0
            );
            dActor_c::m_scale.x = FX32_CONST(2);
            dActor_c::m_scale.y = FX32_CONST(2);
            dActor_c::m_scale.z = FX32_CONST(2);
            m_scale = FX32_CONST(2.0);
            {
                unsigned char star_id = (create_param & EYKN_PARAM_MASK);
                m_star_track_id = track_star(star_id, EYKN_STAR_MARKER);
            }
        }
    }

    m_vert_accel = 0;
    m_terminal_velocity = 0;
    set_state(STATE_WAIT);

    m_anm_model.set_anim((BCAFile*)g_eykn_death_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);

    m_anm_model.speed = FX32_ONE;
    m_texture_sequence.set_file(
            *(BTPFile*)g_eykn_close_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
    );

    m_texture_sequence.speed = FX32_ONE;
    m_target = 0;
    m_circle_timer = CIRCLE_FRAMES;

    m_shadow_mat = g_identity_matrix4x3;

    dBgCh_Gnd ray;
    ray.set_obj_and_pos(m_pos, this);
    int y;
    if (ray.detect_clsn()) {
        y = (m_pos.y - ray.clsn_y) + FX32_CONST(30);
    } else {
        y = FX32_CONST(300);
    }
    m_shadow_height = y;
    update_model_transform();

    return 1;
}

daEykn_c* da_eykn_c_class_init_eyekun_boss()
{
    return new daEykn_c();
}

daEykn_c* da_eykn_c_class_init_eyekun()
{
    return new daEykn_c();
}

extern "C" {
SpawnInfo<daEykn_c> g_profile_eyekun
        = { da_eykn_c_class_init_eyekun, 0x106, 0x78, 0x10000003, 0, 0x5f000, 0x1000000, 0xbb8000 };
SpawnInfo<daEykn_c> g_profile_eyekun_boss
        = { da_eykn_c_class_init_eyekun_boss, 0x107, 0x79, 0x10000003, 0, 0xbe000, 0x1000000, 0xbb8000 };
}
