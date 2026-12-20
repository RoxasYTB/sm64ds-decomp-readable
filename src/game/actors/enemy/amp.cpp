#include "game/game_common.h"
#include "game/actors/enemy/amp.h"
#include "nitro/fx/fx_types.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/approach.h"
#include "audio/sound_player.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/player/player_actor.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define STATE_COOLDOWN 0
#define STATE_ACTIVE 1
#define STATE_DEFEATED 2

#define MFLAG_CLIP_BEHAVIOR 0x1

#define ACTOR_PLAYER 191

#define BRQ_NUM_ANIMS 2
#define BRQ_COOLDOWN_FRAMES 60
#define BRQ_START_FRAMES 15
#define BRQ_DEFEAT_FRAMES 45
#define BRQ_TURN_TARGET 1000
#define BRQ_TURN_STEP 20
#define BRQ_SCALE_PULSE 0x555
#define BRQ_SHADOW_ALPHA 0xf

extern signed char g_current_sublevel;

enum DaBrqCAssetId {
    ASSET_BIRIKYU_BMD = 0x02b1,
    ASSET_BIRIKYU_ELEC_BCA = 0x02b2,
    ASSET_BIRIKYU_ELEC_BMD = 0x02b3,
    ASSET_BIRIKYU_ELEC_BTP = 0x02b4,
    ASSET_BIRIKYU_ELEC_STOP_BCA = 0x02b5
};

ModelFileRef g_birikyu_model_file(ASSET_BIRIKYU_BMD);
ModelFileRef g_birikyu_elec_model_file(ASSET_BIRIKYU_ELEC_BMD);
AnimationFileRef g_birikyu_elec_animation_file(ASSET_BIRIKYU_ELEC_BCA);
AnimationFileRef g_birikyu_elec_stop_animation_file(ASSET_BIRIKYU_ELEC_STOP_BCA);
TexPatternFileRef g_birikyu_elec_texture_sequence_file(ASSET_BIRIKYU_ELEC_BTP);

daBrq_c::MachineState s_brq_states[3] = {
    { &daBrq_c::enter_cooldown_state, &daBrq_c::update_cooldown_state },
    { &daBrq_c::enter_active_state, &daBrq_c::update_active_state },
    { &daBrq_c::enter_defeated_state, &daBrq_c::update_defeated_state },
};

FxVec3 s_brq_cylinder_offset(0, -0x28000, 0);

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

daBrq_c* da_brq_c_class_init()
{
    return new daBrq_c();
}

extern "C" SpawnInfo<daBrq_c> g_profile_birikyu
        = { da_brq_c_class_init, 0x010a, 0x007d, 0x00000003, 0, 0x00028000, 0x01000000, 0x00a28000 };

extern const fx32 s_brq_elec_tex_scale_keys[1] = { 0x1000 };
extern const fx32 s_brq_elec_tex_translation_keys[1] = { 0 };
extern char s_brq_elec_tex_material_name[16];
extern const BtaMaterialRecord s_brq_elec_tex_materials[1] = {
    { 0xffff, 0, (char*)s_brq_elec_tex_material_name, { 1, 0 }, { 1, 0 }, { 60, 0 }, { 1, 0 }, { 1, 0 } },
};
extern const u16 s_brq_elec_tex_rotation_keys[60] = {
    0x0044, 0x0089, 0x00cd, 0x0111, 0x0155, 0x019a, 0x01de, 0x0222, 0x0266, 0x02ab, 0x02ef, 0x0333,
    0x0377, 0x03bc, 0x0400, 0x0444, 0x0489, 0x04cd, 0x0511, 0x0555, 0x059a, 0x05de, 0x0622, 0x0666,
    0x06ab, 0x06ef, 0x0733, 0x0777, 0x07bc, 0x0800, 0xf844, 0xf889, 0xf8cd, 0xf911, 0xf955, 0xf99a,
    0xf9de, 0xfa22, 0xfa66, 0xfaab, 0xfaef, 0xfb33, 0xfb77, 0xfbbc, 0xfc00, 0xfc44, 0xfc89, 0xfccd,
    0xfd11, 0xfd55, 0xfd9a, 0xfdde, 0xfe22, 0xfe66, 0xfeab, 0xfeef, 0xff33, 0xff77, 0xffbc, 0x0000,
};

