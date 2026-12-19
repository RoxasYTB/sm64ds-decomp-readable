enum DAKrpaAssetId {
    ASSET_KERONPA_BMD = 0x0351
};

#include "game/actors/enemy/flame_chomp.h"
#include "game/actor/spawn_params.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/animation/bone_anim_file.h"
#include "nitro/fx/fx_types.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define KRPA_ENTER_IDLE_STATE_TIMER_FRAMES 115
#define KRPA_EXECUTE_IDLE_STATE_TIMER_FRAMES 115
#define KRPA_ENTER_KNOCKED_AWAY_STATE_TIMER_FRAMES 45

#define KRPA_SHADOW_ALPHA 15
#define KRPA_IDLE_CURVE_FRAMES 100
#define KRPA_SPIT_CURVE_FRAMES 71
#define KRPA_SPIT_FIRE_FRAME 30
#define KRPA_SHADOW_RADIUS 70

#define STATE_IDLE 0
#define STATE_SPIT 1
#define STATE_EATEN 2
#define STATE_KNOCKED_AWAY 3

#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191
#define ACTOR_KERONPA_FIRE 271

extern int g_water_height;

daKrpa_c* da_krpa_c_class_init()
{
    return new daKrpa_c();
}

extern "C" SpawnInfo<daKrpa_c> g_profile_keronpa = {
    da_krpa_c_class_init, 0x010e, 0x0081, 0x00000003, 0x00000000, 0x0002d000, 0x01000000, 0x00ed8000
};
void DaKrpaFrameController::set_frames(const u32* frame_table, u32 frame_count, u32 loop_mode)
{
    this->frame_table = frame_table;
    this->frame_count = frame_count;
    this->loop_mode = loop_mode;
    this->frame_index = 0;
}
u32 DaKrpaFrameController::next_frame()
{
    switch (this->loop_mode) {
        case 0:
            if (this->frame_index < this->frame_count)
                ++this->frame_index;
            break;
        case 1:
            ++this->frame_index;
            this->frame_index %= this->frame_count;
            break;
    }
    return this->frame_table[this->frame_index];
}

extern ModelFileRef g_keronpa_model_file;

int daKrpa_c::init_resources()
{
    FxVec3 offset;
    BMDFile* bmd = dExtSimpleModel_c::load_file(g_keronpa_model_file);
    int ground_distance;
    m_anm_model.set_file(bmd, 1, 1);
    if (!m_shadow_model.init_cylinder())
        return 0;

    offset.x = 0;
    offset.y = -FX32_CONST(50);
    offset.z = 0;
    md_cc_ac_pos_c.init(
            this, offset, FX32_CONST(50), FX32_CONST(100), DCC_CHAR_MOVEMENT | DCC_ENEMY, DCC_YOSHI_TONGUE
    );
    m_with_mesh_clsn.init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);

    m_vert_accel = 0;
    m_terminal_velocity = 0;
    change_state(STATE_IDLE);
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    m_matrix = g_identity_matrix4x3;

    dBgCh_Gnd ground;
    ground.set_obj_and_pos(m_pos, this);
    if (ground.detect_clsn())
        ground_distance = (m_pos.y - ground.clsn_y) + FX32_CONST(30);
    else
        ground_distance = FX32_CONST(500);
    m_ground_distance = ground_distance;
    update_model_and_shadow();
    return 1;
}

int daKrpa_c::behavior()
{
    execute_state();
    update_model_and_shadow();
    return 1;
}

int daKrpa_c::render()
{
    m_anm_model.render(&m_scale);
    return 1;
}

void daKrpa_c::on_pending_destroy()
{ }

int daKrpa_c::cleanup_resources()
{
    g_keronpa_model_file.release();
    return 1;
}
extern DaKrpaState s_krpa_states[];
void daKrpa_c::change_state(int state)
{
    this->m_state_methods = &s_krpa_states[state];
    this->enter_state();
}
void daKrpa_c::enter_state()
{
    da_krpa_state_method* method = &this->m_state_methods->m_init_slot;
    (this->**method)();
}
void daKrpa_c::execute_state()
{
    da_krpa_state_method* method = &this->m_state_methods->m_behavior_slot;
    (this->**method)();
}
extern const s16 s_krpa_idle_rotation_keys[2] = {
    0,
    0,
};

