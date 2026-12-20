enum DAJgmAssetId {
    ASSET_JUGEM_BMD = 0x034c,
    ASSET_JUGEM_THROW_BCA = 0x034d,
    ASSET_JUGEM_THROW_BTP = 0x034e,
    ASSET_JUGEM_WAIT_BCA = 0x034f,
    ASSET_JUGEM_WAIT_BTP = 0x0350,
    ASSET_PAIPO_BMD = 0x0429,
    ASSET_TOGEZO_BMD = 0x042a
};

#include "game/game_common.h"
#include "game/actors/enemy/lakitu.h"
#include "game/actor/spawn_params.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/collision/surface_attributes.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/approach.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define JGM_HURT_DAMAGE 2
#define JGM_NUM_COINS 5
#define JGM_ACTIVE_RANGE_PARAM1 FX32_CONST(4200)
#define JGM_ACTIVE_RANGE FX32_CONST(2000)
#define JGM_THROW_BALL_FIRST_FRAME 25
#define JGM_THROW_RELEASE_FRAME 58
#define JGM_MAX_SPINIES 4
#define JGM_SPIT_OFFSET FX32_CONST(80)

#define JGM_NUM_ANIM_FILES 2
#define JGM_NUM_TEX_SEQ_FILES 2

#define JGM_ENTER_HOVER_STATE_TIMER_FRAMES 150
#define JGM_UPDATE_HOVER_STATE_TIMER_FRAMES 150
#define JGM_ENTER_SPIT_STATE_TIMER_FRAMES 30
#define JGM_ENTER_FALL_STATE_TIMER_FRAMES 45

#define JGM_POS_SHIFT 3

#define JGM_VULN_FLAGS (DCC_MEGA_CHARACTER | DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_YOSHI_TONGUE | DCC_FIRE | 0x20800)
#define JGM_HIT_MASK (DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_FIRE | 0x20800)

#define JGM_SHADOW_ALPHA 15

#define STATE_HOVER 0
#define STATE_THROW 1
#define STATE_YOSHI_MOUTH 2
#define STATE_SPIT 3
#define STATE_FALL 4

#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191
#define ACTOR_TOGEZO 260

extern "C" {
extern ModelFileRef g_jugem_model_file;
extern ModelFileRef g_paipo_model_file;
extern ModelFileRef g_togezo_model_file;
extern AnimationFileRef g_jugem_wait_animation_file;
extern AnimationFileRef g_jugem_throw_animation_file;
extern TexPatternFileRef g_jugem_wait_texture_sequence_file;
extern TexPatternFileRef g_jugem_throw_texture_sequence_file;
extern SharedFileRef* const s_jgm_anim_files[];
extern TexPatternFileRef* const s_jgm_tex_seq_files[];
extern LakituStateHandlers s_jgm_states[];
extern FxVec3 s_jgm_cylinder_offset;
}

daJgm_c* da_jgm_c_class_init()
{
    return new daJgm_c();
}

extern "C" SpawnInfo<daJgm_c> g_profile_jugem
        = { da_jgm_c_class_init, 0x0109, 0x007c, 0x10000006, 0x0001e000, 0x00064000, 0x01000000, 0x01000000 };

void daJgm_c::on_turn_into_egg(daPly_c& player)
{
    if (player.is_collecting_cap())
        give_player_coins(player, JGM_NUM_COINS, 0);
    else
        player.register_egg_coin_count(JGM_NUM_COINS, 0, 0);
    kill_and_track_in_death_table();
}

