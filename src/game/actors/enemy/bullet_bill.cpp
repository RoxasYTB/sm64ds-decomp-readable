#include "game/actors/enemy/bullet_bill.h"
#include "game/game_decls.h"
#include "engine/math/matrix_stack.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/collision/surface_hit.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/math/approach_helpers.h"
#include "engine/particle/particle_engine.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define KLR_HURT_DAMAGE 3
#define KLR_SHIVER_FRAMES 40
#define KLR_FIRE_FRAME 50
#define KLR_LIFETIME_FRAMES 150

#define KLR_STATE_SHOT_DOWN_STATE_TIMER_FRAMES_LIMIT 90

#define KLR_SHADOW_ALPHA 15

#define STATE_FLY 0
#define STATE_SHOT_DOWN 1

struct BMDFile;

extern ModelFileRef g_killer_body_model_file;
extern ModelFileRef g_killer_face_model_file;

void play_bank3_sound_at_position(u32 id, const FxVec3* pos);

typedef void (daKlr_c::*klr_state_func)();
extern klr_state_func s_klr_states[2];

enum {
    kPlayerActorID = 0xbf,
    BURST_PARTICLE = 0x8f,
    SMOKE_PARTICLE = 0x90,
};

daKlr_c* da_klr_c_class_init()
{
    return new daKlr_c();
}

s32 daKlr_c::init_resources()
{
    dExtSimpleModel_c::load_file(g_killer_body_model_file);
    dExtSimpleModel_c::load_file(g_killer_face_model_file);
    if (m_model.set_file((BMDFile*)g_killer_body_model_file.file_ptr, 1, -1) == 0)
        return 0;
    if (m_model2.set_file((BMDFile*)g_killer_face_model_file.file_ptr, 1, -1) == 0)
        return 0;
    if (m_shadow.init_cylinder() == 0)
        return 0;
    {
        FxVec3 offset;
        offset.x = 0;
        offset.y = -FX32_CONST(80);
        offset.z = 0;
        m_cyl_clsn.init(
                this,
                offset,
                FX32_CONST(120),
                FX32_CONST(160),
                DCC_DISABLED | DCC_CHAR_PROJECTILE | DCC_ENEMY,
                DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK
        );
    }
    m_state = STATE_FLY;
    m_state_timer = 0;
    m_wall_clsn.init(this, FX32_CONST(50), 0, 0, 0);
    m_smoke_trail_id = 0;
    return 1;
}