extern const s32 s_krpa_spit_translation_keys[1] = {
    0x0000,
};

extern const BCABoneTrack s_krpa_idle_bone_tracks[2] = {
    { { { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 } },
      { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } },
      { { 0, 0, 0 }, { 0, 1, 1 }, { 0, 0, 0 } } },
    { { { 0, 0, 99 }, { 0, 0, 99 }, { 0, 0, 99 } },
      { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } },
      { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } } },
};

extern const BCABoneTrack s_krpa_spit_bone_tracks[2] = {
    { { { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 } },
      { { 0, 1, 0 }, { 0, 0, 70 }, { 0, 0, 70 } },
      { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } } },
    { { { 0, 0, 70 }, { 0, 0, 70 }, { 0, 0, 70 } },
      { { 0, 0, 70 }, { 0, 0, 70 }, { 0, 0, 70 } },
      { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } } },
};

extern const s16 s_krpa_spit_rotation_keys[72] = {
    2,   6,    12,   20,   28,   35,   42,   47,   49,   48,   43,   32,   18,   0,    -19, -39, -59, -78,
    -96, -112, -126, -138, -148, -156, -162, -164, -163, -159, -151, -139, -123, -103, -78, 147, 226, 260,
    245, 231,  217,  204,  191,  178,  166,  154,  143,  132,  122,  112,  102,  93,   85,  76,  68,  61,
    54,  47,   41,   36,   30,   26,   21,   17,   13,   10,   8,    5,    3,    2,    1,   0,   0,   0,
};

extern const s32 s_krpa_scale_translation_keys[272] = {
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x0000, 0x07a7, 0x06b5, 0x05ce, 0x04f5, 0x0429, 0x036c, 0x02bf, 0x0222, 0x0197, 0x011f,
    0x00ba, 0x006a, 0x0030, 0x000c, 0x0000, 0x000c, 0x0030, 0x006a, 0x00ba, 0x011f, 0x0197, 0x0222, 0x02bf,
    0x036c, 0x0429, 0x04f5, 0x05ce, 0x06b5, 0x07a7, 0x08a4, 0x09ab, 0x0aba, 0x0bd2, 0x0cf0, 0x0e14, 0x0f3e,
    0x106b, 0x119b, 0x12cd, 0x1400, 0x1533, 0x1665, 0x1795, 0x18c2, 0x19ec, 0x1b10, 0x1c2e, 0x1d46, 0x1e55,
    0x1f5c, 0x2059, 0x214b, 0x2232, 0x230b, 0x23d7, 0x2494, 0x2541, 0x25de, 0x2669, 0x26e1, 0x2746, 0x2796,
    0x27d0, 0x27f4, 0x2800, 0x27f4, 0x27d0, 0x2796, 0x2746, 0x26e1, 0x2669, 0x25de, 0x2541, 0x2494, 0x23d7,
    0x230b, 0x2232, 0x214b, 0x2059, 0x1f5c, 0x1e55, 0x1d46, 0x1c2e, 0x1b10, 0x19ec, 0x18c2, 0x1795, 0x1665,
    0x1533, 0x1400, 0x12cd, 0x119b, 0x106b, 0x0f3e, 0x0e14, 0x0cf0, 0x0bd2, 0x0aba, 0x09ab, 0x08a4,
};