s32 daJgm_c::init_resources()
{
    dExtSimpleModel_c::load_file(g_togezo_model_file);
    BMDFile* body_file = dExtSimpleModel_c::load_file(g_jugem_model_file);
    m_anm_model.set_file(body_file, 1, 1);
    BMDFile* held_file = dExtSimpleModel_c::load_file(g_paipo_model_file);
    m_model.set_file(held_file, 1, 1);
    for (int i = 0; i < JGM_NUM_ANIM_FILES; i++)
        dExtFrameCtrl_c::load_file(*s_jgm_anim_files[i]);
    for (int i = 0; i < JGM_NUM_TEX_SEQ_FILES; i++) {
        TexPatternFileRef* t = s_jgm_tex_seq_files[i];
        dExtAnmTexPat_c::load_file(*t);
        dExtAnmTexPat_c::prepare(*(BMDFile*)g_jugem_model_file.file_ptr, *(BTPFile*)t->file_ptr);
    }
    if (m_shadow_model.init_cylinder() == 0)
        return 0;
    md_cc_ac_pos_c.init(
            this,
            s_jgm_cylinder_offset,
            FX32_CONST(65),
            FX32_CONST(120),
            DCC_CHAR_MOVEMENT | DCC_ENEMY,
            JGM_VULN_FLAGS
    );
    m_with_mesh_clsn.init(this, FX32_CONST(45), FX32_CONST(45), 0, 0);

    m_vert_accel = 0;
    m_terminal_velocity = 0;
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    m_spawn_pos = m_pos;
    m_sound_handle = 0;

    set_state(STATE_HOVER);
    m_matrix = g_identity_matrix4x3;
    update_models();
    return 1;
}

s32 daJgm_c::behavior()
{
    int v = create_param;
    if (is_too_far_away_from_player(v ? JGM_ACTIVE_RANGE_PARAM1 : JGM_ACTIVE_RANGE))
        return 1;
    update_state();
    update_models();
    return 1;
}

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
}

s32 daJgm_c::render()
{
    if (is_in_yoshi_mouth(this))
        return 1;
    m_texture_sequence.refresh_frame(m_anm_model.data);
    m_anm_model.render(0);
    if (m_state == STATE_THROW) {
        unsigned int v = ((unsigned int)(m_anm_model.curr_frame << 4)) >> 0x10;
        if (v >= JGM_THROW_BALL_FIRST_FRAME && v <= JGM_THROW_RELEASE_FRAME)
            m_model.render(0);
    }
    return 1;
}

void daJgm_c::on_pending_destroy()
{ }

s32 daJgm_c::cleanup_resources()
{
    g_jugem_model_file.release();
    g_paipo_model_file.release();
    g_togezo_model_file.release();

    for (int i = 0; i < JGM_NUM_ANIM_FILES; i++)
        s_jgm_anim_files[i]->release();

    for (int i = 0; i < JGM_NUM_TEX_SEQ_FILES; i++)
        s_jgm_tex_seq_files[i]->release();

    return 1;
}

void daJgm_c::set_state(int state)
{
    m_state_handlers = &s_jgm_states[state];
    enter_state();
}

void daJgm_c::enter_state()
{
    da_jgm_state_handler* handler = &m_state_handlers->enter;
    (this->**handler)();
}

void daJgm_c::update_state()
{
    da_jgm_state_handler* handler = &m_state_handlers->update;
    (this->**handler)();
}