s32 daKlr_c::behavior()
{
    int flags;
    u32 which;
    u32 id;

    make_vanish_luigi_work_by_ptr(&m_cyl_clsn);
    update_pos(0);

    which = m_state;
    (this->*s_klr_states[which])();

    id = m_cyl_clsn.other_owner;
    if (id != 0) {
        flags = m_cyl_clsn.hit_flags;
        if (flags & DCC_MEGA_CHARACTER) {
            ((daPly_c*)find_with_id(id))->inc_mega_kill_count();
            ParticleFx::EffectSystem::new_simple(BURST_PARTICLE, m_pos.x, m_pos.y, m_pos.z);
            mark_for_destruction();
            play_bank3_sound_at_position(NCS_SE_KILLER_BOMB, &m_cam_space_pos);
        } else if (flags & (DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK)) {
            m_state = STATE_SHOT_DOWN;
            Audio::play_bank0(NCS_SE_PT_ENEMY_HIT, m_cam_space_pos);
        } else {
            dActor_c* o = find_with_id(id);
            if (o != 0) {
                int isPlayer = o->actor_id_value == kPlayerActorID;
                if (isPlayer) {
                    if (!((daPly_c*)o)->m_is_vanish) {
                        FxVec3 pos;
                        pos.x = m_pos.x;
                        pos.y = m_pos.y;
                        pos.z = m_pos.z;
                        ((daPly_c*)o)->hurt(pos, KLR_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
                        m_state = STATE_SHOT_DOWN;
                        Audio::play_bank0(NCS_SE_PT_ENEMY_HIT, m_cam_space_pos);
                    }
                }
            }
        }
    }

    m_state_timer++;
    if (which != m_state)
        m_state_timer = 0;

    update_model_and_shadow();

    m_cyl_clsn.clear();
    {
        FxVec3 offset;
        offset.x = 0;
        offset.y = -FX32_CONST(80);
        offset.z = 0;
        m_cyl_clsn.set_pos_relative_to_actor(offset);
    }
    m_cyl_clsn.refresh_frame();

    m_prev_angle.x = m_angle.x;
    m_prev_angle.y = m_angle.y;
    m_prev_angle.z = m_angle.z;
    return 1;
}

s32 daKlr_c::render()
{
    m_model.render(0);
    m_model2.render(0);
    return 1;
}

s32 daKlr_c::cleanup_resources()
{
    g_killer_body_model_file.release();
    g_killer_face_model_file.release();
    return 1;
}

void daKlr_c::state_fly()
{
    FxVec3 nose;
    u16 timer = this->m_state_timer;
    if (timer < KLR_SHIVER_FRAMES) {
        this->m_horz_speed = FX32_CONST(3);
        return;
    }
    if (timer < KLR_FIRE_FRAME) {
        if (timer % 2)
            this->m_horz_speed = FX32_CONST(3);
        else
            this->m_horz_speed = -FX32_CONST(3);
        return;
    }
    this->update_wm_clsn(this->m_wall_clsn, 0);
    this->m_horz_speed = -FX32_CONST(30);
    this->update_pos_with_horz_speed_and_ang();
    vec3_add(&nose, &this->m_pos, &this->m_speed);
    this->m_smoke_trail_id
            = ParticleFx::EffectSystem::New(this->m_smoke_trail_id, SMOKE_PARTICLE, nose.x, nose.y, nose.z, 0, 0);
    this->m_horz_speed = FX32_CONST(30);
    if (this->dist_to_c_player() > FX32_CONST(300))
        approach_linear(this->m_prev_angle.y, this->horz_angle_to_c_player(), DEG(2.8125));
    this->m_angle.y = this->m_prev_angle.y;
    if (this->m_state_timer == KLR_FIRE_FRAME) {
        play_bank3_sound_at(NCS_SE_SCT_TAIHOU, &this->m_cam_space_pos);
        this->m_cyl_clsn.flags &= ~DCC_DISABLED;
    }
    {
        int hit = 0;
        if (this->m_state_timer > KLR_LIFETIME_FRAMES)
            hit = 1;
        if (this->m_wall_clsn.is_on_wall() != 0) {
            dBgPi* wall = this->m_wall_clsn.get_wall_result();
            if (wall->get_clsn_id() != (u32)-1) {
                if (dActor_c::find_with_id(wall->get_clsn_id()) != this->m_launcher)
                    hit = 1;
            } else {
                hit = 1;
            }
        }
        if (hit == 0)
            return;
    }
    if (this->m_state_timer > KLR_LIFETIME_FRAMES) {
        play_bank3_sound_at_position(NCS_SE_KILLER_DISAPPEAR, &this->m_cam_space_pos);
        this->poof_dust();
    } else {
        play_bank3_sound_at_position(NCS_SE_KILLER_BOMB, &this->m_cam_space_pos);
        ParticleFx::EffectSystem::new_simple(BURST_PARTICLE, nose.x, nose.y, nose.z);
    }
    this->mark_for_destruction();
}

void daKlr_c::state_shot_down()
{
    if (this->m_state_timer == 0) {
        this->m_horz_speed = -FX32_CONST(30);
        this->m_cyl_clsn.flags |= DCC_DISABLED;
    }
    this->m_angle.x += DEG(45);
    this->m_pos.y += FX32_CONST(20);
    if (this->m_state_timer <= KLR_STATE_SHOT_DOWN_STATE_TIMER_FRAMES_LIMIT)
        return;
    ParticleFx::EffectSystem::new_simple(BURST_PARTICLE, this->m_pos.x, this->m_pos.y, this->m_pos.z);
    play_bank3_sound_at_position(NCS_SE_KILLER_BOMB, &this->m_cam_space_pos);
    this->mark_for_destruction();
}

void daKlr_c::update_model_and_shadow()
{
    matrix4_x3_from_rotation_xyz_ext(&m_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;

    m_model2.mat4x3 = m_model.mat4x3;
    drop_shadow_rad_height(m_shadow, m_model.mat4x3, FX32_CONST(80), FX32_CONST(80), KLR_SHADOW_ALPHA);
}

int daKlr_c::on_aimed_at_with_egg()
{
    return 0;
}

klr_state_func s_klr_states[2] = {
    &daKlr_c::state_fly,
    &daKlr_c::state_shot_down,
};