BCAFile s_krpa_idle_animation = {
    { 2, 0 },
    100,
    0,
    { 0, 0, 0 },
    (s32*)(s_krpa_scale_translation_keys + 71),
    (s16*)s_krpa_idle_rotation_keys,
    (s32*)(s_krpa_scale_translation_keys + 171),
    (BCABoneTrack*)s_krpa_idle_bone_tracks,
};
BCAFile s_krpa_spit_animation = {
    { 2, 0 },
    70,
    0,
    { 0, 0, 0 },
    (s32*)s_krpa_scale_translation_keys,
    (s16*)s_krpa_spit_rotation_keys,
    (s32*)s_krpa_spit_translation_keys,
    (BCABoneTrack*)s_krpa_spit_bone_tracks,
};
extern const u32 s_krpa_spit_scale_curve[] = {
    0x1007, 0x100b, 0x1012, 0x101e, 0x1036, 0x105d, 0x1098, 0x10eb, 0x115c, 0x11ee, 0x1379, 0x1638,
    0x1948, 0x1bc6, 0x1ccd, 0x1c7c, 0x1bc4, 0x1af7, 0x1b5b, 0x1bc9, 0x1c3b, 0x1cad, 0x1d1a, 0x1d7b,
    0x1dcc, 0x1e08, 0x1e29, 0x1e2b, 0x1e07, 0x1dba, 0x1d3d, 0x1c8b, 0x1ba0, 0x118e, 0x800,  0x804,
    0x811,  0x826,  0x842,  0x866,  0x88f,  0x8bf,  0x8f5,  0x92f,  0x96e,  0x9b2,  0x9f9,  0xa43,
    0xa8f,  0xade,  0xb2f,  0xb81,  0xbd3,  0xc26,  0xc79,  0xccb,  0xd1c,  0xd6b,  0xdb8,  0xe03,
    0xe4a,  0xe8e,  0xece,  0xf09,  0xf3f,  0xf70,  0xf9a,  0xfbf,  0xfdc,  0xff2,  0x1000,
};
extern const u32 s_krpa_idle_scale_curve[] = {
    0x1001, 0x1003, 0x1006, 0x100b, 0x1011, 0x1018, 0x1021, 0x102a, 0x1035, 0x1040, 0x104c, 0x1059, 0x1067,
    0x1076, 0x1085, 0x1094, 0x10a5, 0x10b6, 0x10c7, 0x10d8, 0x10ea, 0x10fc, 0x110e, 0x1121, 0x1133, 0x1146,
    0x1158, 0x116a, 0x117c, 0x118e, 0x11a0, 0x11b1, 0x11c2, 0x11d2, 0x11e2, 0x11f1, 0x11ff, 0x120d, 0x121a,
    0x1227, 0x1232, 0x123c, 0x1246, 0x124e, 0x1255, 0x125b, 0x1260, 0x1264, 0x1266, 0x1266, 0x1266, 0x1264,
    0x1260, 0x125b, 0x1255, 0x124e, 0x1246, 0x123c, 0x1232, 0x1227, 0x121a, 0x120d, 0x11ff, 0x11f1, 0x11e2,
    0x11d2, 0x11c2, 0x11b1, 0x11a0, 0x118e, 0x117c, 0x116a, 0x1158, 0x1146, 0x1133, 0x1121, 0x110e, 0x10fc,
    0x10ea, 0x10d8, 0x10c7, 0x10b6, 0x10a5, 0x1094, 0x1085, 0x1076, 0x1067, 0x1059, 0x104c, 0x1040, 0x1035,
    0x102a, 0x1021, 0x1018, 0x1011, 0x100b, 0x1006, 0x1003, 0x1001, 0x1000,
};