s32 daJgm_c::enter_hover_state()
{
    m_horz_speed = FX32_CONST(12);
    m_anm_model.set_anim((BCAFile*)g_jugem_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_ONE;
    m_texture_sequence.set_file(
            *(BTPFile*)g_jugem_wait_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
    );
    m_texture_sequence.speed = FX32_ONE;
    m_timer = JGM_ENTER_HOVER_STATE_TIMER_FRAMES;
    m_state = STATE_HOVER;
    return 1;
}

s32 daJgm_c::update_hover_state()
{
    m_horz_speed = FX32_CONST(12);
    if (dec_if_above0_byte(&m_timer) == 0) {
        daPly_c* p = closest_non_vanish_player();
        if (p != 0) {
            if (p->m_pos.y < m_pos.y && vec3_horz_dist(&m_pos, &p->m_pos) < FX32_CONST(400)
                && count_spinies() < JGM_MAX_SPINIES)
                set_state(STATE_THROW);
            else
                m_timer = JGM_UPDATE_HOVER_STATE_TIMER_FRAMES;
        } else {
            m_timer = JGM_UPDATE_HOVER_STATE_TIMER_FRAMES;
        }
    }
    update_flight();
    update_hover_bob();
    m_anm_model.advance();
    m_texture_sequence.advance();
    handle_player_collision();
    {
        const FxVec3& offset = s_jgm_cylinder_offset;
        FxVec3 pos;
        pos.y = offset.y + m_bob_offset_y;
        pos.x = offset.x;
        pos.z = offset.z;
        md_cc_ac_pos_c.set_pos_relative_to_actor(pos);
    }
    md_cc_ac_pos_c.clear();
    md_cc_ac_pos_c.refresh_frame();
    m_sound_handle
            = Audio::play_long(m_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_JGM_FLY, m_cam_space_pos, 0);
    return 1;
}

s32 daJgm_c::enter_throw_state()
{
    m_anm_model.set_anim((BCAFile*)g_jugem_throw_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.set_flags(ANIM_PLAY_ONCE);
    m_anm_model.speed = FX32_ONE;
    m_anm_model.curr_frame = 0;
    m_texture_sequence.set_file(
            *(BTPFile*)g_jugem_throw_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
    );
    m_texture_sequence.set_flags(ANIM_PLAY_ONCE);
    m_texture_sequence.speed = FX32_ONE;
    m_texture_sequence.curr_frame = 0;
    m_state = STATE_THROW;
    return 1;
}

s32 daJgm_c::update_throw_state()
{
    unsigned int frame = (unsigned int)(m_anm_model.curr_frame << 4) >> 16;
    if (frame == JGM_THROW_RELEASE_FRAME) {
        dActor_c::spawn(ACTOR_TOGEZO, 0, m_throw_pos, &m_angle, m_area_id, -1);
        play_bank3_sound_at(NCS_SE_SCT_THROW_S, &m_cam_space_pos);
    }
    if (m_anm_model.finished())
        set_state(STATE_HOVER);
    update_flight();
    update_hover_bob();
    m_anm_model.advance();
    m_texture_sequence.advance();
    handle_player_collision();
    {
        const FxVec3& offset = s_jgm_cylinder_offset;
        FxVec3 pos;
        pos.y = offset.y + m_bob_offset_y;
        pos.x = offset.x;
        pos.z = offset.z;
        md_cc_ac_pos_c.set_pos_relative_to_actor(pos);
    }
    md_cc_ac_pos_c.clear();
    md_cc_ac_pos_c.refresh_frame();
    m_sound_handle
            = Audio::play_long(m_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_JGM_FLY, m_cam_space_pos, 0);
    return 1;
}

s32 daJgm_c::enter_yoshi_mouth_state()
{
    m_horz_speed = 0;
    md_cc_ac_pos_c.clear();
    m_state = STATE_YOSHI_MOUTH;
    return 1;
}

static inline int is_flag_set(dActor_c* actor, u32 bit)
{
    return (actor->m_flags & bit) != 0;
}

static inline int is_being_eaten(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_A) != 0;
}

s32 daJgm_c::update_yoshi_mouth_state()
{
    if (is_in_yoshi_mouth(this)) {
        dActor_c* carrier = m_eating_player;
        s32* carrier_pos = &carrier->m_pos.x;
        m_pos.x = carrier_pos[0];
        m_pos.y = carrier_pos[1];
        m_pos.z = carrier_pos[2];
    }
    if (is_flag_set(this, ACTOR_FLAG_SPAT_OUT))
        set_state(STATE_SPIT);
    else if (!is_being_eaten(this) && !is_in_yoshi_mouth(this))
        set_state(STATE_HOVER);
    return 1;
}

s32 daJgm_c::enter_spit_state()
{
    m_flags &= ~ACTOR_FLAG_SPAT_OUT;

    m_horz_speed = m_eating_player->m_horz_speed + FX32_CONST(10);
    m_prev_angle.y = m_eating_player->m_angle.y;
    m_pos = m_eating_player->m_pos;
    m_pos.x += FX_MUL(FX_SinIdx((u16)m_prev_angle.y >> 4), JGM_SPIT_OFFSET);
    m_pos.y += FX32_CONST(80);
    m_pos.z += FX_MUL(FX_CosIdx((u16)m_prev_angle.y >> 4), JGM_SPIT_OFFSET);

    m_ang_vel_y = DEG(157.5);
    m_timer = JGM_ENTER_SPIT_STATE_TIMER_FRAMES;
    m_eating_player = 0;
    m_state = STATE_SPIT;
    return 1;
}

s32 daJgm_c::update_spit_state()
{
    m_angle.y = (short)(m_angle.y + m_ang_vel_y);
    approach_linear2(m_ang_vel_y, 0, DEG(4.21875));
    update_pos(&md_cc_ac_pos_c);
    update_wall_and_water(m_with_mesh_clsn);
    handle_player_collision();
    md_cc_ac_pos_c.clear();
    md_cc_ac_pos_c.refresh_frame();
    if (!dec_if_above0_byte(&m_timer))
        set_state(STATE_HOVER);
    return 1;
}

s32 daJgm_c::enter_fall_state()
{
    Audio::play_bank0(NCS_SE_PT_HIT_S, m_cam_space_pos);
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_horz_speed = FX32_CONST(10);
    m_speed.y = FX32_CONST(40);
    m_timer = JGM_ENTER_FALL_STATE_TIMER_FRAMES;
    m_anm_model.set_anim((BCAFile*)g_jugem_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_CONST(4);
    {
        int aim_height = on_aimed_at_with_egg();
        ParticleFx::EffectSystem::new_simple(PTCL_KNOCK_AWAY_A, m_pos.x, m_pos.y + aim_height, m_pos.z);
        int aim_height_again = on_aimed_at_with_egg();
        ParticleFx::EffectSystem::new_simple(PTCL_KNOCK_AWAY_B, m_pos.x, m_pos.y + aim_height_again, m_pos.z);
    }
    m_state = STATE_FALL;
    return 1;
}

s32 daJgm_c::update_fall_state()
{
    m_angle.x = (short)(m_angle.x - DEG(22.5));
    m_anm_model.advance();
    update_pos(&md_cc_ac_pos_c);
    d_bg_ch_actr_update_discrete_no_lava_veneer(&m_with_mesh_clsn);
    if (m_with_mesh_clsn.just_hit_ground() || !dec_if_above0_byte(&m_timer))
        die_and_drop_coins();
    return 1;
}

void daJgm_c::update_models()
{
    if (is_in_yoshi_mouth(this))
        return;

    matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = (m_pos.y + m_bob_offset_y) >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;

    if (m_state == STATE_FALL) {
        g_scratch_mtx = m_anm_model.mat4x3;
        int y1 = on_aimed_at_with_egg() >> 3;
        matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, y1, 0);
        matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_angle.x);
        int y2 = (-on_aimed_at_with_egg()) >> 3;
        matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, y2, 0);
        m_anm_model.mat4x3 = g_scratch_mtx;
    }

    m_matrix.t.x = m_pos.x >> 3;
    m_matrix.t.y = m_pos.y >> 3;
    m_matrix.t.z = m_pos.z >> 3;

    drop_shadow_rad_height(m_shadow_model, m_matrix, FX32_CONST(90), FX32_CONST(800), JGM_SHADOW_ALPHA);

    if (m_state != STATE_THROW)
        return;

    u32 t = (u32)(m_anm_model.curr_frame << 4) >> 0x10;
    if (t < JGM_THROW_BALL_FIRST_FRAME)
        return;
    if (t > JGM_THROW_RELEASE_FRAME)
        return;

    FxVec3 offset(-FX32_CONST(2), FX32_CONST(1.5), FX32_ONE);
    FxVec3 pos;

    g_scratch_mtx = m_anm_model.mat4x3;
    MTX_Concat43(&m_anm_model.data.transforms[3], &g_scratch_mtx, &g_scratch_mtx);

    m_throw_pos.x = g_scratch_mtx.t.x;
    m_throw_pos.y = g_scratch_mtx.t.y;
    m_throw_pos.z = g_scratch_mtx.t.z;

    vec3_lsl_in_place(&m_throw_pos, JGM_POS_SHIFT);
    vec3_asr(&pos, &m_throw_pos, JGM_POS_SHIFT);

    matrix4_x3_from_translation(&g_scratch_mtx, pos.x, pos.y, pos.z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle.y);
    matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, offset.x, offset.y, offset.z);

    m_model.mat4x3 = g_scratch_mtx;
}