extern SharedFileRef* const s_brq_anim_files[2] = {
    &g_birikyu_elec_animation_file,
    &g_birikyu_elec_stop_animation_file,
};
extern char s_brq_elec_tex_material_name[16] = "mat_bilikyu2";
BTAFile s_brq_elec_tex_animation = {
    60,
    0,
    (fx32*)s_brq_elec_tex_scale_keys,
    (u16*)s_brq_elec_tex_rotation_keys,
    (fx32*)s_brq_elec_tex_translation_keys,
    1,
    0,
    (BtaMaterialRecord*)s_brq_elec_tex_materials,
};

int daBrq_c::init_resources()
{
    BMDFile* bmd;
    bmd = dExtSimpleModel_c::load_file(g_birikyu_model_file);
    m_anm_model.set_file(bmd, 1, 1);
    bmd = dExtSimpleModel_c::load_file(g_birikyu_elec_model_file);
    m_model.set_file(bmd, 1, 1);

    int i;
    for (i = 0; i < BRQ_NUM_ANIMS; i++) {
        dExtFrameCtrl_c::load_file(*s_brq_anim_files[i]);
    }

    BMDFile* bmd2 = (BMDFile*)g_birikyu_elec_model_file.file_ptr;
    BTPFile* btp = dExtAnmTexPat_c::load_file(g_birikyu_elec_texture_sequence_file);
    dExtAnmTexPat_c::prepare(*bmd2, *btp);

    bmd2 = (BMDFile*)g_birikyu_elec_model_file.file_ptr;
    dExtAnmTexSRT_c::prepare(*bmd2, s_brq_elec_tex_animation);

    if (!m_shadow_model.init_cylinder())
        return 0;

    if ((unsigned char)((create_param >> 1) & 1)) {
        set_ranges(0, FX32_CONST(525), FX32_CONST(4096), FX32_CONST(2600));
    } else {
        set_ranges(0, FX32_CONST(705), FX32_CONST(4096), FX32_CONST(2600));
    }

    md_cc_ac_pos_c.init(
            this,
            s_brq_cylinder_offset,
            FX32_CONST(45),
            FX32_CONST(80),
            DCC_CHAR_MOVEMENT | DCC_ENEMY,
            DCC_YOSHI_TONGUE
    );
    m_with_mesh_clsn.init(this, FX32_CONST(45), FX32_CONST(45), 0, 0);

    m_vert_accel = 0;
    m_terminal_velocity = 0;
    set_state(STATE_ACTIVE);

    m_mat4_x3 = g_identity_matrix4x3;

    update_model_transform();
    return 1;
}

int daBrq_c::behavior()
{
    update_state();
    m_cylinder_offset.y += s_brq_cylinder_offset.y;
    md_cc_ac_pos_c.set_pos_relative_to_actor(m_cylinder_offset);
    md_cc_ac_pos_c.clear();
    md_cc_ac_pos_c.refresh_frame();
    update_model_transform();
    return 1;
}

int daBrq_c::render()
{
    m_anm_model.render(0);

    if (m_state != STATE_COOLDOWN && m_state != STATE_DEFEATED) {
        m_texture_sequence.refresh_frame(m_model.data);
        m_texture_transformer.refresh_frame(m_model.data);
        m_model.render(&m_scale);
    }

    return 1;
}

void daBrq_c::on_pending_destroy()
{ }