int daKrpa_c::enter_idle()
{
    this->m_anm_model.set_anim(&s_krpa_idle_animation, ANIM_LOOP, FX32_ONE, 0);
    this->m_frame_controller.set_frames(s_krpa_idle_scale_curve, KRPA_IDLE_CURVE_FRAMES, 1);
    this->m_state_timer = KRPA_ENTER_IDLE_STATE_TIMER_FRAMES;
    this->m_state_index = STATE_IDLE;
    return 1;
}
int daKrpa_c::execute_idle()
{
    if (this->m_player) {
        if (this->m_pos.y > g_water_height) {
            if (dec_if_above0_byte(&this->m_state_timer) == 0)
                this->change_state(STATE_SPIT);
        }
    } else {
        this->m_state_timer = KRPA_EXECUTE_IDLE_STATE_TIMER_FRAMES;
    }
    this->m_anm_model.advance();
    u32 frame = this->m_frame_controller.next_frame();
    this->m_scale.x = frame;
    this->m_scale.y = frame;
    this->m_scale.z = frame;
    this->track_closest_player();
    this->handle_player_hit();
    this->md_cc_ac_pos_c.clear();
    this->md_cc_ac_pos_c.refresh_frame();
    return 1;
}
int daKrpa_c::enter_spit()
{
    this->m_anm_model.set_anim(&s_krpa_spit_animation, ANIM_PLAY_ONCE, FX32_ONE, 0);
    this->m_frame_controller.set_frames(s_krpa_spit_scale_curve, KRPA_SPIT_CURVE_FRAMES, 0);
    this->m_state_index = STATE_SPIT;
    return 1;
}
int daKrpa_c::execute_spit()
{
    if (this->m_frame_controller.frame_index == KRPA_SPIT_FIRE_FRAME) {
        FxVec3 fire_pos;
        int cosv = FX_CosIdx((u16)this->m_angle.y >> 4);
        int sinv = FX_SinIdx((u16)this->m_angle.y >> 4);
        int off_z = FX_MUL(cosv, FX32_CONST(80));
        int off_x = FX_MUL(sinv, FX32_CONST(80));
        int x = this->m_pos.x + off_x;
        int z = this->m_pos.z + off_z;
        int y = this->m_pos.y - FX32_CONST(41);
        fire_pos.x = x;
        fire_pos.z = z;
        fire_pos.y = y;
        dActor_c::spawn(ACTOR_KERONPA_FIRE, 0, fire_pos, &this->m_angle, this->m_area_id, -1);
        play_bank3_sound_at(NCS_SE_SCT_SPK_FIRE, &this->m_cam_space_pos);
    }
    if (this->m_frame_controller.frame_index == this->m_frame_controller.frame_count)
        this->change_state(STATE_IDLE);
    this->m_anm_model.advance();
    u32 frame = this->m_frame_controller.next_frame();
    this->m_scale.x = frame;
    this->m_scale.y = frame;
    this->m_scale.z = frame;
    this->track_closest_player();
    this->handle_player_hit();
    this->md_cc_ac_pos_c.clear();
    this->md_cc_ac_pos_c.refresh_frame();
    return 1;
}
int daKrpa_c::enter_eaten()
{
    this->md_cc_ac_pos_c.clear();
    this->m_state_index = STATE_EATEN;
    return 1;
}
int daKrpa_c::execute_eaten()
{
    int flags = this->m_flags;
    int blocked = (flags & MFLAG_YOSHI_MOUTH_A) != 0;
    if (!blocked) {
        blocked = (flags & MFLAG_YOSHI_MOUTH_B) != 0;
        if (!blocked) {
            this->poof_dust();
            this->mark_for_destruction();
        }
    }
    return 1;
}
int daKrpa_c::enter_knocked_away()
{
    Audio::play_bank0(NCS_SE_PT_HIT_S, this->m_cam_space_pos);
    this->m_flags &= ~MFLAG_CLIP_BEHAVIOR;
    this->m_vert_accel = -FX32_CONST(2);
    this->m_terminal_velocity = -FX32_CONST(60);
    this->m_horz_speed = FX32_CONST(10);
    this->m_speed.y = FX32_CONST(40);
    this->m_scale.x = FX32_ONE;
    this->m_scale.y = FX32_ONE;
    this->m_scale.z = FX32_ONE;
    this->m_state_timer = KRPA_ENTER_KNOCKED_AWAY_STATE_TIMER_FRAMES;
    this->m_anm_model.set_anim(&s_krpa_idle_animation, ANIM_LOOP, FX32_ONE, 0);
    ParticleFx::EffectSystem::new_simple(PTCL_KNOCK_AWAY_A, this->m_pos.x, this->m_pos.y, this->m_pos.z);
    ParticleFx::EffectSystem::new_simple(PTCL_KNOCK_AWAY_B, this->m_pos.x, this->m_pos.y, this->m_pos.z);
    this->m_state_index = STATE_KNOCKED_AWAY;
    return 1;
}