void daJgm_c::update_wall_and_water(dBgCh_Actr& collision)
{
    FxVec3 nrm;
    FxVec3 pos;

    d_bg_ch_actr_update_discrete_no_lava_veneer(&collision);
    if (collision.is_on_wall() != 0) {
        collision.get_wall_result()->surface.copy_normal_to(nrm);
        m_turn_dir ^= 1;
    }
    pos = m_pos;
    pos.y += FX32_CONST(100);
    {
        dBgCh_Gnd rg;
        rg.set_obj_and_pos(pos, 0);
        rg.start_detecting_water();
        if (rg.detect_clsn() != 0) {
            int yy = rg.clsn_y + FX32_CONST(60);
            if (m_pos.y < yy)
                m_pos.y = yy;
        }
        rg.stop_detecting_water();
    }
}

void daJgm_c::handle_player_collision()
{
    dActor_c* other;
    int b;

    if (find_egg(md_cc_ac_pos_c) != 0) {
        Audio::play_bank0(NCS_SE_PT_HIT_S, m_cam_space_pos);
        die_and_drop_coins();
        return;
    }

    {
        unsigned int id = md_cc_ac_pos_c.other_owner;
        if (id == 0)
            return;
        other = dActor_c::find_with_id(id);
    }
    if (other == 0)
        return;

    b = (other->actor_id_value == ACTOR_PLAYER);
    if (b == 0)
        return;

    b = ((m_flags & MFLAG_YOSHI_MOUTH_A) != 0);
    if (b != 0) {
        set_state(STATE_YOSHI_MOUTH);
        return;
    }

    daPly_c* player = (daPly_c*)other;
    if ((md_cc_ac_pos_c.hit_flags & JGM_HIT_MASK) || bumped_underneath_by_player(*player) != 0
        || player->is_on_shell() != 0 || player->m_is_metal != 0) {
        Audio::play_bank0(NCS_SE_PT_HIT_S, m_cam_space_pos);
        die_and_drop_coins();
        return;
    }

    if (md_cc_ac_pos_c.hit_flags & DCC_MEGA_CHARACTER) {
        m_prev_angle.y = vec3_horz_angle(&player->m_pos, &m_pos);
        m_angle.y = (short)(m_prev_angle.y + DEG(180));
        player->inc_mega_kill_count();
        set_state(STATE_FALL);
        return;
    }

    if (jumped_on_by_player(md_cc_ac_pos_c, *player) != 0) {
        player->bounce_off(FX32_CONST(40));
        die_and_drop_coins();
        return;
    }

    if (m_state == STATE_SPIT)
        return;

    {
        FxVec3 v = m_pos;
        player->hurt(v, JGM_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
    }
}

void daJgm_c::die_and_drop_coins()
{
    FxVec3 t = m_pos;
    spawn_coins(t, JGM_NUM_COINS, FX32_CONST(3), 0);
    poof_dust();
    kill_and_track_in_death_table();
}

void daJgm_c::update_flight()
{
    daPly_c* p = closest_non_vanish_player();
    const FxVec3* target;
    int chase_range;
    if (p != 0) {
        chase_range = (create_param != 0) ? FX32_CONST(4200) : FX32_CONST(2000);
        for (;;) {
            if (vec3_horz_dist(&m_spawn_pos, &p->m_pos) < chase_range) {
                int d = m_spawn_pos.y - p->m_pos.y;
                if (d < 0)
                    d = -d;
                if (d < FX32_CONST(1500)) {
                    target = &p->m_pos;
                    break;
                }
            }
            target = &m_spawn_pos;
            break;
        }
    } else {
        target = &m_spawn_pos;
    }
    int hd = vec3_horz_dist(&m_pos, target);
    short ha = vec3_horz_angle(&m_pos, target);
    approach_linear(m_angle.y, ha, 0x5e8);
    if (m_turn_dir != 0)
        m_prev_angle.y = (short)(m_angle.y - turn_offset_from_dist(hd));
    else
        m_prev_angle.y = (short)(m_angle.y + turn_offset_from_dist(hd));
    approach_linear(m_pos.y, target->y + FX32_CONST(300), FX32_CONST(2));
    update_pos(&md_cc_ac_pos_c);
    update_wall_and_water(m_with_mesh_clsn);
}

int daJgm_c::turn_offset_from_dist(int dist)
{
    if (dist > FX32_CONST(400))
        return 0;
    int q = FX_Div(FX32_CONST(4), FX32_CONST(200));
    long long m = (long long)q * dist;
    m += FX32_CONST(0.5);
    int r = (int)(m >> 12);
    r = DEG(180) - r;
    return (short)r;
}

int daJgm_c::count_spinies()
{
    int count = 0;
    dActor_c* spiny = 0;
    do {
        spiny = dActor_c::find_with_actor_id(ACTOR_TOGEZO, spiny);
        if (spiny)
            count++;
    } while (spiny);
    return count;
}

void daJgm_c::update_hover_bob()
{
    unsigned short v = m_bob_angle;
    short s = FX_SinIdx(v >> 4);
    long long prod = (long long)s * FX32_CONST(39);
    m_bob_offset_y = (int)((prod + FX32_CONST(0.5)) >> 12);
    m_bob_angle = (short)(m_bob_angle + DEG(9.84375));
}

int daJgm_c::on_aimed_at_with_egg()
{
    return FX32_CONST(60);
}

ModelFileRef g_jugem_model_file(ASSET_JUGEM_BMD);
ModelFileRef g_paipo_model_file(ASSET_PAIPO_BMD);
ModelFileRef g_togezo_model_file(ASSET_TOGEZO_BMD);
AnimationFileRef g_jugem_wait_animation_file(ASSET_JUGEM_WAIT_BCA);
AnimationFileRef g_jugem_throw_animation_file(ASSET_JUGEM_THROW_BCA);
TexPatternFileRef g_jugem_wait_texture_sequence_file(ASSET_JUGEM_WAIT_BTP);
TexPatternFileRef g_jugem_throw_texture_sequence_file(ASSET_JUGEM_THROW_BTP);
LakituStateHandlers s_jgm_states[5] = {
    { &daJgm_c::enter_hover_state, &daJgm_c::update_hover_state },
    { &daJgm_c::enter_throw_state, &daJgm_c::update_throw_state },
    { &daJgm_c::enter_yoshi_mouth_state, &daJgm_c::update_yoshi_mouth_state },
    { &daJgm_c::enter_spit_state, &daJgm_c::update_spit_state },
    { &daJgm_c::enter_fall_state, &daJgm_c::update_fall_state },
};
FxVec3 s_jgm_cylinder_offset(0, -0x1e000, 0);

extern TexPatternFileRef* const s_jgm_tex_seq_files[2] = {
    &g_jugem_wait_texture_sequence_file,
    &g_jugem_throw_texture_sequence_file,
};
extern SharedFileRef* const s_jgm_anim_files[2] = {
    &g_jugem_wait_animation_file,
    &g_jugem_throw_animation_file,
};

int daJgm_c::on_yoshi_try_eat()
{
    return YOSHI_EAT_HOLD;
}