int daBrq_c::cleanup_resources()
{
    g_birikyu_model_file.release();
    g_birikyu_elec_model_file.release();

    int i = 0;
    do {
        s_brq_anim_files[i]->release();
        i++;
    } while (i < BRQ_NUM_ANIMS);

    g_birikyu_elec_texture_sequence_file.release();
    return 1;
}

void daBrq_c::set_state(s32 state)
{
    m_state_handlers = &s_brq_states[state];
    enter_state();
}

void daBrq_c::enter_state()
{
    state_fn* handler = &m_state_handlers->enter;
    (this->**handler)();
}

void daBrq_c::update_state()
{
    state_fn* handler = &m_state_handlers->update;
    (this->**handler)();
}

s32 daBrq_c::enter_cooldown_state()
{
    m_anm_model.set_anim((BCAFile*)g_birikyu_elec_stop_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    m_state_timer = BRQ_COOLDOWN_FRAMES;
    m_state = STATE_COOLDOWN;
    return 1;
}

s32 daBrq_c::update_cooldown_state()
{
    m_anm_model.advance();
    unsigned char time_left = dec_if_above0_byte(&m_state_timer);
    if (time_left == 0) {
        set_state(STATE_ACTIVE);
    }
    return 1;
}

s32 daBrq_c::enter_active_state()
{
    m_anm_model.set_anim((BCAFile*)g_birikyu_elec_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_ONE;
    m_texture_sequence.set_file(
            *(BTPFile*)g_birikyu_elec_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
    );
    m_texture_sequence.speed = FX32_ONE;
    m_texture_transformer.set_file(s_brq_elec_tex_animation, ANIM_LOOP, FX32_ONE, 0);
    m_texture_transformer.speed = FX32_CONST(2);
    m_state_timer = BRQ_START_FRAMES;
    m_turn_speed = 0;
    m_spin_angle = 0;
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    m_state = STATE_ACTIVE;
    return 1;
}

s32 daBrq_c::update_active_state()
{
    approach_linear(m_turn_speed, BRQ_TURN_TARGET, BRQ_TURN_STEP);

    if ((u8)(create_param & 1)) {
        m_prev_angle.y = m_prev_angle.y + m_turn_speed;
    } else {
        m_prev_angle.y = m_prev_angle.y - m_turn_speed;
    }

    m_orbit_angle = m_orbit_angle + DEG(14.0625);

    int orbit_radius = (u8)(create_param >> 1 & 1) ? FX32_CONST(180.0) : FX32_CONST(360.0);

    m_orbit_center = m_pos;

    m_cylinder_offset.x = FX_MUL(orbit_radius, FX_SinIdx((u16)m_prev_angle.y >> 4));
    m_cylinder_offset.y = FX_MUL(FX32_CONST(20), FX_SinIdx((u16)m_orbit_angle >> 4));
    m_cylinder_offset.z = FX_MUL(orbit_radius, FX_CosIdx((u16)m_prev_angle.y >> 4));

    VEC_Add(&m_orbit_center, &m_cylinder_offset, &m_orbit_center);

    m_spin_angle = m_spin_angle + DEG(90);

    int scale = FX_MUL(BRQ_SCALE_PULSE, FX_SinIdx((u16)m_spin_angle >> 4)) + FX32_CONST(0.5);
    m_scale.x = scale;
    m_scale.y = scale;
    m_scale.z = scale;

    m_anm_model.advance();
    m_texture_sequence.advance();
    m_texture_transformer.advance();

    m_sound_handle
            = Audio::play_long(m_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_BRI_SPARK, m_cam_space_pos, 0);

    if (dec_if_above0_byte(&m_state_timer) == 0) {
        handle_player_collision();
    }
    return 1;
}

s32 daBrq_c::enter_defeated_state()
{
    Audio::play_bank0(NCS_SE_PT_HIT_S, m_cam_space_pos);
    m_flags &= ~MFLAG_CLIP_BEHAVIOR;
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_pos.x = m_orbit_center.x;
    m_pos.y = m_orbit_center.y;
    m_pos.z = m_orbit_center.z;
    m_horz_speed = FX32_CONST(10);
    m_speed.y = FX32_CONST(40);
    m_state_timer = BRQ_DEFEAT_FRAMES;
    m_anm_model.set_anim((BCAFile*)g_birikyu_elec_stop_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    ParticleFx::EffectSystem::new_simple(PTCL_KNOCK_AWAY_A, m_pos.x, m_pos.y, m_pos.z);
    ParticleFx::EffectSystem::new_simple(PTCL_KNOCK_AWAY_B, m_pos.x, m_pos.y, m_pos.z);
    m_state = STATE_DEFEATED;
    return 1;
}

s32 daBrq_c::update_defeated_state()
{
    m_angle.x = (m_angle.x - DEG(22.5));
    m_anm_model.advance();
    update_pos(&md_cc_ac_pos_c);
    d_bg_ch_actr_update_discrete_no_lava_veneer(&m_with_mesh_clsn);

    if (m_with_mesh_clsn.just_hit_ground() != 0 || dec_if_above0_byte(&m_state_timer) == 0) {
        poof_dust();
        mark_for_destruction();
    }
    return 1;
}

void daBrq_c::update_model_transform()
{
    int shadow_depth;

    if (m_state == STATE_DEFEATED) {
        matrix4_x3_from_rotation_xyz_ext(&m_anm_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
        m_anm_model.mat4x3.t.x = m_pos.x >> 3;
        m_anm_model.mat4x3.t.y = m_pos.y >> 3;
        m_anm_model.mat4x3.t.z = m_pos.z >> 3;
        m_mat4_x3.t.x = m_pos.x >> 3;
        m_mat4_x3.t.y = m_pos.y >> 3;
        m_mat4_x3.t.z = m_pos.z >> 3;
    } else {
        m_anm_model.mat4x3.t.x = m_orbit_center.x >> 3;
        m_anm_model.mat4x3.t.y = m_orbit_center.y >> 3;
        m_anm_model.mat4x3.t.z = m_orbit_center.z >> 3;
        m_model.mat4x3 = m_anm_model.mat4x3;
        m_mat4_x3.t.x = m_orbit_center.x >> 3;
        m_mat4_x3.t.y = m_orbit_center.y >> 3;
        m_mat4_x3.t.z = m_orbit_center.z >> 3;
    }

    shadow_depth = FX32_CONST(500);
    if (g_current_sublevel == SUBLEVEL_DESERT_PY) {
        FxVec3 pos;
        int y;
        pos.x = m_pos.x;
        y = m_pos.y;
        pos.y = y;
        pos.z = m_pos.z;
        pos.y = y - FX32_CONST(10);
        dBgCh_Gnd ground;
        ground.set_obj_and_pos(pos, 0);
        if (ground.detect_clsn() != 0) {
            shadow_depth = (m_pos.y - ground.clsn_y) + FX32_CONST(40);
        }
    }

    drop_shadow_rad_height(m_shadow_model, m_mat4_x3, FX32_CONST(90), shadow_depth, BRQ_SHADOW_ALPHA);
}

s32 daBrq_c::handle_player_collision()
{
    u32 id = md_cc_ac_pos_c.other_owner;
    if (id == 0)
        return 0;

    dActor_c* other = dActor_c::find_with_id(id);
    if (other == 0 || !is_player_actor(other))
        return 0;

    daPly_c* player = (daPly_c*)other;
    if (player->m_is_vanish != 0)
        return 0;

    if (md_cc_ac_pos_c.hit_flags & DCC_MEGA_CHARACTER) {
        m_prev_angle.y = vec3_horz_angle(&player->m_pos, &m_pos);
        m_angle.y = (m_prev_angle.y + DEG(180));
        player->inc_mega_kill_count();
        set_state(STATE_DEFEATED);
    } else {
        if (player->shock(1) != 0)
            set_state(STATE_COOLDOWN);
    }
    return 1;
}