int daKrpa_c::execute_knocked_away()
{
    this->m_angle.x = this->m_angle.x - DEG(22.5);
    this->m_anm_model.advance();
    this->update_pos(&this->md_cc_ac_pos_c);
    d_bg_ch_actr_update_discrete_no_lava_veneer(&this->m_with_mesh_clsn);
    if (this->m_with_mesh_clsn.just_hit_ground() || dec_if_above0_byte(&this->m_state_timer) == 0) {
        this->poof_dust();
        this->mark_for_destruction();
    }
    return 1;
}
void daKrpa_c::update_model_and_shadow()
{
    if (this->m_state_index == STATE_KNOCKED_AWAY) {
        matrix4_x3_from_rotation_xyz_ext(
                &this->m_anm_model.mat4x3, this->m_angle.x, this->m_angle.y, this->m_angle.z
        );
    } else {
        matrix4_x3_from_rotation_y(&this->m_anm_model.mat4x3, this->m_angle.y);
    }
    this->m_anm_model.mat4x3.t.x = this->m_pos.x >> 3;
    this->m_anm_model.mat4x3.t.y = this->m_pos.y >> 3;
    this->m_anm_model.mat4x3.t.z = this->m_pos.z >> 3;
    this->m_matrix.t.x = this->m_pos.x >> 3;
    this->m_matrix.t.y = this->m_pos.y >> 3;
    this->m_matrix.t.z = this->m_pos.z >> 3;
    drop_shadow_rad_height(
            this->m_shadow_model,
            this->m_matrix,
            this->m_scale.x * KRPA_SHADOW_RADIUS,
            this->m_ground_distance,
            KRPA_SHADOW_ALPHA
    );
}

void daKrpa_c::track_closest_player()
{
    daPly_c* player = this->closest_non_vanish_player();
    if (!player) {
        this->m_player = 0;
        return;
    }
    if (vec3_dist(&this->m_pos, &player->m_pos) >= FX32_CONST(700)) {
        this->m_player = 0;
        return;
    }
    this->m_player = player;
    approach_linear(this->m_angle.y, vec3_horz_angle(&this->m_pos, &player->m_pos), DEG(11.25));
}
static inline int is_being_eaten(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_A) != 0;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

void daKrpa_c::handle_player_hit()
{
    u32 id = this->md_cc_ac_pos_c.other_owner;
    if (id == 0)
        return;
    dActor_c* found = dActor_c::find_with_id(id);
    if (found == 0)
        return;
    if (!is_player_actor(found))
        return;
    daPly_c* player = (daPly_c*)found;
    if (is_being_eaten(this)) {
        this->change_state(STATE_EATEN);
        return;
    }
    if ((this->md_cc_ac_pos_c.hit_flags & DCC_MEGA_CHARACTER) == 0)
        return;
    this->m_prev_angle.y = vec3_horz_angle(&player->m_pos, &this->m_pos);
    this->m_angle.y = (short)(this->m_prev_angle.y + DEG(180));
    player->inc_mega_kill_count();
    this->change_state(STATE_KNOCKED_AWAY);
}

int daKrpa_c::on_yoshi_try_eat()
{
    return YOSHI_EAT_FIRE;
}

ModelFileRef g_keronpa_model_file(ASSET_KERONPA_BMD);
DaKrpaState s_krpa_states[4] = {
    { (da_krpa_state_method)&daKrpa_c::enter_idle, (da_krpa_state_method)&daKrpa_c::execute_idle },
    { (da_krpa_state_method)&daKrpa_c::enter_spit, (da_krpa_state_method)&daKrpa_c::execute_spit },
    { (da_krpa_state_method)&daKrpa_c::enter_eaten, (da_krpa_state_method)&daKrpa_c::execute_eaten },
    { (da_krpa_state_method)&daKrpa_c::enter_knocked_away,
      (da_krpa_state_method)&daKrpa_c::execute_knocked_away },
};
