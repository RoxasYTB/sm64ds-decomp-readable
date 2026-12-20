enum DaKpaCAssetId {
    ASSET_KOOPA_DAMAGE_BCA = 0x035f,
    ASSET_KOOPA_DAMAGE2_ED_BCA = 0x0360,
    ASSET_KOOPA_DAMAGE2_ED_BTP = 0x0361,
    ASSET_KOOPA_DAMAGE2_ST_BCA = 0x0362,
    ASSET_KOOPA_DAMAGE2_ST_BTP = 0x0363,
    ASSET_KOOPA_DEAD_BCA = 0x0364,
    ASSET_KOOPA_DEAD_BTP = 0x0365,
    ASSET_KOOPA_DEAD_ED_BCA = 0x0366,
    ASSET_KOOPA_DEAD_ST_BCA = 0x0367,
    ASSET_KOOPA_DUSH_BCA = 0x0368,
    ASSET_KOOPA_DUSH_ED_BCA = 0x0369,
    ASSET_KOOPA_DUSH_ST_BCA = 0x036a,
    ASSET_KOOPA_FIRE_BCA = 0x036b,
    ASSET_KOOPA_FIRE2_BCA = 0x036c,
    ASSET_KOOPA_FIRE3_BCA = 0x036d,
    ASSET_KOOPA_FIRE3_ED_BCA = 0x036e,
    ASSET_KOOPA_FIRE3_ST_BCA = 0x036f,
    ASSET_KOOPA_FIRE_ED_BCA = 0x0370,
    ASSET_KOOPA_FIRE_ST_BCA = 0x0371,
    ASSET_KOOPA_HOLD_BCA = 0x0372,
    ASSET_KOOPA_HOLD_BTP = 0x0373,
    ASSET_KOOPA_HOLD_ST_BCA = 0x0374,
    ASSET_KOOPA_JUMP1_BCA = 0x0375,
    ASSET_KOOPA_JUMP2_BCA = 0x0376,
    ASSET_KOOPA_MODEL_BMD = 0x0377,
    ASSET_KOOPA_STAND_UP_BCA = 0x0378,
    ASSET_KOOPA_STRETCH_BCA = 0x0379,
    ASSET_KOOPA_THROW_BCA = 0x037a,
    ASSET_KOOPA_THROW_BTP = 0x037b,
    ASSET_KOOPA_VEXING_BCA = 0x037c,
    ASSET_KOOPA_WAIT_BTP = 0x037d,
    ASSET_KOOPA_WAIT1_BCA = 0x037e,
    ASSET_KOOPA_WALK_BCA = 0x037f,
    ASSET_KOOPA_WALK_ED_BCA = 0x0380,
    ASSET_KOOPA_WALK_ST_BCA = 0x0381
};

#include "game/game_common.h"
#include "game/actors/boss/bowser.h"
#include "game/actors/boss/bowser_tail.h"
#include "game/actor/spawn_params.h"
#include "game/actors/boss/bowser_fire.h"
#include "game/actors/boss/bowser_fire_sea_arena.h"
#include "game/actors/enemy/spike_bomb.h"
#include "game/player/player_actor.h"
#include "game/actors/item/key.h"
#include "base_types.h"
#include "game/game_decls.h"
#include "game/camera/camera.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/actor/game_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/animation/frame_control.h"
#include "audio/sound_player.h"
#include "menu/message/message_screen.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/approach.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"
#include "game/player/player_dialog_ids.h"

#define KPA_TURN_FROM_EDGE_FRAMES 0x3e
#define KPA_PTCL_DEFEAT_TWIRL 0x99
#define KPA_TWIRL_FADE_STEP 2
#define KPA_ENDING_FADE_STEP 4
#define KPA_BOUNCE_PERCENT 60

#define KPA_HURT_DAMAGE 2

#define KPA_ACT_COOLDOWN_TIMER_FRAMES_LIMIT 30
#define KPA_ACT_THROWN_TIMER_FRAMES_LIMIT 2
#define KPA_UPDATE_INTRO_CAMERA_CUTSCENE_TIMER_FRAMES_LIMIT 30

#define KPA_VARIANT_ID_PARAM_MASK 3

#define KPA_NUM_ANIMATION_FILES 28
#define KPA_NUM_TEXTURE_SEQUENCE_FILES 6
#define KPA_CHANCE_DIVISOR 10
#define KPA_VANISH_CHANCE_START 5
#define KPA_VANISH_CHANCE_REDUCED 3
#define KPA_HOLD_FRAMES 150
#define KPA_MAX_FIREBALL_SHOTS 3
#define KPA_HEALTH_FULL_SPEED 2
#define KPA_SOUND_BANK 3
#define KPA_TALK_CAMERA_HOLD_SCRIPT 2
#define KPA_FOOT_A 1
#define KPA_FOOT_B 2
#define KPA_FOOT_B_JOINT 3
#define KPA_FOOT_A_JOINT 6
#define KPA_DIST_UNKNOWN 0x7fffffff
#define KPA_INTRO_MSG_OFFSET 0xc8
#define KPA_WALK_STEP_LOOK_DOWN 3
#define KPA_WALK_STEPS_SLOW_GAIT 2
#define KPA_BREATH_STEPS 5
#define KPA_FIRE_PERIOD 5
#define KPA_SKY_FIRE_START_FRAME 0xf
#define KPA_SKY_FIRE_END_FRAME 0x14
#define KPA_FIRE_ROW_SHIFT 10
#define KPA_FIRE_PARAM_AIMED 0x11
#define KPA_DAMAGE_FALL_STEPS 3
#define KPA_JUMP_RELEASE_FRAME 0x20
#define KPA_LOW_HEALTH 4
#define KPA_FLOOR_FIRE_FRAME 5
#define KPA_CHARGE_MAX_STEPS 0xa
#define KPA_CHARGE_MIN_STEPS 2
#define KPA_CHARGE_SETTLE_FRAMES_SKY 10
#define KPA_CHARGE_SETTLE_FRAMES 30
#define KPA_DAMAGE_WAIT_STEP 2
#define KPA_SWING_TO_THROW 70
#define KPA_SWING_RANGE 6000
#define KPA_FAST_THROW_SPEED 0x2d
#define KPA_FAST_THROW_BOOST 25
#define KPA_TILT_ROW_SHORTS 3
#define KPA_COND_FACING_MASK 0xff
#define KPA_FIRE_ST_ROW_FIRST_FRAME 0x31
#define KPA_FIRE_ROW_OFFSET 0xb
#define KPA_OPACITY_STEP 0x14

#define KPA_POS_SHIFT 3
#define KPA_OPACITY_FULL 0xff

#define BOWSER_TALK_STEP_START    0
#define BOWSER_TALK_STEP_MESSAGE  1
#define BOWSER_TALK_STEP_WAIT_END 2

#define HOLD_STEP_GRAB  0
#define HOLD_STEP_ANIM  1
#define HOLD_STEP_SWING 2

#define KPA_POLYGON_ID 0x16
#define KPA_TAIL_SPAWN_OFFSET 0x8c
#define KPA_SKY_FIRE_MOUTH_OFFSET 0xc8
#define KPA_FLOOR_FIRE_MOUTH_OFFSET 0xe8
#define KPA_INTRO_CAM_LOOK_OFFSET 0xc0
#define KPA_HELD_OFFSET 0xa0
#define KPA_ARENA_RADIUS 3800
#define KPA_FAINT_OPACITY 8
#define KPA_TOTAL_STARS 150
#define KPA_MSG_DEFEATED_DARK_WORLD 0xcd
#define KPA_MSG_DEFEATED_OTHER 0xcf
#define KPA_MSG_LAST_STAR 0xd1
#define KPA_MSG_LAST_STAR_ALL_STARS 0xd2
#define KPA_MAX_BOUNCE_EFFECTS 4

#define KPA_SHADOW_ALPHA 15

#define TELEPORT_STEP_FADE_OUT 0
#define TELEPORT_STEP_DASH 1
#define TELEPORT_STEP_FADE_IN 2

#define SKY_FIRE_STEP_START 0
#define SKY_FIRE_STEP_BREATHE 1
#define SKY_FIRE_STEP_END 2
#define SKY_FIRE_STEP_DONE 3

#define CHARGE_STEP_START 0
#define CHARGE_STEP_DASH 1
#define CHARGE_STEP_SETTLE 2
#define CHARGE_STEP_BRAKE 3

#define JUMP_ON_STEP_WAIT 0
#define JUMP_ON_STEP_JUMP 1
#define JUMP_ON_STEP_FALL 2
#define JUMP_ON_STEP_LAND 3

#define DEAD_STEP_FLY_BACK 0
#define DEAD_STEP_BOUNCE 1
#define DEAD_STEP_WAIT_FOR_MARIO 2
#define DEAD_STEP_STAGE_ENDING 3
#define DEAD_STEP_FINAL_STAGE_ENDING 10
#define DEAD_STEP_FINAL_DONE 11

#define BOWSER_FIGHT_DARK_WORLD 0
#define BOWSER_FIGHT_FIRE_SEA 1
#define BOWSER_FIGHT_SKY 2
#define BOWSER_FIGHT_VARIANT_UNUSED 3

#define INTRO_CAM_STEP_START 0
#define INTRO_CAM_STEP_WAIT_LANDED 1
#define INTRO_CAM_STEP_SWING 2
#define INTRO_CAM_STEP_LOOK_AT_BOWSER 3
#define INTRO_CAM_STEP_RELEASE 4

#define ANIM_DAMAGE 0
#define ANIM_DAMAGE2_ST 1
#define ANIM_DAMAGE2_ED 2
#define ANIM_DEAD 3
#define ANIM_DEAD_ED 4
#define ANIM_DEAD_ST 5
#define ANIM_FIRE 6
#define ANIM_FIRE_ED 7
#define ANIM_FIRE_ST 8
#define ANIM_HOLD 9
#define ANIM_HOLD_ST 10
#define ANIM_JUMP1 11
#define ANIM_JUMP2 12
#define ANIM_STAND_UP 13
#define ANIM_THROW 14
#define ANIM_VEXING 15
#define ANIM_WALK 17
#define ANIM_WALK_ED 18
#define ANIM_WALK_ST 19
#define ANIM_FIRE2 20
#define ANIM_FIRE3 21
#define ANIM_FIRE3_ST 22
#define ANIM_FIRE3_ED 23
#define ANIM_DUSH_ST 24
#define ANIM_DUSH 25
#define ANIM_DUSH_ED 26
#define ANIM_STRETCH 27

enum BowserState {
    BOWSER_STATE_IDLE = 0,
    BOWSER_STATE_THROWN = 1,
    BOWSER_STATE_RECOVER = 2,
    BOWSER_STATE_PLAY_ANIM_0F = 3,
    BOWSER_STATE_DEFEATED = 4,
    BOWSER_STATE_INTRO_WAIT = 5,
    BOWSER_STATE_INTRO = 6,
    BOWSER_STATE_CHARGE = 7,
    BOWSER_STATE_FIRE_BREATH = 8,
    BOWSER_STATE_FIREBALLS = 9,
    BOWSER_STATE_PLAY_ANIM_1B = 0xa,
    BOWSER_STATE_TURN_IN_PLACE = 0xb,
    BOWSER_STATE_HURT_HOP = 0xc,
    BOWSER_STATE_JUMP = 0xd,
    BOWSER_STATE_TURN_TO_TARGET = 0xe,
    BOWSER_STATE_ANIM_CHAIN = 0xf,
    BOWSER_STATE_VANISH_DASH = 0x10,
    BOWSER_STATE_HOP = 0x11,
    BOWSER_STATE_WAIT_ANIM_END = 0x12,
    BOWSER_STATE_ARENA_TILT = 0x13
};

enum BowserHoldState {
    BOWSER_HOLD_NONE = 0,
    BOWSER_HOLD_HELD = 1,
    BOWSER_HOLD_RELEASE_NOW = 2,
    BOWSER_HOLD_RELEASE_AFTER_ANIM = 3
};

enum BowserCondFlag {
    BOWSER_COND_FACING_TARGET = 0x2,
    BOWSER_COND_FACING_CENTER = 0x4,
    BOWSER_COND_TARGET_NEAR = 0x8,
    BOWSER_COND_NEAR_CENTER = 0x10,
    BOWSER_COND_RECOVERING = 0x10000,

    BOWSER_COND_BREATHING = 0x20000
};

enum BowserTailState {
    BOWSER_TAIL_FREE = 0,
    BOWSER_TAIL_COOLDOWN = 1,
    BOWSER_TAIL_HOLDING = 2
};

enum BowserTailFlag {
    BOWSER_TAIL_RELEASED = 0x400
};

enum BowserActorID {
    BOWSER_SPAWN_KOOPA2BG = 0xa6,
    BOWSER_SPAWN_PLAYER = 0xbf,
    BOWSER_SPAWN_MARIO_CAP = 0x10d,
    BOWSER_SPAWN_KOOPATAIL = 0x116,
    BOWSER_SPAWN_KOOPAFIRE = 0x118,
    BOWSER_SPAWN_FIRERING = 0x119,
    BOWSER_SPAWN_OBJ_KEY = 0x11a,
    BOWSER_SPAWN_LAST_STAR = 0x11b,
    BOWSER_ACTOR_KIRAI = 0x11c
};

enum BowserSound {
    BOWSER_SND_FOOTFALL = 0xb0,
    BOWSER_SND_LEAP = 0xb1,
    BOWSER_SND_GRABBED = 0xb2,
    BOWSER_SND_B5 = 0xb5,
    BOWSER_SND_LAND = 0xb6,
    BOWSER_SND_TALK_START = 0xb7,
    BOWSER_SND_VANISH = 0xb9,
    BOWSER_SND_SHRINK_LOOP = 0xba,
    BOWSER_SND_DEFEATED = 0xbb,
    BOWSER_SND_LAND_SOFT = 0xbd,
    BOWSER_SND_FIREBALL = 0x122,
    BOWSER_SND_FIRE_LOOP = 0x180
};

enum BowserCcFlag {
    BOWSER_CC_DISABLED = 0x1
};

enum BowserAnim {
    BOWSER_ANIM_IDLE = 0x10
};

typedef void (daKpa_c::*PMF)();

struct PmfEnt {
    PMF pmf;
};

typedef void (daKpaTail_c::*kpa_tail_state)();
extern kpa_tail_state s_bowser_tail_state_table[];

extern "C" {
extern dCamera_c* g_camera;
extern int camera_ease_out_toward(void*, void*, void*);
extern AnimationFileRef g_koopa_dead_st_animation_file;
extern const unsigned char s_health_by_variant[];
extern PmfEnt s_bowser_hold_state_table[];

extern PmfEnt s_bowser_state_table[];
extern AnimationFileRef g_koopa_damage_animation_file;
extern AnimationFileRef g_koopa_dead_animation_file;
extern AnimationFileRef g_koopa_fire2_animation_file;
extern AnimationFileRef g_koopa_fire3_animation_file;
extern AnimationFileRef g_koopa_fire3_st_animation_file;
extern AnimationFileRef g_koopa_fire_st_animation_file;
extern AnimationFileRef g_koopa_fire_animation_file;
extern AnimationFileRef g_koopa_fire_ed_animation_file;
extern s16 s_intro_talk_messages[];
extern void sound_set_range0(void);

extern SharedFileRef* const s_koopa_animation_files[];
extern SharedFileRef* const s_koopa_texture_sequence_files[];
extern ModelFileRef g_koopa_key_model_file;
extern ModelFileRef g_kpa_shwave_model_file;
extern ModelFileRef s_koopa_model_file;
extern TexPatternFileRef g_koopa_wait_texture_sequence_file;
extern TexPatternFileRef g_koopa_damage2_st_texture_sequence_file;
extern TexPatternFileRef g_koopa_damage2_ed_texture_sequence_file;
extern TexPatternFileRef g_koopa_dead_texture_sequence_file;
extern TexPatternFileRef g_koopa_throw_texture_sequence_file;
extern TexPatternFileRef g_koopa_hold_texture_sequence_file;

extern AnimationFileRef g_koopa_walk_animation_file;
extern AnimationFileRef g_koopa_walk_ed_animation_file;
extern AnimationFileRef g_koopa_dush_st_animation_file;
extern AnimationFileRef g_koopa_dush_animation_file;
extern AnimationFileRef g_koopa_vexing_animation_file;
extern AnimationFileRef g_koopa_stand_up_animation_file;

extern const short s_bowsertilt_platform_data[][3];
extern const unsigned char s_state_keeps_on_stage[];
}
extern void play_bank3_sound_at_position(unsigned int id, const FxVec3* v);
void d_bg_ch_actr_update_continuous_except_slot0_veneer(dBgCh_Actr* self);
extern unsigned char count_stars(void);

#pragma defer_codegen off

daKpa_c::~daKpa_c()
{ }

daKpaTail_c::~daKpaTail_c()
{ }

#pragma defer_codegen on

daKpa_c* da_kpa_c_class_init(void)
{
    return new daKpa_c;
}

daKpaTail_c* da_kpa_tail_c_class_init(void)
{
    return new daKpaTail_c;
}

extern "C" SpawnInfo<daKpa_c> g_profile_koopa
        = { da_kpa_c_class_init, 0x0117,     0x008f,     ACTOR_UPDATE_MASK_STAR_CUTSCENE,
            0x00064000,          0x00064000, 0x01000000, 0x01000000 };
extern "C" SpawnInfo<daKpaTail_c> g_profile_koopatail = {
    da_kpa_tail_c_class_init, 0x0116, 0x008e, 0x00000080, 0x00064000, 0x00064000, 0x01000000, 0x01000000
};

int daKpaTail_c::init_resources()
{
    md_cc_ac_c.init(this, FX32_CONST(50), FX32_CONST(80), DCC_PLAYER_INTERACT, DCC_GRAB);
    return 1;
}

int daKpa_c::init_resources()
{
    int i;
    FxVec3 pos;
    daKpaFire_c* fire;
    daKpaTail_c* tail;

    this->m_anm_model.set_file(dExtSimpleModel_c::load_file(s_koopa_model_file), 1, KPA_POLYGON_ID);

    for (i = 0; i < KPA_NUM_ANIMATION_FILES; i++)
        dExtFrameCtrl_c::load_file(*s_koopa_animation_files[i]);

    for (i = 0; i < KPA_NUM_TEXTURE_SEQUENCE_FILES; i++)
        dExtAnmTexPat_c::load_file(*s_koopa_texture_sequence_files[i]);

    dExtSimpleModel_c::load_file(g_kpa_shwave_model_file);
    dExtSimpleModel_c::load_file(g_koopa_key_model_file);

    if (this->m_shadow_model.init_cylinder() == 0)
        return 0;

    init_animation(BOWSER_ANIM_IDLE, 0);

    dExtAnmTexPat_c::prepare(
            *(BMDFile*)s_koopa_model_file.file_ptr, *(BTPFile*)g_koopa_wait_texture_sequence_file.file_ptr
    );

    this->m_texture_sequence.set_file(
            *(BTPFile*)g_koopa_wait_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
    );

    this->m_texture_sequence.set_flags(ANIM_PLAY_ONCE);

    pos.x = 0;
    pos.y = 0;
    pos.z = 0;
    this->md_cc_ac_pos_c.init(
            this, pos, FX32_CONST(120), FX32_CONST(280), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0
    );

    this->m_home_pos = this->m_pos;
    this->m_vert_accel = -FX32_CONST(2);
    this->m_terminal_velocity = -FX32_CONST(60);
    this->m_target_player = 0;
    this->m_with_mesh_clsn.init(this, FX32_CONST(80), FX32_CONST(80), 0, 0);
    this->m_with_mesh_clsn.set_lim_mov_flag();

    this->m_state = BOWSER_STATE_IDLE;
    this->m_variant_id = (char)(this->create_param & KPA_VARIANT_ID_PARAM_MASK);
    this->m_choose_jump_only = (char)((this->create_param >> 2) & 1);
    this->m_timer = 0;
    this->m_step = 0;
    this->m_drops_shadow = 1;
    this->m_bounce_on_land = 0;
    this->m_scale.x = FX32_ONE;
    this->m_scale.y = FX32_ONE;
    this->m_scale.z = FX32_ONE;
    this->m_anim_speed = FX32_CONST(1.0);
    this->m_skip_idle_roll = 1;
    init_fight_state();

    this->m_talk_step = 0;
    this->m_cutscene_step = INTRO_CAM_STEP_START;

    fire = (daKpaFire_c*)dActor_c::spawn(BOWSER_SPAWN_KOOPAFIRE, 0, this->m_pos, 0, this->m_area_id, -1);
    fire->m_kpa_unique_id = this->unique_id;

    tail = (daKpaTail_c*)dActor_c::spawn(BOWSER_SPAWN_KOOPATAIL, 0, this->m_pos, 0, this->m_area_id, -1);
    this->m_tail_unique_id = tail->unique_id;
    tail->m_bowser_unique_id = this->unique_id;
    this->m_vanish_chance = KPA_VANISH_CHANCE_START;
    this->m_cap_actor_alive = 0;
    this->m_particle_handle = 0;
    this->m_footfall_latch = 0;
    this->m_sound_handle = 0;
    this->m_sound_id = 0;
    sound_set_range1();
    return 1;
}

int daKpaTail_c::behavior()
{
    dActor_c* a = dActor_c::find_with_id(m_bowser_unique_id);
    if (!a)
        return 1;

    s16 ang = a->m_prev_angle.y + DEG(180);
    FxVec3 pos;
    const FxVec3& p = a->m_pos;
    pos = p;
    m_pos.x = pos.x + FX_SinIdx((u16)ang >> 4) * KPA_TAIL_SPAWN_OFFSET;
    m_pos.y = pos.y;
    m_pos.z = pos.z + FX_CosIdx((u16)ang >> 4) * KPA_TAIL_SPAWN_OFFSET;

    tail_loop();
    return 1;
}

int daKpa_c::behavior()
{
    random_int_internal(&g_actor_rng.value);
    m_target_player = closest_player();
    if (m_target_player != 0) {
        m_angle_to_target = vec3_horz_angle(&m_pos, &m_target_player->m_pos);
        m_dist_to_target = vec3_horz_dist(&m_pos, &m_target_player->m_pos);
    } else {
        m_angle_to_target = m_angle.y;
        m_dist_to_target = KPA_DIST_UNKNOWN;
    }
    bowser_loop();
    update_footfalls();
    m_prev_angle.y = m_angle.y;
    m_anm_model.speed = m_anim_speed;
    m_anm_model.advance();
    update_model_matrix();
    g_camera->m_framed_actor = this;
    md_cc_ac_pos_c.clear();
    FxVec3 v;
    v.z = FX32_CONST(80);
    v.x = 0;
    v.y = 0;
    md_cc_ac_pos_c.set_pos_relative_to_actor(v);
    md_cc_ac_pos_c.refresh_frame();
    if (m_cap_actor_alive != 0) {
        dActor_c* cap = dActor_c::find_with_actor_id(BOWSER_SPAWN_MARIO_CAP, 0);
        if (cap == 0)
            m_cap_actor_alive = 0;
    }
    return 1;
}

int daKpaTail_c::render()
{
    return 1;
}

int daKpa_c::render()
{
    if (m_opacity < KPA_FAINT_OPACITY)
        return 1;
    m_texture_sequence.advance();
    m_texture_sequence.refresh_frame(m_anm_model.data);

    m_anm_model.render(&m_scale);
    return 1;
}

void daKpa_c::on_pending_destroy()
{ }

int daKpaTail_c::cleanup_resources()
{
    return 1;
}

int daKpa_c::cleanup_resources()
{
    int i;
    s_koopa_model_file.release();
    for (i = 0; i < KPA_NUM_ANIMATION_FILES; i++)
        s_koopa_animation_files[i]->release();
    for (i = 0; i < KPA_NUM_TEXTURE_SEQUENCE_FILES; i++)
        s_koopa_texture_sequence_files[i]->release();
    g_kpa_shwave_model_file.release();
    g_koopa_key_model_file.release();
    sound_set_range0();
    return 1;
}

void daKpaTail_c::act_free()
{
    daKpa_c* bowser = (daKpa_c*)dActor_c::find_with_id(this->m_bowser_unique_id);
    this->md_cc_ac_c.flags &= ~BOWSER_CC_DISABLED;
    if (bowser->m_state == BOWSER_STATE_ARENA_TILT) {
        bowser->set_tangible(1);
        return;
    }
    if (bowser->m_state == BOWSER_STATE_DEFEATED)
        return;
    bowser->set_tangible(1);
    if (this->md_cc_ac_c.other_owner == 0)
        return;
    if (!(this->md_cc_ac_c.hit_flags & DCC_GRAB))
        return;
    daPly_c* player = static_cast<daPly_c*>(dActor_c::find_with_id(this->md_cc_ac_c.other_owner));
    if (!player)
        return;
    if (player->is_collecting_cap())
        return;
    if (!player->try_grab(*this))
        return;

    s16* ip = &bowser->m_angle.x;
    player->m_angle.x = ip[0];
    player->m_angle.y = ip[1];
    player->m_angle.z = ip[2];
    player->m_prev_angle.x = ip[0];
    player->m_prev_angle.y = ip[1];
    player->m_prev_angle.z = ip[2];
    this->m_state = BOWSER_TAIL_HOLDING;
    this->m_held_player = player;
    bowser->set_tangible(0);
    bowser->m_hold_state = BOWSER_HOLD_HELD;
    bowser->m_grabbed_player = player;
    this->m_hold_countdown = KPA_HOLD_FRAMES;
}

void daKpaTail_c::act_cooldown()
{
    if (this->m_timer > KPA_ACT_COOLDOWN_TIMER_FRAMES_LIMIT)
        this->m_state = BOWSER_TAIL_FREE;
}

static inline int is_flag_set(dActor_c* actor, u32 bit)
{
    return (actor->m_flags & bit) != 0;
}

static inline int is_holding_object(daPly_c* player)
{
    return player->m_held_obj != 0;
}

void daKpaTail_c::act_holding()
{
    daKpa_c* bowser;
    daPly_c* held;

    bowser = (daKpa_c*)dActor_c::find_with_id(this->m_bowser_unique_id);
    if (bowser->m_state == BOWSER_STATE_ARENA_TILT) {
        bowser->set_tangible(1);
        this->m_state = BOWSER_TAIL_FREE;
    }

    if (is_flag_set(this, BOWSER_TAIL_RELEASED)) {
        this->m_state = BOWSER_TAIL_COOLDOWN;
        this->m_held_player = 0;
        bowser->on_tail_released();
        bowser->m_hold_state = BOWSER_HOLD_RELEASE_NOW;
        return;
    }

    held = this->m_held_player;
    if (held == 0)
        goto tail;

    if (!is_holding_object(held))
        goto do_drop;

    if (held->m_angle_y_speed != 0)
        goto set_default_value;
    if (this->m_hold_countdown == 0)
        goto tail;
    this->m_hold_countdown -= 1;
    if (this->m_hold_countdown != 0)
        goto tail;

do_drop:
    this->m_state = BOWSER_TAIL_COOLDOWN;
    this->m_held_player->drop_actor();
    this->m_held_player = 0;
    bowser->on_tail_released();
    bowser->m_hold_state = BOWSER_HOLD_RELEASE_AFTER_ANIM;
    goto tail;

set_default_value:
    this->m_hold_countdown = KPA_HOLD_FRAMES;

tail:
    this->md_cc_ac_c.flags |= BOWSER_CC_DISABLED;
}

void daKpaTail_c::tail_loop()
{
    daKpa_c* bowser = (daKpa_c*)dActor_c::find_with_id(this->m_bowser_unique_id);
    int idx = this->m_state;
    (this->*s_bowser_tail_state_table[idx])();
    if (bowser->m_state == BOWSER_STATE_DEFEATED) {
        this->md_cc_ac_c.flags |= BOWSER_CC_DISABLED;
    }
    this->m_timer++;
    if (idx != this->m_state) {
        this->m_timer = 0;
    }
    this->md_cc_ac_c.clear();
    this->md_cc_ac_c.refresh_frame();
}

void daKpa_c::spawn_shockwave()
{
    struct FxVec3 v;
    if (this->m_variant_id != BOWSER_FIGHT_SKY)
        return;
    v.x = this->m_pos.x;
    v.y = this->m_pos.y;
    v.z = this->m_pos.z;
    earthquake(v, FX32_CONST(2000));
    dActor_c::spawn(BOWSER_SPAWN_FIRERING, 0, m_pos, 0, this->m_area_id, -1);
}

void daKpa_c::bounce_effects(u16* counter)
{
    if (this->m_with_mesh_clsn.just_hit_ground() == 0)
        return;
    *counter = *counter + 1;
    if (*counter >= KPA_MAX_BOUNCE_EFFECTS)
        return;
    struct FxVec3 v;
    v.x = this->m_pos.x;
    v.y = this->m_pos.y;
    v.z = this->m_pos.z;
    this->landing_dust_at(v, 0);
    play_bank3_sound_at_position(BOWSER_SND_LAND_SOFT, &m_cam_space_pos);
}

bool daKpa_c::bowser_is_anim_at_last_frame()
{
    return m_anm_model.finished()
            || m_anm_model.will_hit_frame((unsigned short)(m_anm_model.get_frame_count() - 1));
}

void daKpa_c::update_model_matrix()
{
    Mat4x3 saved;
    FxVec3 pos;
    FxVec3 v;
    FxVec3 v2;

    if (this->m_with_mesh_clsn.is_on_ground() != 0 && this->m_hold_state == BOWSER_HOLD_NONE) {
        this->m_angle.x = get_pitch_along_heading(&this->m_ground_normal, this->m_angle.y);
        this->m_angle.z = get_pitch_along_heading(&this->m_ground_normal, (s16)(this->m_angle.y - DEG(90)));
    }
    vec3_asr(&v, &this->m_pos, KPA_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, this->m_angle.y);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, this->m_angle.x);
    matrix4_x3_apply_in_place_to_rotation_z(&g_scratch_mtx, this->m_angle.z);
    this->m_anm_model.mat4x3 = g_scratch_mtx;
    this->m_anm_model.apply_opacity((unsigned char)(this->m_opacity >> 3), 1);
    saved = g_scratch_mtx;
    this->m_foot_pos_b.x = 0;
    this->m_foot_pos_b.y = 0;
    this->m_foot_pos_b.z = 0;
    MTX_Concat43(&this->m_anm_model.data.transforms[KPA_FOOT_B_JOINT], &g_scratch_mtx, &g_scratch_mtx);
    this->m_foot_pos_b.x = g_scratch_mtx.t.x;
    this->m_foot_pos_b.y = g_scratch_mtx.t.y;
    this->m_foot_pos_b.z = g_scratch_mtx.t.z;
    vec3_lsl_in_place(&this->m_foot_pos_b, KPA_POS_SHIFT);
    this->m_foot_pos_b.y = this->m_pos.y;
    this->m_foot_pos_a.x = 0;
    this->m_foot_pos_a.y = 0;
    this->m_foot_pos_a.z = 0;
    g_scratch_mtx = saved;
    MTX_Concat43(&this->m_anm_model.data.transforms[KPA_FOOT_A_JOINT], &g_scratch_mtx, &g_scratch_mtx);
    this->m_foot_pos_a.x = g_scratch_mtx.t.x;
    this->m_foot_pos_a.y = g_scratch_mtx.t.y;
    this->m_foot_pos_a.z = g_scratch_mtx.t.z;
    vec3_lsl_in_place(&this->m_foot_pos_a, KPA_POS_SHIFT);
    this->m_foot_pos_a.y = this->m_pos.y;
    if (this->m_drops_shadow == 0)
        return;
    {
        dBgCh_Gnd rc;
        pos.x = this->m_pos.x;
        pos.y = this->m_pos.y;
        pos.z = this->m_pos.z;
        pos.y = pos.y + FX32_CONST(50);
        rc.set_obj_and_pos(pos, 0);
        if (rc.detect_clsn())
            pos.y = rc.clsn_y;
        else
            pos.y = this->m_pos.y;
        vec3_asr(&v2, &pos, KPA_POS_SHIFT);
        matrix4_x3_from_translation(&g_scratch_mtx, v2.x, v2.y, v2.z);
        this->m_shadow_mtx = g_scratch_mtx;
        drop_shadow_rad_height(
                this->m_shadow_model, this->m_shadow_mtx, FX32_CONST(320), FX32_CONST(100), KPA_SHADOW_ALPHA
        );
    }
}

int daKpa_c::set_anim_look_up_and_walk()
{
    init_animation(ANIM_WALK_ST, ANIM_PLAY_ONCE);
    int r = bowser_is_anim_at_last_frame();
    if (r != 0) {
        this->m_horz_speed = FX32_CONST(3);
        return 1;
    }
    return 0;
}

int daKpa_c::set_anim_slow_gait()
{
    init_animation(ANIM_WALK, 0);
    this->m_horz_speed = FX32_CONST(3);
    return bowser_is_anim_at_last_frame();
}

int daKpa_c::set_anim_look_down_stop_walk()
{
    init_animation(ANIM_WALK_ED, ANIM_PLAY_ONCE);
    this->m_horz_speed = 0;
    return bowser_is_anim_at_last_frame();
}

void daKpa_c::run_intro_talk()
{
    daPly_c* player = this->m_target_player;
    if (player == 0) {
        return;
    }
    switch (this->m_talk_step) {
        case BOWSER_TALK_STEP_START:
            if (player->start_talk(*this, 1) == 0) {
                return;
            }
            this->m_state = BOWSER_STATE_INTRO;
            this->m_talk_step++;
            return;

        case BOWSER_TALK_STEP_MESSAGE:
            if (player->get_talk_state() != PLAYER_TALK_STARTING) {
                return;
            }
            {
                int pos[3];
                int x;
                int y;
                int z;
                int y2;
                int scale;
                int msg;
                s16* msgs;
                u16 ang;
                s16 sx;
                s16 sz;

                x = this->m_pos.x;
                pos[0] = x;
                y = this->m_pos.y;
                scale = KPA_INTRO_MSG_OFFSET;
                pos[1] = y;
                z = this->m_pos.z;
                y2 = y + FX32_CONST(200);
                pos[2] = z;
                ang = this->m_angle.y;
                msgs = s_intro_talk_messages;
                sx = FX_SinIdx(ang >> 4);
                pos[0] = sx * scale + x;
                ang = this->m_angle.y;
                sz = FX_CosIdx(ang >> 4);
                pos[1] = y2;
                pos[2] = sz * scale + z;
                msg = msgs[this->m_variant_id];
                if (this->m_target_player->show_message(
                            *this, msg, reinterpret_cast<const FxVec3*>(pos), 0, 0
                    )
                    == 0) {
                    return;
                }
            }
            this->m_talk_step++;
            play_bank3_sound_at_position(BOWSER_SND_TALK_START, &m_cam_space_pos);
            return;

        case BOWSER_TALK_STEP_WAIT_END:
            if (player->get_talk_state() != (-1)) {
                return;
            }
            if ((this->m_variant_id) == BOWSER_FIGHT_FIRE_SEA) {
                this->m_state = BOWSER_STATE_JUMP;
            } else {
                this->m_state = BOWSER_STATE_IDLE;
            }
            this->m_talk_step++;
            this->m_cutscene_step = INTRO_CAM_STEP_RELEASE;
            update_intro_camera();
            return;
    }
}

void daKpa_c::act_wait()
{
    update_intro_camera();
    this->m_horz_speed = 0;
    init_animation(BOWSER_ANIM_IDLE, 0);
    run_intro_talk();
}

void daKpa_c::act_intro_walk()
{
    u8 step;
    update_intro_camera();
    step = this->m_step;
    if (step == 0) {
        if (set_anim_look_up_and_walk() == 0)
            return;
        this->m_step++;
        return;
    }
    if (step <= KPA_WALK_STEPS_SLOW_GAIT) {
        if (set_anim_slow_gait() == 0)
            return;
        this->m_step++;
        if (this->m_variant_id == BOWSER_FIGHT_SKY) {
            this->m_step++;
        }
        return;
    }
    if (step == KPA_WALK_STEP_LOOK_DOWN) {
        if (set_anim_look_down_stop_walk() == 0)
            return;
        init_animation(BOWSER_ANIM_IDLE, 0);
        this->m_step++;
        return;
    }
    run_intro_talk();
}

void daKpa_c::bitdw_actions()
{
    if (this->m_pick_toggle == 0) {
        if (this->m_cond_flags & BOWSER_COND_FACING_TARGET) {
            if (this->m_dist_to_target < FX32_CONST(1500))
                this->m_state = BOWSER_STATE_ANIM_CHAIN;
            else
                this->m_state = BOWSER_STATE_HOP;
        } else {
            this->m_state = BOWSER_STATE_TURN_TO_TARGET;
        }
        this->m_pick_toggle++;
        this->m_anim_speed = FX32_CONST(1.0);
    } else {
        this->m_pick_toggle = 0;
        if (this->m_skip_idle_roll == 0) {
            unsigned int v = (unsigned int)random_int_internal(&g_actor_rng.value) >> 0x10;
            if (v % KPA_CHANCE_DIVISOR == 0)
                this->m_state = BOWSER_STATE_PLAY_ANIM_0F;
            else
                this->m_state = BOWSER_STATE_TURN_TO_TARGET;
        } else {
            this->m_skip_idle_roll = 0;
            this->m_state = BOWSER_STATE_TURN_TO_TARGET;
        }
    }
}

void daKpa_c::bitfs_actions()
{
    unsigned int m;

    if (this->m_pick_toggle == 0) {
        if ((this->m_cond_flags & BOWSER_COND_FACING_TARGET) != 0) {
            if (this->dist_to_c_player() < FX32_CONST(1300)) {
                m = ((unsigned int)random_int_internal(&g_actor_rng.value) >> 0x10) % KPA_CHANCE_DIVISOR;
                if (m < this->m_vanish_chance) {
                    this->m_state = BOWSER_STATE_VANISH_DASH;
                    if (this->m_vanish_chance > KPA_VANISH_CHANCE_REDUCED)
                        this->m_vanish_chance = KPA_VANISH_CHANCE_REDUCED;
                    else
                        this->m_vanish_chance = 1;
                } else {
                    this->m_state = BOWSER_STATE_FIREBALLS;
                    this->m_vanish_chance = KPA_VANISH_CHANCE_START;
                }
            } else {
                this->m_state = BOWSER_STATE_CHARGE;
                if (this->m_dist_to_center > FX32_CONST(500) && this->m_dist_to_center < FX32_CONST(1500)) {
                    m = ((unsigned int)random_int_internal(&g_actor_rng.value) >> 0x10) % KPA_CHANCE_DIVISOR;
                    if (m < 5)
                        this->m_state = BOWSER_STATE_JUMP;
                }
            }
        } else {
            this->m_state = BOWSER_STATE_TURN_TO_TARGET;
        }
        this->m_pick_toggle++;
    } else {
        this->m_pick_toggle = 0;
        this->m_state = BOWSER_STATE_TURN_TO_TARGET;
    }
}

void daKpa_c::bits_action_list()
{
    dActor_c* a = this;
    if (this->m_cond_flags & BOWSER_COND_FACING_TARGET) {
        if (a->dist_to_c_player() < FX32_CONST(1000)) {
            if (((unsigned)random_int_internal(&g_actor_rng.value) >> 0x10) % KPA_CHANCE_DIVISOR < 4) {
                this->m_state = BOWSER_STATE_FIREBALLS;
            } else if (((unsigned)random_int_internal(&g_actor_rng.value) >> 0x10) % KPA_CHANCE_DIVISOR < 8) {
                this->m_state = BOWSER_STATE_FIRE_BREATH;
            } else {
                this->m_state = BOWSER_STATE_ANIM_CHAIN;
            }
            this->m_fire_timer = 0;
            this->m_anim_speed = FX32_CONST(1.0);
        } else if (((unsigned)random_int_internal(&g_actor_rng.value) >> 0x10) % KPA_CHANCE_DIVISOR < 5) {
            this->m_state = BOWSER_STATE_JUMP;
        } else {
            this->m_state = BOWSER_STATE_CHARGE;
        }
    } else {
        this->m_state = BOWSER_STATE_TURN_TO_TARGET;
    }
}

void daKpa_c::set_act_big_jump()
{
    this->m_state = BOWSER_STATE_JUMP;
}

void daKpa_c::bits_actions()
{
    if (this->m_pick_toggle == 0) {
        if (this->m_choose_jump_only == 0) {
            bits_action_list();
        } else {
            set_act_big_jump();
        }
        (this->m_pick_toggle)++;
        return;
    }
    this->m_pick_toggle = 0;
    this->m_state = BOWSER_STATE_TURN_TO_TARGET;
}

void daKpa_c::reset_fallen_off_stage()
{
    int vy = this->m_speed.y;
    if (vy >= 0)
        return;
    int thresh = this->m_home_pos.y - FX32_CONST(300);
    int cur = this->m_pos.y;
    if (cur >= thresh)
        return;
    this->m_pos.z = 0;
    this->m_pos.x = this->m_pos.z;
    this->m_pos.y = this->m_home_pos.y + FX32_CONST(2000);
    this->m_speed.y = 0;
    this->m_horz_speed = 0;
}

void daKpa_c::act_idle()
{
    int done = bowser_is_anim_at_last_frame();
    if (done) {
        this->m_state = BOWSER_STATE_IDLE;
    }
}

void daKpa_c::act_default()
{
    this->m_airborne = 0;
    init_animation(BOWSER_ANIM_IDLE, 0);
    this->m_spin_speed = 0;
    this->m_horz_speed = 0;
    this->m_speed.y = 0;
    if (this->m_variant_id == BOWSER_FIGHT_DARK_WORLD)
        bitdw_actions();
    else if (this->m_variant_id == BOWSER_FIGHT_FIRE_SEA)
        bitfs_actions();
    else
        bits_actions();
}

void daKpa_c::act_breath_fire()
{
    this->m_horz_speed = 0;
    if ((int)this->m_anm_model.file == (int)g_koopa_fire_st_animation_file.file_ptr) {
        if (this->m_anm_model.will_hit_frame(8)) {
            play_bank3_sound_at_position(BOWSER_SND_B5, &m_cam_space_pos);
        }
    }
    if (bowser_is_anim_at_last_frame() == 0)
        return;
    if ((int)this->m_anm_model.file == (int)g_koopa_fire_st_animation_file.file_ptr) {
        init_animation(ANIM_FIRE, ANIM_PLAY_ONCE);
        return;
    }
    if ((int)this->m_anm_model.file == (int)g_koopa_fire_animation_file.file_ptr) {
        init_animation(ANIM_FIRE_ED, ANIM_PLAY_ONCE);
        return;
    }
    if ((int)this->m_anm_model.file == (int)g_koopa_fire_ed_animation_file.file_ptr) {
        this->m_state = BOWSER_STATE_IDLE;
        return;
    }
    init_animation(ANIM_FIRE_ST, ANIM_PLAY_ONCE);
}

void daKpa_c::act_walk_to_mario()
{
    int angleDiff;
    short step;

    angleDiff = this->get_subtraction(this->m_angle.y, this->m_angle_to_target);

    if (this->m_variant_id == BOWSER_FIGHT_FIRE_SEA) {
        step = DEG(5.625);
    } else {
        int t = this->m_health;
        if (t > KPA_HEALTH_FULL_SPEED) {
            step = DEG(5.625);
        } else if (t == KPA_HEALTH_FULL_SPEED) {
            step = DEG(4.21875);
        } else {
            step = DEG(2.8125);
        }
    }
    approach_linear(this->m_angle.y, this->m_angle_to_target, step);

    if (this->m_step == 0) {
        this->m_step_counter = 0;
        if (set_anim_look_up_and_walk() == 0)
            return;
        (this->m_step)++;
        return;
    }
    if (this->m_step <= KPA_WALK_STEPS_SLOW_GAIT) {
        if (set_anim_slow_gait() == 0)
            return;
        (this->m_step_counter)++;
        if (this->m_cond_flags & BOWSER_COND_BREATHING) {
            if (this->m_step_counter < KPA_BREATH_STEPS)
                return;
            this->m_cond_flags &= ~BOWSER_COND_BREATHING;
            return;
        }
        if (angleDiff >= DEG(45))
            return;
        this->m_anm_model.curr_frame = 0;
        (this->m_step)++;
        this->m_step_counter = 0;
        return;
    }
    if (set_anim_look_down_stop_walk() != 0)
        this->m_state = BOWSER_STATE_IDLE;
}

void daKpa_c::act_teleport()
{
    this->md_cc_ac_pos_c.flags |= BOWSER_CC_DISABLED;
    switch (this->m_step) {
        case TELEPORT_STEP_FADE_OUT:
            this->m_target_opacity = 0;
            this->m_step_counter = 0x1e;
            if ((this->m_timer) == 0) {
                play_bank3_sound_at_position(BOWSER_SND_VANISH, &m_cam_space_pos);
            }
            if ((this->m_opacity) != 0) {
                return;
            }
            this->m_step++;
            this->m_angle.y = this->m_angle_to_target;
            return;

        case TELEPORT_STEP_DASH: {
            int end_dash = 0;
            int sub;
            if (this->m_step_counter-- != 0) {
                this->m_horz_speed = FX32_CONST(100);
            } else {
                end_dash = 1;
            }
            sub = this->get_subtraction(this->m_angle.y, this->m_angle_to_target);
            if (sub > DEG(90)) {
                if ((this->m_dist_to_target) > FX32_CONST(500)) {
                    end_dash = 1;
                }
            }
            if (this->m_with_mesh_clsn.is_on_ground() == 0) {
                this->m_pos = this->m_last_ground_pos;
                end_dash = 1;
                this->m_horz_speed = 0;
            }
            if (end_dash == 0) {
                return;
            }
            this->m_step = TELEPORT_STEP_FADE_IN;
            this->m_angle.y = this->m_angle_to_target;
            return;
        }

        case TELEPORT_STEP_FADE_IN:
            this->m_horz_speed = 0;
            this->m_target_opacity = KPA_OPACITY_FULL;
            if ((this->m_opacity) == KPA_OPACITY_FULL) {
                this->m_state = BOWSER_STATE_IDLE;
                this->md_cc_ac_pos_c.flags &= ~BOWSER_CC_DISABLED;
            }
            return;

        default:
            return;
    }
}

void daKpa_c::act_spit_fire_into_sky()
{
    if (m_anm_model.file == g_koopa_fire3_animation_file.file_ptr
        || (m_anm_model.file == g_koopa_fire3_st_animation_file.file_ptr
            && (u16)((u32)m_anm_model.curr_frame >> 12) > 0x2a)) {
        int frame = (u16)((u32)m_anm_model.curr_frame >> 12);
        if (m_sound_id != BOWSER_SND_FIRE_LOOP)
            m_sound_handle = 0;
        m_sound_id = BOWSER_SND_FIRE_LOOP;
        m_sound_handle = Audio::play_long(m_sound_handle, KPA_SOUND_BANK, m_sound_id, m_cam_space_pos, 0);
        if (m_fire_timer % KPA_FIRE_PERIOD == 0) {
            FxVec3 pos = m_pos;
            pos.x += FX_SinIdx((u16)m_prev_angle.y >> 4) * KPA_SKY_FIRE_MOUTH_OFFSET;
            pos.y += FX32_CONST(180);
            pos.z += FX_CosIdx((u16)m_prev_angle.y >> 4) * KPA_SKY_FIRE_MOUTH_OFFSET;
            if (frame >= KPA_SKY_FIRE_START_FRAME && frame < KPA_SKY_FIRE_END_FRAME) {
                dActor_c::spawn(
                        BOWSER_SPAWN_KOOPAFIRE,
                        ((u32)random_int_internal(&g_actor_rng.value) >> 16) % KPA_CHANCE_DIVISOR
                                        << KPA_FIRE_ROW_SHIFT
                                | KPA_FIRE_PARAM_AIMED,
                        pos,
                        &m_prev_angle,
                        m_area_id,
                        -1
                );
            } else {
                dActor_c::spawn(
                        BOWSER_SPAWN_KOOPAFIRE,
                        ((u32)random_int_internal(&g_actor_rng.value) >> 16) % KPA_CHANCE_DIVISOR
                                        << KPA_FIRE_ROW_SHIFT
                                | 1,
                        pos,
                        &m_prev_angle,
                        m_area_id,
                        -1
                );
            }
        }
        this->m_fire_timer++;
    }
    this->m_cond_flags |= BOWSER_COND_BREATHING;
    if (bowser_is_anim_at_last_frame() == 0) {
        return;
    }
    switch (this->m_step) {
        case SKY_FIRE_STEP_START:
            init_animation(ANIM_FIRE3_ST, ANIM_PLAY_ONCE);
            play_bank3_sound_at_position(BOWSER_SND_B5, &m_cam_space_pos);
            this->m_step++;
            return;

        case SKY_FIRE_STEP_BREATHE:
            init_animation(ANIM_FIRE3, 0);
            this->m_step++;
            return;

        case SKY_FIRE_STEP_END:
            init_animation(ANIM_FIRE3_ED, ANIM_PLAY_ONCE);
            this->m_step++;
            return;

        case SKY_FIRE_STEP_DONE:
            this->m_state = BOWSER_STATE_IDLE;
            this->m_cond_flags &= ~BOWSER_COND_BREATHING;
            return;
    }
}

void daKpa_c::act_hit_mine()
{
    if (this->m_timer == 0) {
        this->m_horz_speed = -FX32_CONST(28);
        this->m_speed.y = FX32_CONST(80);
        this->m_angle.y = this->m_angle_to_center + DEG(180);
        this->m_airborne = 1;
        this->m_angle.x = -DEG(16.875);
        play_bank3_sound_at_position(BOWSER_SND_LEAP, &m_cam_space_pos);
    } else {
        if ((u16)this->m_angle.x > DEG(16.875)) {
            this->m_angle.x -= DEG(16.875);
        } else {
            this->m_angle.x = 0;
        }
    }
    {
        u8 st = this->m_step;
        if (st == 0) {
            init_animation(ANIM_DAMAGE2_ST, ANIM_PLAY_ONCE);
            this->m_step++;
            this->m_step_counter = 0;
            return;
        }
        if (st == 1) {
            bounce_effects(&this->m_step_counter);
            if (this->m_step_counter == 1)
                init_animation(ANIM_DAMAGE2_ED, ANIM_PLAY_ONCE);
            if (this->m_step_counter < KPA_DAMAGE_FALL_STEPS)
                return;
            this->m_speed.y = 0;
            this->m_horz_speed = 0;
            this->m_step++;
            return;
        }
        if (st != KPA_DAMAGE_WAIT_STEP)
            return;
        if (bowser_is_anim_at_last_frame() != 0) {
            if (this->m_health == 1)
                this->m_state = BOWSER_STATE_PLAY_ANIM_0F;
            else
                this->m_state = BOWSER_STATE_IDLE;
        }
        this->m_airborne = 0;
    }
}

int daKpa_c::set_anim_jump()
{
    init_animation(ANIM_JUMP1, ANIM_PLAY_ONCE);
    int r = this->m_anm_model.will_hit_frame(KPA_JUMP_RELEASE_FRAME);
    if (r != 0)
        return 1;
    return 0;
}

int daKpa_c::bowser_land()
{
    struct FxVec3 v;
    bool b;
    if (this->m_with_mesh_clsn.is_on_ground()) {
        this->m_horz_speed = 0;
        this->m_speed.y = 0;
        v.x = this->m_pos.x;
        v.y = this->m_pos.y;
        v.z = this->m_pos.z;
        spawn_boss_landing_dust(&v, 0);
        init_animation(ANIM_JUMP2, ANIM_PLAY_ONCE);
        play_bank3_sound_at_position(BOWSER_SND_LAND, &m_cam_space_pos);
        if (this->m_variant_id == BOWSER_FIGHT_DARK_WORLD) {
            b = (this->m_dist_to_target >= FX32_CONST(850));
            if (!this->m_target_player->is_in_air())
                (this->m_target_player)->hit_by_bowser_landing(b);
        }
        return 1;
    }
    return 0;
}

void daKpa_c::short_second_hop()
{
    if (this->m_variant_id != BOWSER_FIGHT_SKY)
        return;
    if (!(this->m_cond_flags & BOWSER_COND_RECOVERING))
        return;
    if (this->m_dist_to_center > FX32_CONST(1000)) {
        this->m_horz_speed = FX32_CONST(30);
    }
}

void daKpa_c::act_big_jump()
{
    unsigned char st = this->m_step;
    FxVec3 vec;

    if (st == 0) {
        if (set_anim_jump() == 0)
            return;
        if (this->m_variant_id == BOWSER_FIGHT_SKY && (this->m_cond_flags & BOWSER_COND_RECOVERING)) {
            this->m_speed.y = FX32_CONST(40);
        } else {
            this->m_speed.y = FX32_CONST(50);
        }
        play_bank3_sound_at_position(BOWSER_SND_LEAP, &m_cam_space_pos);
        this->m_step_counter = 0;
        this->m_horz_speed = 0;
        short_second_hop();
        if (this->m_horz_speed == 0) {
            this->m_pos.x = this->m_last_ground_pos.x;
            this->m_pos.z = this->m_last_ground_pos.z;
        }
        (this->m_step)++;
        this->m_anim_speed = FX32_CONST(1.0);
        return;
    }
    if (st == 1) {
        if (this->m_variant_id == BOWSER_FIGHT_SKY && (this->m_cond_flags & BOWSER_COND_RECOVERING)) {
            reset_fallen_off_stage();
        }
        if (bowser_land() == 0) {
            if (this->m_pos.y >= this->m_last_ground_pos.y)
                return;
        }
        if (this->m_speed.y != 0) {
            vec = this->m_pos;
            spawn_boss_landing_dust(&vec, 0);
            init_animation(ANIM_JUMP2, ANIM_PLAY_ONCE);
        }
        this->m_cond_flags &= ~BOWSER_COND_RECOVERING;
        this->m_horz_speed = 0;
        this->m_speed.y = 0;
        this->m_pos.y = this->m_last_ground_pos.y;
        (this->m_step)++;
        spawn_shockwave();
        if (this->m_variant_id == BOWSER_FIGHT_FIRE_SEA) {
            void* a;
            this->m_state = BOWSER_STATE_ARENA_TILT;
            a = dActor_c::find_with_actor_id(BOWSER_SPAWN_KOOPA2BG, 0);
            if (a != 0) {
                this->m_arena_bg_unique_id = ((dActor_c*)a)->unique_id;
            }
        }
        return;
    }
    if (bowser_is_anim_at_last_frame() != 0) {
        this->m_state = BOWSER_STATE_IDLE;
    }
}

void daKpa_c::act_quick_jump()
{
    unsigned char k = this->m_step;
    if (k == 0) {
        if (!set_anim_jump())
            return;
        this->m_speed.y = FX32_CONST(50);
        this->m_horz_speed = FX32_CONST(25);
        this->m_step_counter = 0;
        this->m_step++;
        play_bank3_sound_at_position(BOWSER_SND_LEAP, &m_cam_space_pos);
    } else if (k == 1) {
        if (!bowser_land())
            return;
        this->m_step++;
    } else {
        if (bowser_is_anim_at_last_frame())
            this->m_state = BOWSER_STATE_IDLE;
    }
}

void daKpa_c::act_hit_edge()
{
    this->m_horz_speed = 0;
    if (this->m_timer == 0) {
        this->m_step_counter = 0;
    }
    init_animation(ANIM_STRETCH, ANIM_PLAY_ONCE);
    int r = bowser_is_anim_at_last_frame();
    if (r != 0) {
        this->m_state = BOWSER_STATE_TURN_IN_PLACE;
    }
}

void daKpa_c::act_spit_fire_onto_floor()
{
    if (this->m_timer == 0) {
        daPly_c* player = this->m_target_player;
        if (player == 0 || player->get_health() > KPA_LOW_HEALTH) {
            u32 rnd = random_int_internal(&g_actor_rng.value);
            u32 hi = rnd >> 16;
            u32 m = hi % KPA_CHANCE_DIVISOR;
            this->m_fireball_shots = (char)((m % KPA_MAX_FIREBALL_SHOTS) + 1);
        } else {
            this->m_fireball_shots = KPA_MAX_FIREBALL_SHOTS;
        }
    }
    if ((int)this->m_anm_model.file == (int)g_koopa_fire2_animation_file.file_ptr) {
        if (this->m_anm_model.will_hit_frame(KPA_FLOOR_FIRE_FRAME)) {
            FxVec3 pos = m_pos;
            Vector316 dir = m_angle;
            pos.x += FX_SinIdx((u16)dir.y >> 4) * KPA_FLOOR_FIRE_MOUTH_OFFSET;
            pos.y += FX32_CONST(88);
            pos.z += FX_CosIdx((u16)dir.y >> 4) * KPA_FLOOR_FIRE_MOUTH_OFFSET;
            dir.x = FX32_CONST(1);
            spawn_fireball(pos, &dir, FX32_CONST(30), FX32_CONST(10), 0);
            play_bank3_sound_at_position(BOWSER_SND_FIREBALL, &m_cam_space_pos);
        }
    }
    if (bowser_is_anim_at_last_frame() != 0) {
        if ((int)this->m_anm_model.file == (int)g_koopa_fire2_animation_file.file_ptr) {
            this->m_step++;
            if (this->m_step >= this->m_fireball_shots) {
                this->m_state = BOWSER_STATE_IDLE;
            }
        } else {
            init_animation(ANIM_FIRE2, 0);
        }
        this->m_anm_model.curr_frame = 0;
    }
}

int daKpa_c::turn_on_timer(unsigned short min_frames, int turn_step)
{
    int done;
    unsigned char step = this->m_step;
    if (step == 0) {
        init_animation(ANIM_WALK_ST, ANIM_PLAY_ONCE);
        if (bowser_is_anim_at_last_frame() != 0) {
            this->m_step++;
        }
    } else if (step == 1) {
        init_animation(ANIM_WALK_ED, ANIM_PLAY_ONCE);
        if (bowser_is_anim_at_last_frame() != 0) {
            this->m_step++;
        }
    } else {
        init_animation(BOWSER_ANIM_IDLE, 0);
    }
    done = 0;
    this->m_horz_speed = 0;
    this->m_angle.y += turn_step;
    if (this->m_timer >= min_frames)
        done = 1;
    return done;
}

void daKpa_c::act_turn_from_edge()
{
    int finished_value = turn_on_timer(KPA_TURN_FROM_EDGE_FRAMES, DEG(2.8125));
    if (finished_value != 0) {
        this->m_state = BOWSER_STATE_IDLE;
    }
}

void daKpa_c::act_charge_mario()
{
    if (this->m_timer == 0)
        this->m_horz_speed = 0;

    switch (this->m_step) {
        case CHARGE_STEP_START:
            init_animation(ANIM_DUSH_ST, ANIM_PLAY_ONCE);
            this->m_step_counter = 0;
            if (bowser_is_anim_at_last_frame() != 0)
                this->m_step = CHARGE_STEP_DASH;
            break;
        case CHARGE_STEP_DASH:
            init_animation(ANIM_DUSH, 0);
            this->m_horz_speed = FX32_CONST(42);
            if (bowser_is_anim_at_last_frame() != 0) {
                this->m_step_counter++;
                if (this->m_step_counter > KPA_CHARGE_MAX_STEPS)
                    this->m_step = CHARGE_STEP_BRAKE;
                if (this->m_step_counter >= KPA_CHARGE_MIN_STEPS) {
                    if (this->get_subtraction(this->m_angle_to_target, this->m_angle.y) > DEG(45)) {
                        this->m_step = CHARGE_STEP_BRAKE;
                        this->m_particle_handle = 0;
                    }
                }
            }
            approach_linear(this->m_angle.y, this->m_angle_to_target, DEG(2.8125));
            break;
        case CHARGE_STEP_BRAKE:
            this->m_step_counter = 0;
            init_animation(ANIM_DUSH_ED, ANIM_PLAY_ONCE);
            this->m_particle_handle = ParticleFx::EffectSystem::New(
                    this->m_particle_handle,
                    PTCL_SLIDE_DUST,
                    this->m_pos.x,
                    this->m_pos.y + FX32_CONST(50),
                    this->m_pos.z,
                    0,
                    0
            );
            if (approach_linear(this->m_horz_speed, 0, FX32_ONE) != 0)
                this->m_step = CHARGE_STEP_SETTLE;
            break;
        case CHARGE_STEP_SETTLE:
            this->m_horz_speed = 0;
            if (bowser_is_anim_at_last_frame() != 0) {
                if (this->m_variant_id == BOWSER_FIGHT_SKY)
                    this->m_timer = KPA_CHARGE_SETTLE_FRAMES_SKY;
                else
                    this->m_timer = KPA_CHARGE_SETTLE_FRAMES;
                if (this->m_step_counter > this->m_timer) {
                    this->m_state = BOWSER_STATE_IDLE;
                    this->m_anim_speed = FX32_CONST(1.0);
                }
                this->m_step_counter++;
            }
            break;
        default:
            break;
    }

    if (this->m_with_mesh_clsn.is_on_ground())
        return;
    this->m_state = BOWSER_STATE_PLAY_ANIM_1B;
    this->m_pos = this->m_last_ground_pos;
    this->m_horz_speed = 0;
}

int daKpa_c::check_hit_mine()
{
    FxVec3 v;
    dActor_c* closest = this->closest_with_actor_id(BOWSER_ACTOR_KIRAI);
    if (closest) {
        v.x = this->m_pos.x;
        v.y = this->m_pos.y;
        v.z = this->m_pos.z;
        if (((daKirai_c*)closest)->is_in_trigger_range(&v)) {
            ((daKirai_c*)closest)->explode();
            return 1;
        }
    }
    return 0;
}

void daKpa_c::act_thrown()
{
    if (this->m_timer < KPA_ACT_THROWN_TIMER_FRAMES_LIMIT) {
        this->m_step_counter = 0;
    }

    int reference_y = this->m_pos.y;
    if (this->m_pos.y > this->m_home_pos.y) {
        FxVec3 v;
        dBgCh_Gnd rg;
        int base = this->m_home_pos.y;
        int zz = this->m_pos.z;
        int xx = this->m_pos.x;
        int yy = base + FX32_CONST(150);
        v.x = xx;
        v.y = yy;
        v.z = zz;
        rg.set_obj_and_pos(v, this);
        if (rg.detect_clsn() != 0) {
            int hy = rg.clsn_y;
            if (hy >= this->m_home_pos.y - FX32_CONST(100))
                reference_y = hy;
        }
    }

    if (this->m_step == 0) {
        init_animation(ANIM_HOLD, 0);

        int dy = this->m_pos.y - reference_y;
        if (dy > FX32_CONST(200) || this->m_dist_to_center > FX32_CONST(3500)) {
            if (this->m_horz_speed >= FX32_CONST(30)) {
                approach_linear(this->m_horz_speed, FX32_CONST(30), FX32_CONST(4));
            }
        }

        bounce_effects(&this->m_step_counter);

        if (this->m_with_mesh_clsn.is_on_ground() != 0) {
            if (this->m_with_mesh_clsn.just_hit_ground() == 0) {
                this->m_horz_speed = 0;
                this->m_bounce_on_land = 0;
                this->m_step++;
                init_animation(ANIM_STAND_UP, ANIM_PLAY_ONCE);
            }
        }
    } else {
        if (bowser_is_anim_at_last_frame() != 0) {
            this->m_state = BOWSER_STATE_IDLE;
        }
    }

    if (check_hit_mine() != 0) {
        this->m_health--;
        if (this->m_health <= 0) {
            this->m_state = BOWSER_STATE_DEFEATED;
        } else {
            this->m_state = BOWSER_STATE_HURT_HOP;
        }
    }
}

void daKpa_c::set_goal_invisible()
{
    this->m_target_opacity = 0;
    if (this->m_opacity != 0)
        return;
    this->m_horz_speed = 0;
    this->m_speed.y = 0;
    this->m_pos.y = this->m_home_pos.y - FX32_CONST(1000);
    if (vec3_horz_len(&m_pos) < FX32_CONST(3800))
        return;
    {
        FxVec3 zero;
        int a;
        zero.x = 0;
        zero.y = 0;
        zero.z = 0;
        a = (unsigned short)vec3_horz_angle(&zero, &m_pos) >> 4;
        this->m_pos.x = FX_SinIdx(a) * KPA_ARENA_RADIUS;
        this->m_pos.z = FX_CosIdx(a) * KPA_ARENA_RADIUS;
    }
}

void daKpa_c::act_jump_onto_stage()
{
    FxVec3 pos;
    int hit;
    int ground;

    ground = this->m_home_pos.y - FX32_CONST(2000);
    hit = 0;
    if (this->m_pos.y >= this->m_home_pos.y) {
        dBgCh_Gnd rc;
        {
            int pz = this->m_pos.z;
            int py = this->m_home_pos.y + FX32_CONST(150);
            int px = this->m_pos.x;
            pos.x = px;
            pos.y = py;
            pos.z = pz;
        }
        rc.set_obj_and_pos(pos, this);
        if (rc.detect_clsn()) {
            ground = rc.clsn_y;
            if (rc.get_clsn_id() != -1)
                hit = 1;
        }
    }

    this->m_cond_flags |= BOWSER_COND_RECOVERING;

    switch (this->m_step) {
        case JUMP_ON_STEP_WAIT: {
            if (this->m_timer == 0) {
                this->m_angle.z = 0;
                this->m_angle.x = this->m_angle.z;
            }
            this->m_angle.x += DEG(11.25);
            this->m_angle.z += DEG(11.25);
            if ((this->m_angle.x & 0xffff) == 0)
                (this->m_step)++;
            set_goal_invisible();
            return;
        }
        case JUMP_ON_STEP_JUMP:
            init_animation(ANIM_JUMP1, ANIM_PLAY_ONCE);
            if ((((u32)this->m_anm_model.curr_frame << 4) >> 16) >= KPA_JUMP_RELEASE_FRAME) {
                this->m_angle.y = this->m_angle_to_center;
                this->m_prev_angle.y = this->m_angle.y;
                this->m_speed.y = FX32_CONST(40);
                play_bank3_sound_at_position(BOWSER_SND_LEAP, &m_cam_space_pos);
                this->m_vert_accel = 0;
                this->m_target_opacity = KPA_OPACITY_FULL;
                this->m_step_counter = 0;
                (this->m_step)++;
                return;
            }
            set_goal_invisible();
            return;
        case JUMP_ON_STEP_FALL: {
            int thr;
            if (this->m_variant_id == BOWSER_FIGHT_FIRE_SEA)
                thr = FX32_CONST(2300);
            else
                thr = FX32_CONST(2500);
            if (this->m_pos.y >= this->m_home_pos.y) {
                this->m_vert_accel = -FX32_CONST(1.0);
                if (this->m_dist_to_center < thr) {
                    int d = ground - this->m_home_pos.y;
                    if (d < 0)
                        d = -d;
                    if (d < FX32_CONST(100))
                        approach_linear(this->m_horz_speed, 0, FX32_CONST(5));
                    else
                        approach_linear(this->m_horz_speed, FX32_CONST(75), FX32_CONST(2));
                } else {
                    approach_linear(this->m_horz_speed, FX32_CONST(75), FX32_CONST(2));
                }
            }
            if (bowser_land()) {
                (this->m_step)++;
                if (hit == 0) {
                    spawn_shockwave();
                } else {
                    if (this->m_variant_id == BOWSER_FIGHT_SKY) {
                        this->m_state = BOWSER_STATE_JUMP;
                        this->m_anim_speed = FX32_CONST(4);
                        this->m_vert_accel = -FX32_CONST(2);
                    }
                }
                if (this->m_variant_id == BOWSER_FIGHT_FIRE_SEA) {
                    dActor_c* r;
                    this->m_state = BOWSER_STATE_ARENA_TILT;
                    r = dActor_c::find_with_actor_id(BOWSER_SPAWN_KOOPA2BG, 0);
                    if (r)
                        this->m_arena_bg_unique_id = r->unique_id;
                    this->m_vert_accel = -FX32_CONST(2);
                }
            }
            reset_fallen_off_stage();
            return;
        }
        case JUMP_ON_STEP_LAND:
            if (bowser_is_anim_at_last_frame() != 0) {
                this->m_state = BOWSER_STATE_IDLE;
                this->m_cond_flags &= ~BOWSER_COND_RECOVERING;
                this->m_vert_accel = -FX32_CONST(2);
            }
            return;
    }
}

void daKpa_c::act_dance()
{
    init_animation(ANIM_VEXING, 0);
    if (bowser_is_anim_at_last_frame() != 0) {
        this->m_state = BOWSER_STATE_IDLE;
    }
}

void daKpa_c::spawn_collectable()
{
    FxVec3 base = m_pos;
    base.y += FX32_CONST(50);

    md_cc_ac_pos_c.flags |= BOWSER_CC_DISABLED;

    if (m_variant_id == BOWSER_FIGHT_SKY) {
        FxVec3 pos = m_pos;
        pos.y += FX32_CONST(160);
        dActor_c::spawn(BOWSER_SPAWN_LAST_STAR, 7, pos, 0, m_area_id, -1);
    } else {
        ParticleFx::EffectSystem::new_simple(PTCL_BOWSER_DEFEAT_A, base.x, base.y, base.z);
        ParticleFx::EffectSystem::new_simple(PTCL_BOWSER_DEFEAT_B, base.x, base.y, base.z);
        daObjKey_c* key
                = (daObjKey_c*)dActor_c::spawn(BOWSER_SPAWN_OBJ_KEY, m_variant_id, m_pos, 0, m_area_id, -1);
        key->m_spin_speed = m_spin_speed;
        play_bank3_sound_at_position(BOWSER_SND_DEFEATED, &m_cam_space_pos);
    }
}

void daKpa_c::fly_back_dead()
{
    init_animation(ANIM_DAMAGE, ANIM_PLAY_ONCE);
    if (this->m_variant_id == BOWSER_FIGHT_SKY)
        this->m_horz_speed = -FX32_CONST(28);
    else
        this->m_horz_speed = -FX32_CONST(25);
    this->m_speed.y = FX32_CONST(80);
    this->m_vert_accel = -FX32_CONST(2);
    this->m_angle.y = (short)(this->m_angle_to_center + DEG(180));
    this->m_step_counter = 0;
    this->m_step += 1;
    this->md_cc_ac_pos_c.radius = FX32_CONST(180);
    play_bank3_sound_at_position(BOWSER_SND_LEAP, &m_cam_space_pos);
}

void daKpa_c::dead_bounce()
{
    this->m_airborne = 1;
    bounce_effects(&this->m_step_counter);
    if (this->m_with_mesh_clsn.just_hit_ground()) {
        if ((int)this->m_anm_model.file == (int)g_koopa_damage_animation_file.file_ptr) {
            init_animation(ANIM_DEAD_ST, ANIM_PLAY_ONCE);
        }
        this->m_horz_speed >>= 1;
    }
    if (this->m_with_mesh_clsn.is_on_ground()) {
        if (!this->m_with_mesh_clsn.just_hit_ground()) {
            this->m_horz_speed = 0;
            this->m_step++;
        }
    }
    loop_lay_down_animation();
}

int daKpa_c::dead_wait_for_mario()
{
    int r = 0;
    loop_lay_down_animation();
    if ((int)this->m_anm_model.file == (int)g_koopa_dead_animation_file.file_ptr) {
        if (this->m_target_player != 0) {
            int* target_pos = &this->m_target_player->m_pos.x;
            struct FxVec3 v;
            s16 ang;
            v.x = target_pos[0];
            v.y = target_pos[1];
            v.z = target_pos[2];
            ang = this->m_target_player->m_angle.y;
            if (vec3_horz_dist(&m_pos, &v) < FX32_CONST(600)) {
                if (this->get_subtraction(ang, this->m_angle_to_target) > DEG(135))
                    r = 1;
            }
        }
    }
    this->m_step_counter = 0;
    return r;
}

int daKpa_c::dead_twirl_up()
{
    int done = 0;
    FxVec3 pos = m_pos;
    pos.y += FX32_CONST(50);

    m_particle_handle
            = ParticleFx::EffectSystem::New(m_particle_handle, KPA_PTCL_DEFEAT_TWIRL, pos.x, pos.y, pos.z, 0, 0);

    if (this->m_scale.x < 0xccc) {
        this->m_spin_speed += 0x80;
    }

    if (this->m_scale.x > 0x334) {
        this->m_scale.x -= FX32_CONST(0.02);
        this->m_scale.z -= FX32_CONST(0.02);
    } else {
        this->m_scale.y -= 0x29;
        this->m_speed.y = FX32_CONST(10);
        this->m_vert_accel = 0;
    }

    if (this->m_scale.y < FX32_CONST(0.5))
        done = 1;

    this->m_angle.y += this->m_spin_speed;

    if (this->m_opacity > KPA_TWIRL_FADE_STEP) {
        this->m_opacity -= KPA_TWIRL_FADE_STEP;
    }

    if (done == 0) {
        if (this->m_sound_id != BOWSER_SND_SHRINK_LOOP)
            this->m_sound_handle = 0;
        this->m_sound_id = BOWSER_SND_SHRINK_LOOP;
        this->m_sound_handle = Audio::play_long(
                this->m_sound_handle, KPA_SOUND_BANK, this->m_sound_id, this->m_cam_space_pos, 0
        );
    }
    return done;
}

void daKpa_c::dead_hide()
{
    int y = this->m_pos.y;

    this->m_pos.x = 0;
    this->m_pos.y = y;
    this->m_pos.z = 0;
    this->m_scale.x = 0;
    this->m_scale.y = 0;
    this->m_scale.z = 0;
    this->m_horz_speed = 0;
    this->m_speed.y = 0;
    this->m_vert_accel = 0;
    this->m_drops_shadow = 0;
    this->md_cc_ac_pos_c.flags |= BOWSER_CC_DISABLED;
}

int daKpa_c::dead_default_stage_ending()
{
    int ret = 0;
    u16 outer = this->m_step_counter;

    if (outer <= 1) {
        u8 inner;

        if (outer == 0) {
            this->m_step_counter++;
            this->m_talk_step = 0;
        }

        inner = this->m_talk_step;
        switch (inner) {
            case BOWSER_TALK_STEP_START:
                if (this->m_target_player->start_talk(*this, 1)) {
                    Audio::change_music_volume(SOUND_VOLUME_DUCKED, FX32_CONST(21.4));
                    this->m_talk_step++;
                }
                break;

            case BOWSER_TALK_STEP_MESSAGE:
                if (this->m_target_player->get_talk_state() == PLAYER_TALK_STARTING) {
                    int msg = (this->m_variant_id == BOWSER_FIGHT_DARK_WORLD) ? KPA_MSG_DEFEATED_DARK_WORLD
                                                                              : KPA_MSG_DEFEATED_OTHER;
                    if (this->m_target_player->show_message(
                                *this, msg, &m_pos, 0, KPA_TALK_CAMERA_HOLD_SCRIPT
                        ))
                        this->m_talk_step++;
                }
                break;

            case BOWSER_TALK_STEP_WAIT_END:
                if (this->m_target_player->get_talk_state() == PLAYER_TALK_NONE) {
                    this->m_step_counter++;
                    this->m_talk_step++;
                    init_animation(ANIM_DEAD_ED, ANIM_PLAY_ONCE);
                    Audio::stop_loaded_music_layer1(MUSIC_FADE_FRAMES);
                    Audio::change_music_volume(SOUND_VOLUME_MAX, FX32_CONST(7.1333));
                }
                break;
        }
    } else {
        if (dead_twirl_up()) {
            dead_hide();
            spawn_collectable();
            ret = 1;
        }
    }

    return ret;
}

int daKpa_c::dead_final_stage_ending()
{
    int ret = 0;
    unsigned short mode = this->m_step_counter;
    FxVec3 pos;

    if (mode <= 1) {
        if (mode == 0) {
            this->m_step_counter++;
            this->m_talk_step = 0;
        }

        switch (this->m_talk_step) {
            case BOWSER_TALK_STEP_START:
                if (this->m_target_player->start_talk(*this, 1))
                    this->m_talk_step++;
                break;

            case BOWSER_TALK_STEP_MESSAGE:
                if (this->m_target_player->get_talk_state() == PLAYER_TALK_STARTING) {
                    unsigned m = (count_stars() != KPA_TOTAL_STARS) ? KPA_MSG_LAST_STAR
                                                                 : KPA_MSG_LAST_STAR_ALL_STARS;
                    if (this->m_target_player->show_message(
                                *this, m, &m_pos, 0, KPA_TALK_CAMERA_HOLD_SCRIPT
                        )) {
                        this->m_talk_step++;
                        DialogMessage::prepare_talk();
                    }
                }
                break;

            case BOWSER_TALK_STEP_WAIT_END:
                if (this->m_target_player->get_talk_state() == PLAYER_TALK_NONE) {
                    Audio::stop_loaded_music_layer1(MUSIC_FADE_FRAMES);
                    spawn_collectable();
                    this->m_step_counter++;
                    this->m_talk_step++;
                    init_animation(ANIM_DEAD_ED, ANIM_PLAY_ONCE);
                }
                break;
        }
    } else {
        if (this->m_opacity > KPA_ENDING_FADE_STEP) {
            this->m_opacity -= KPA_ENDING_FADE_STEP;
            pos = m_pos;
            pos.y += FX32_CONST(50);
            m_particle_handle = ParticleFx::EffectSystem::New(
                    m_particle_handle, KPA_PTCL_DEFEAT_TWIRL, pos.x, pos.y, pos.z, 0, 0
            );
        } else {
            dead_hide();
            ret = 1;
        }
    }

    return ret;
}

void daKpa_c::act_dead()
{
    switch (this->m_step) {
        case DEAD_STEP_FLY_BACK:
            fly_back_dead();
            break;
        case DEAD_STEP_BOUNCE:
            dead_bounce();
            break;
        case DEAD_STEP_WAIT_FOR_MARIO:
            if (dead_wait_for_mario() == 0)
                break;
            this->m_step_counter = 0;
            if (this->m_variant_id == BOWSER_FIGHT_SKY) {
                this->m_step = DEAD_STEP_FINAL_STAGE_ENDING;
                break;
            }
            this->m_step++;
            break;
        case DEAD_STEP_STAGE_ENDING:
            if (dead_default_stage_ending() == 0)
                break;
            this->m_step++;
            break;
        case DEAD_STEP_FINAL_STAGE_ENDING:
            if (dead_final_stage_ending() != 0)
                this->m_step++;
            break;
        case DEAD_STEP_FINAL_DONE:
            break;
    }
}

void daKpa_c::tilt_platform(int tilt_speed)
{
    daKpa2Bg_c* arena = (daKpa2Bg_c*)dActor_c::find_with_id(this->m_arena_bg_unique_id);
    if (arena == 0)
        return;
    s16 angle = m_angle_to_center + DEG(180);
    arena->m_angle_x_speed = (tilt_speed * FX_CosIdx((u16)angle >> 4)) >> 12;
    arena->m_angle_z_speed = (tilt_speed * -FX_SinIdx((u16)angle >> 4)) >> 12;
}

void daKpa_c::act_tilt_lava_platform()
{
    daKpa2Bg_c* found;
    int i;
    int flag;
    const short* p;
    this->m_speed.y = this->m_terminal_velocity;
    found = (daKpa2Bg_c*)dActor_c::find_with_id(this->m_arena_bg_unique_id);
    if (found == 0) {
        this->m_state = BOWSER_STATE_IDLE;
        return;
    }
    p = s_bowsertilt_platform_data[0];
    i = 0;
    flag = 1;
    while (p[2] != 0) {
        int timer = this->m_timer;
        if (timer < p[2]) {
            short a = s_bowsertilt_platform_data[i][0];
            short b = s_bowsertilt_platform_data[i][1];
            int v;
            if (a > 0) {
                v = (short)(b * (s_bowsertilt_platform_data[i][2] - 1 - timer));
            } else {
                i -= 1;
                v = (short)(b * (timer - s_bowsertilt_platform_data[i][2]));
            }
            tilt_platform(v);
            if (v != 0 && (this->m_timer & 1)) {
                found->play_tilt_sound();
            }
            flag = 0;
            break;
        }
        p += KPA_TILT_ROW_SHORTS;
        i += 1;
    }
    if (flag != 0) {
        short* q = &found->m_angle.x;
        this->m_state = BOWSER_STATE_IDLE;
        found->m_angle_x_speed = 0;
        found->m_angle_y_speed = 0;
        found->m_angle_z_speed = 0;
        q[0] = 0;
        q[1] = 0;
        q[2] = 0;
        this->m_speed.y = 0;
    }
}

int daKpa_c::check_fallen_off_stage()
{
    int state = this->m_state;
    if (state != BOWSER_STATE_RECOVER && state != BOWSER_STATE_ARENA_TILT) {
        if (this->m_pos.y < this->m_home_pos.y - FX32_CONST(1000))
            return 1;
        this->m_with_mesh_clsn.is_on_ground();
    }
    return 0;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == BOWSER_SPAWN_PLAYER;
}

void daKpa_c::free_update()
{
    this->m_hold_step = 0;
    u32 id;
    if (this->m_state != BOWSER_STATE_DEFEATED && (id = this->md_cc_ac_pos_c.other_owner) != 0) {
        daPly_c* f = static_cast<daPly_c*>(dActor_c::find_with_id(id));
        if (f != 0) {
            if (is_player_actor(f)) {
                FxVec3 v;
                v.x = this->m_pos.x;
                v.y = this->m_pos.y;
                v.z = this->m_pos.z;
                f->hurt(v, KPA_HURT_DAMAGE, FX32_CONST(8), 1, 0, 1);
            }
        }
    }

    s32 idx = this->m_state;
    (this->*s_bowser_state_table[idx].pmf)();

    this->m_timer++;
    if (this->m_state != idx) {
        this->m_step = 0;
        this->m_timer = 0;
    }

    this->update_pos(&this->md_cc_ac_pos_c);

    if (this->m_variant_id == BOWSER_FIGHT_FIRE_SEA)
        d_bg_ch_actr_update_continuous_except_slot0_veneer(&this->m_with_mesh_clsn);
    else
        d_bg_ch_actr_update_continuous_veneer(&this->m_with_mesh_clsn);

    if (this->m_with_mesh_clsn.is_on_ground()) {
        void* fr = this->m_with_mesh_clsn.get_floor_result();
        ((dBgPi*)fr)->surface.copy_normal_to(this->m_ground_normal);
        this->m_last_ground_pos = this->m_pos;
        if (this->m_bounce_on_land != 0 && this->m_with_mesh_clsn.just_hit_ground()) {
            this->m_speed.y = (this->m_speed.y * -KPA_BOUNCE_PERCENT) / 100;
            if (this->m_speed.y >= FX32_CONST(20))
                this->m_speed.y = FX32_CONST(20);
        } else if (this->m_ground_normal.y != 0) {
            this->m_speed.y
                    = -(FX_Div(FX_MUL(this->m_ground_normal.x, this->m_speed.x)
                                       + FX_MUL(this->m_ground_normal.z, this->m_speed.z),
                               this->m_ground_normal.y)
                        + FX32_CONST(8));
        }
    }

    if (s_state_keeps_on_stage[idx] != 0) {
        if (!this->m_with_mesh_clsn.is_on_ground()) {
            m_pos = m_last_ground_pos;
            m_pos.x += FX_SinIdx((u16)m_angle_to_center >> 4) << 3;
            m_pos.z += FX_CosIdx((u16)m_angle_to_center >> 4) << 3;
        } else {
            this->m_last_ground_pos = this->m_pos;
        }
    }

    if (check_fallen_off_stage() == 0)
        return;
    this->m_state = BOWSER_STATE_RECOVER;
    this->m_step = 0;
    this->m_timer = 0;
}

void daKpa_c::held_update()
{
    int v;
    short a;
    this->m_cond_flags &= ~BOWSER_COND_BREATHING;

    switch (this->m_hold_step) {
        case HOLD_STEP_GRAB:
            this->md_cc_ac_pos_c.flags |= BOWSER_CC_DISABLED;
            play_bank3_sound_at_position(BOWSER_SND_GRABBED, &m_cam_space_pos);
            this->m_state = BOWSER_STATE_THROWN;
            init_animation(ANIM_HOLD_ST, 0);
            this->m_anim_speed = FX32_CONST(1.0);
            (this->m_hold_step)++;
            break;
        case HOLD_STEP_ANIM:
            if (bowser_is_anim_at_last_frame()) {
                init_animation(ANIM_HOLD, 0);
                (this->m_hold_step)++;
            }
            break;
        case HOLD_STEP_SWING:
            break;
    }

    this->m_swing_speed = this->m_grabbed_player->m_angle_y_speed;
    v = this->m_swing_speed;
    a = this->m_grabbed_player->m_angle.y;
    if (v < 0) {
        v = -v;
    }
    this->m_angle.x = -v;
    this->m_angle.y = a;

    m_pos = m_grabbed_player->m_pos;
    m_pos.x += FX_SinIdx((u16)a >> 4) * KPA_HELD_OFFSET;
    m_pos.y += FX32_CONST(24) - FX_SinIdx((u16)m_angle.x >> 4) * KPA_HELD_OFFSET;
    m_pos.z += FX_CosIdx((u16)a >> 4) * KPA_HELD_OFFSET;
}

void daKpa_c::thrown_dropped_update()
{
    int v;
    daKpaTail_c* tail;

    init_animation(ANIM_THROW, ANIM_PLAY_ONCE);
    if (this->m_hold_state == BOWSER_HOLD_RELEASE_AFTER_ANIM) {
        if (bowser_is_anim_at_last_frame() == 0)
            return;
    }
    this->m_hold_step = 0;
    this->m_hold_state = BOWSER_HOLD_NONE;
    this->md_cc_ac_pos_c.flags &= ~BOWSER_CC_DISABLED;
    this->m_state = BOWSER_STATE_THROWN;
    v = this->m_swing_speed;
    if (v < 0)
        v = -v;
    v = v * KPA_SWING_TO_THROW / KPA_SWING_RANGE;
    if (v > KPA_FAST_THROW_SPEED)
        v = v * KPA_FAST_THROW_BOOST / KPA_CHANCE_DIVISOR;
    this->m_horz_speed = v * FX_CosIdx((u16)m_angle.x >> 4);
    this->m_speed.y = -v * FX_SinIdx((u16)m_angle.x >> 4);
    tail = (daKpaTail_c*)dActor_c::find_with_id(this->m_tail_unique_id);
    if (tail != 0) {
        tail->m_state = BOWSER_TAIL_COOLDOWN;
        tail->m_timer = 0;
    }
    this->m_angle.x = 0;
    this->m_timer = 0;
    this->m_step = 0;
    this->m_with_mesh_clsn.clear_ground_flag();
}

void daKpa_c::bowser_loop()
{
    FxVec3 zero;
    zero.x = 0;
    zero.y = 0;
    zero.z = 0;
    this->m_dist_to_center = vec3_horz_dist(&this->m_pos, &zero);
    this->m_angle_to_center = vec3_horz_angle(&this->m_pos, &zero);

    int to_target = this->get_subtraction(this->m_angle.y, this->m_angle_to_target);
    int to_center = this->get_subtraction(this->m_angle.y, this->m_angle_to_center);

    this->m_cond_flags &= ~KPA_COND_FACING_MASK;
    if (to_target < DEG(45))
        this->m_cond_flags |= BOWSER_COND_FACING_TARGET;
    if (to_center < DEG(78.75))
        this->m_cond_flags |= BOWSER_COND_FACING_CENTER;
    if (this->m_dist_to_center < FX32_CONST(1000))
        this->m_cond_flags |= BOWSER_COND_NEAR_CENTER;
    if (this->m_dist_to_target < FX32_CONST(850))
        this->m_cond_flags |= BOWSER_COND_TARGET_NEAR;

    (this->*s_bowser_hold_state_table[this->m_hold_state].pmf)();

    if (this->m_state == BOWSER_STATE_DEFEATED)
        return;

    unsigned char cur = this->m_opacity;
    unsigned char target = this->m_target_opacity;
    if (target == cur)
        return;
    if (target > cur) {
        int v = cur + KPA_OPACITY_STEP;
        if (v >= KPA_OPACITY_FULL) {
            this->m_opacity = KPA_OPACITY_FULL;
            return;
        }
        this->m_opacity += KPA_OPACITY_STEP;
        return;
    }
    {
        int v = cur - KPA_OPACITY_STEP;
        if (v <= 0) {
            this->m_opacity = 0;
        } else {
            this->m_opacity -= KPA_OPACITY_STEP;
        }
    }
}

void daKpa_c::init_fight_state()
{
    this->m_pick_toggle = 1;
    this->m_opacity = KPA_OPACITY_FULL;
    this->m_target_opacity = KPA_OPACITY_FULL;
    if (this->m_variant_id == BOWSER_FIGHT_VARIANT_UNUSED)
        this->m_variant_id = BOWSER_FIGHT_DARK_WORLD;
    this->m_health = s_health_by_variant[this->m_variant_id];
    this->m_state = BOWSER_STATE_INTRO_WAIT;
    this->m_hold_state = BOWSER_HOLD_NONE;
    this->m_unused_word = 0;
    this->m_airborne = 0;
}

void daKpa_c::on_tail_released()
{
    this->m_bounce_on_land = 1;
    this->m_grabbed_player = 0;
}

void daKpa_c::set_tangible(int enable)
{
    if (enable)
        this->md_cc_ac_pos_c.flags &= ~BOWSER_CC_DISABLED;
    else
        this->md_cc_ac_pos_c.flags |= BOWSER_CC_DISABLED;
}

void daKpa_c::loop_lay_down_animation()
{
    int finished_value = this->m_anm_model.finished();
    if (!finished_value)
        return;
    if ((int)this->m_anm_model.file != (int)g_koopa_dead_st_animation_file.file_ptr)
        return;
    init_animation(ANIM_DEAD, 0);
}

int daKpa_c::update_intro_camera()
{
    dCamera_c* cam = g_camera;
    daPly_c* player = this->closest_player();
    struct FxVec3 sp;
    struct FxVec3* pv;
    int dist;
    int v;
    int k;
    int d;

    if (player == 0)
        return 1;

    switch (this->m_cutscene_step) {
        case INTRO_CAM_STEP_START:
            cam->hold_for_script();
            pv = &((dActor_c*)player)->m_pos;
            sp = *pv;
            sp.y = this->m_pos.y;
            cam->set_look_at(sp);
            this->m_cam_look_at = sp;
            dist = vec3_horz_dist(&m_pos, &sp);
            k = (unsigned short)(short)(vec3_horz_angle(&m_pos, &sp) - DEG(45)) >> 4;
            v = FX_MUL(dist, FX32_CONST(0.625));
            this->m_cam_pos.x = this->m_pos.x + FX_MUL(v, FX_SinIdx(k));
            this->m_cam_pos.y = this->m_pos.y + FX32_CONST(200);
            this->m_cam_pos.z = this->m_pos.z + FX_MUL(v, FX_CosIdx(k));
            cam->set_pos(this->m_cam_pos);
            this->m_cutscene_step++;
            break;
        case INTRO_CAM_STEP_WAIT_LANDED:
            camera_ease_out_toward(cam, &cam->lookAt, &this->m_cam_look_at);
            if (player->is_in_air() != 0)
                this->m_cutscene_timer = 0;
            else
                this->m_cutscene_timer++;
            if (this->m_cutscene_timer > KPA_UPDATE_INTRO_CAMERA_CUTSCENE_TIMER_FRAMES_LIMIT)
                this->m_cutscene_step++;
            break;
        case INTRO_CAM_STEP_SWING:
            pv = &((dActor_c*)player)->m_pos;
            sp = *pv;
            dist = vec3_horz_dist(&m_pos, &sp);
            d = FX_MUL(dist, FX32_CONST(0.375));
            if (d < FX32_CONST(500))
                d = FX32_CONST(500);
            k = (unsigned short)(short)(vec3_horz_angle(&m_pos, &sp) - DEG(22.5)) >> 4;
            sp.x = this->m_pos.x + FX_MUL(d, FX_SinIdx(k));
            sp.z = this->m_pos.z + FX_MUL(d, FX_CosIdx(k));
            approach_linear(this->m_cam_pos.x, sp.x, FX32_CONST(4));
            approach_linear(this->m_cam_pos.z, sp.z, FX32_CONST(4));
            approach_linear(this->m_cam_look_at.x, this->m_pos.x, FX32_CONST(30));
            approach_linear(this->m_cam_look_at.z, this->m_pos.z, FX32_CONST(30));
            camera_ease_out_toward(cam, &cam->pos, &this->m_cam_pos);
            if (camera_ease_out_toward(cam, &cam->lookAt, &this->m_cam_look_at) != 0)
                this->m_cutscene_step++;
            break;
        case INTRO_CAM_STEP_LOOK_AT_BOWSER: {
            int ty, tz, tx;
            tz = FX_CosIdx((u16)this->m_angle.y >> 4) * KPA_INTRO_CAM_LOOK_OFFSET + this->m_pos.z;
            ty = this->m_pos.y + FX32_CONST(250);
            tx = FX_SinIdx((u16)this->m_angle.y >> 4) * KPA_INTRO_CAM_LOOK_OFFSET + this->m_pos.x;
            sp.x = tx;
            sp.y = ty;
            sp.z = tz;
        }
            approach_linear(this->m_cam_look_at.x, sp.x, FX32_CONST(10));
            approach_linear(this->m_cam_look_at.y, sp.y, FX32_CONST(10));
            approach_linear(this->m_cam_look_at.z, sp.z, FX32_CONST(10));
            if (camera_ease_out_toward(cam, &cam->lookAt, &this->m_cam_look_at) != 0)
                return 1;
            break;
        case INTRO_CAM_STEP_RELEASE:
            cam->m_flags &= ~CAMERA_FLAG_SCRIPT_HOLD;
            break;
        default:
            break;
    }
    return 0;
}

void daKpa_c::init_animation(int idx, int anim_flags)
{
    this->m_anm_model.set_anim((BCAFile*)(s_koopa_animation_files[idx]->file_ptr), anim_flags, FX32_ONE, 0);
    switch (idx) {
        case ANIM_DAMAGE2_ST:
            dExtAnmTexPat_c::prepare(
                    *(BMDFile*)s_koopa_model_file.file_ptr,
                    *(BTPFile*)g_koopa_damage2_st_texture_sequence_file.file_ptr
            );
            this->m_texture_sequence.set_file(
                    *(BTPFile*)g_koopa_damage2_st_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
            );
            this->m_texture_sequence.set_flags(ANIM_PLAY_ONCE);
            return;
        case ANIM_DAMAGE2_ED:
            dExtAnmTexPat_c::prepare(
                    *(BMDFile*)s_koopa_model_file.file_ptr,
                    *(BTPFile*)g_koopa_damage2_ed_texture_sequence_file.file_ptr
            );
            this->m_texture_sequence.set_file(
                    *(BTPFile*)g_koopa_damage2_ed_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
            );
            this->m_texture_sequence.set_flags(ANIM_PLAY_ONCE);
            return;
        case ANIM_DEAD:
        case ANIM_DEAD_ST:
            dExtAnmTexPat_c::prepare(
                    *(BMDFile*)s_koopa_model_file.file_ptr,
                    *(BTPFile*)g_koopa_dead_texture_sequence_file.file_ptr
            );
            this->m_texture_sequence.set_file(
                    *(BTPFile*)g_koopa_dead_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
            );
            this->m_texture_sequence.set_flags(ANIM_LOOP);
            return;
        case ANIM_THROW:
            dExtAnmTexPat_c::prepare(
                    *(BMDFile*)s_koopa_model_file.file_ptr,
                    *(BTPFile*)g_koopa_throw_texture_sequence_file.file_ptr
            );
            this->m_texture_sequence.set_file(
                    *(BTPFile*)g_koopa_throw_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
            );
            this->m_texture_sequence.set_flags(ANIM_LOOP);
            return;
        case ANIM_HOLD_ST:
            dExtAnmTexPat_c::prepare(
                    *(BMDFile*)s_koopa_model_file.file_ptr,
                    *(BTPFile*)g_koopa_hold_texture_sequence_file.file_ptr
            );
            this->m_texture_sequence.set_file(
                    *(BTPFile*)g_koopa_hold_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
            );
            this->m_texture_sequence.set_flags(ANIM_PLAY_ONCE);
            return;
        case ANIM_DAMAGE:
        default:
            dExtAnmTexPat_c::prepare(
                    *(BMDFile*)s_koopa_model_file.file_ptr,
                    *(BTPFile*)g_koopa_wait_texture_sequence_file.file_ptr
            );
            this->m_texture_sequence.set_file(
                    *(BTPFile*)g_koopa_wait_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
            );
            this->m_texture_sequence.set_flags(ANIM_LOOP);
            return;
    }
}

int daKpa_c::get_mouth_fire_row()
{
    int anim = (int)this->m_anm_model.file;
    if (anim == (int)g_koopa_fire_st_animation_file.file_ptr) {
        unsigned int frame = ((unsigned int)this->m_anm_model.curr_frame << 4) >> 0x10;
        if (frame >= KPA_FIRE_ST_ROW_FIRST_FRAME)
            return frame - KPA_FIRE_ST_ROW_FIRST_FRAME;
    }
    if (anim == (int)g_koopa_fire_animation_file.file_ptr) {
        return (((unsigned int)this->m_anm_model.curr_frame << 4) >> 0x10) + KPA_FIRE_ROW_OFFSET;
    }
    return -1;
}

void daKpa_c::update_footfalls()
{
    int n = (unsigned short)((unsigned)this->m_anm_model.curr_frame >> 12);
    int was_in_window = this->m_footfall_latch != 0;
    int anim = (int)this->m_anm_model.file;
    int foot = 0;
    this->m_footfall_latch = 0;

    if (anim == (int)g_koopa_walk_animation_file.file_ptr) {
        if (n >= 0x14 && n <= 0x17)
            foot = KPA_FOOT_B;
        else if (n == 0x29 || n < 2)
            foot = 1;
    } else if (anim == (int)g_koopa_walk_ed_animation_file.file_ptr) {
        if (n >= 0xf && n <= 0x12)
            foot = KPA_FOOT_B;
    } else if (anim == (int)g_koopa_dush_st_animation_file.file_ptr) {
        if (n >= 0x1c)
            foot = 1;
    } else if (anim == (int)g_koopa_dush_animation_file.file_ptr) {
        if (n >= 6 && n <= 9)
            foot = KPA_FOOT_B;
        else if (n >= 0xf)
            foot = 1;
    } else if (anim == (int)g_koopa_vexing_animation_file.file_ptr) {
        if (n >= 0x10 && n <= 0x13)
            foot = 1;
        else if (n >= 0x1e && n <= 0x21)
            foot = KPA_FOOT_B;
        else if (n >= 0x2d && n <= 0x30)
            foot = 1;
    } else if (anim == (int)g_koopa_stand_up_animation_file.file_ptr) {
        if (n >= 0xa && n <= 0xd)
            foot = 1;
        else if (n >= 0x18 && n <= 0x1b)
            foot = KPA_FOOT_B;
    }

    if (foot == 0)
        return;
    this->m_footfall_latch = 1;
    if (was_in_window != 0)
        return;

    if (foot == 1) {
        FxVec3 dust = this->m_foot_pos_a;
        this->huge_landing_dust_at(dust, 0);
    } else {
        FxVec3 dust = this->m_foot_pos_b;
        this->huge_landing_dust_at(dust, 0);
    }
    Audio::Play(NCS_SEQARC_SCENE, BOWSER_SND_FOOTFALL, this->m_cam_space_pos);
    {
        FxVec3 quake;
        quake.x = this->m_pos.x;
        quake.y = this->m_pos.y;
        quake.z = this->m_pos.z;
        earthquake(quake, FX32_CONST(800));
    }
}

ModelFileRef s_koopa_model_file(ASSET_KOOPA_MODEL_BMD);
AnimationFileRef g_koopa_damage_animation_file(ASSET_KOOPA_DAMAGE_BCA);
AnimationFileRef g_koopa_damage2_st_animation_file(ASSET_KOOPA_DAMAGE2_ST_BCA);
AnimationFileRef g_koopa_damage2_ed_animation_file(ASSET_KOOPA_DAMAGE2_ED_BCA);
AnimationFileRef g_koopa_dead_animation_file(ASSET_KOOPA_DEAD_BCA);
AnimationFileRef g_koopa_dead_ed_animation_file(ASSET_KOOPA_DEAD_ED_BCA);
AnimationFileRef g_koopa_dead_st_animation_file(ASSET_KOOPA_DEAD_ST_BCA);
AnimationFileRef g_koopa_fire_animation_file(ASSET_KOOPA_FIRE_BCA);
AnimationFileRef g_koopa_fire_ed_animation_file(ASSET_KOOPA_FIRE_ED_BCA);
AnimationFileRef g_koopa_fire_st_animation_file(ASSET_KOOPA_FIRE_ST_BCA);
AnimationFileRef g_koopa_hold_animation_file(ASSET_KOOPA_HOLD_BCA);
AnimationFileRef g_koopa_hold_st_animation_file(ASSET_KOOPA_HOLD_ST_BCA);
AnimationFileRef g_koopa_jump1_animation_file(ASSET_KOOPA_JUMP1_BCA);
AnimationFileRef g_koopa_jump2_animation_file(ASSET_KOOPA_JUMP2_BCA);
AnimationFileRef g_koopa_stand_up_animation_file(ASSET_KOOPA_STAND_UP_BCA);
AnimationFileRef g_koopa_throw_animation_file(ASSET_KOOPA_THROW_BCA);
AnimationFileRef g_koopa_vexing_animation_file(ASSET_KOOPA_VEXING_BCA);
AnimationFileRef g_koopa_wait1_animation_file(ASSET_KOOPA_WAIT1_BCA);
AnimationFileRef g_koopa_walk_animation_file(ASSET_KOOPA_WALK_BCA);
AnimationFileRef g_koopa_walk_ed_animation_file(ASSET_KOOPA_WALK_ED_BCA);
AnimationFileRef g_koopa_walk_st_animation_file(ASSET_KOOPA_WALK_ST_BCA);
AnimationFileRef g_koopa_fire2_animation_file(ASSET_KOOPA_FIRE2_BCA);
AnimationFileRef g_koopa_fire3_animation_file(ASSET_KOOPA_FIRE3_BCA);
AnimationFileRef g_koopa_fire3_st_animation_file(ASSET_KOOPA_FIRE3_ST_BCA);
AnimationFileRef g_koopa_fire3_ed_animation_file(ASSET_KOOPA_FIRE3_ED_BCA);
AnimationFileRef g_koopa_dush_st_animation_file(ASSET_KOOPA_DUSH_ST_BCA);
AnimationFileRef g_koopa_dush_animation_file(ASSET_KOOPA_DUSH_BCA);
AnimationFileRef g_koopa_dush_ed_animation_file(ASSET_KOOPA_DUSH_ED_BCA);
AnimationFileRef g_koopa_stretch_animation_file(ASSET_KOOPA_STRETCH_BCA);
TexPatternFileRef g_koopa_damage2_st_texture_sequence_file(ASSET_KOOPA_DAMAGE2_ST_BTP);
TexPatternFileRef g_koopa_damage2_ed_texture_sequence_file(ASSET_KOOPA_DAMAGE2_ED_BTP);
TexPatternFileRef g_koopa_dead_texture_sequence_file(ASSET_KOOPA_DEAD_BTP);
TexPatternFileRef g_koopa_throw_texture_sequence_file(ASSET_KOOPA_THROW_BTP);
TexPatternFileRef g_koopa_wait_texture_sequence_file(ASSET_KOOPA_WAIT_BTP);
TexPatternFileRef g_koopa_hold_texture_sequence_file(ASSET_KOOPA_HOLD_BTP);

extern "C" {
extern const unsigned char s_health_by_variant[] = { 1, 1, 3, 0 };

extern const unsigned char s_state_keeps_on_stage[]
        = { 1, 0, 0, 1, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 0, 1, 1 };
extern SharedFileRef* const s_koopa_texture_sequence_files[]
        = { &g_koopa_damage2_st_texture_sequence_file, &g_koopa_damage2_ed_texture_sequence_file,
            &g_koopa_dead_texture_sequence_file,       &g_koopa_throw_texture_sequence_file,
            &g_koopa_wait_texture_sequence_file,       &g_koopa_hold_texture_sequence_file };

extern const short s_bowsertilt_platform_data[][3] = {
    { 1, 10, 40 },    { 0, 0, 74 },    { -1, -10, 114 }, { 1, -20, 134 }, { -1, 20, 154 },   { 1, 40, 164 },
    { -1, -40, 174 }, { 1, -80, 179 }, { -1, 80, 184 },  { 1, 160, 186 }, { -1, -160, 186 }, { 1, 0, 0 },
};
extern SharedFileRef* const s_koopa_animation_files[] = {
    &g_koopa_damage_animation_file,  &g_koopa_damage2_st_animation_file, &g_koopa_damage2_ed_animation_file,
    &g_koopa_dead_animation_file,    &g_koopa_dead_ed_animation_file,    &g_koopa_dead_st_animation_file,
    &g_koopa_fire_animation_file,    &g_koopa_fire_ed_animation_file,    &g_koopa_fire_st_animation_file,
    &g_koopa_hold_animation_file,    &g_koopa_hold_st_animation_file,    &g_koopa_jump1_animation_file,
    &g_koopa_jump2_animation_file,   &g_koopa_stand_up_animation_file,   &g_koopa_throw_animation_file,
    &g_koopa_vexing_animation_file,  &g_koopa_wait1_animation_file,      &g_koopa_walk_animation_file,
    &g_koopa_walk_ed_animation_file, &g_koopa_walk_st_animation_file,    &g_koopa_fire2_animation_file,
    &g_koopa_fire3_animation_file,   &g_koopa_fire3_st_animation_file,   &g_koopa_fire3_ed_animation_file,
    &g_koopa_dush_st_animation_file, &g_koopa_dush_animation_file,       &g_koopa_dush_ed_animation_file,
    &g_koopa_stretch_animation_file
};
s16 s_intro_talk_messages[] = { 0x00cc, 0x00ce, 0x00d0, 0 };
}

PmfEnt s_bowser_hold_state_table[4] = { { &daKpa_c::free_update },
                                        { &daKpa_c::held_update },
                                        { &daKpa_c::thrown_dropped_update },
                                        { &daKpa_c::thrown_dropped_update } };
PmfEnt s_bowser_state_table[20] = { { &daKpa_c::act_default },
                                    { &daKpa_c::act_thrown },
                                    { &daKpa_c::act_jump_onto_stage },
                                    { &daKpa_c::act_dance },
                                    { &daKpa_c::act_dead },
                                    { &daKpa_c::act_wait },
                                    { &daKpa_c::act_intro_walk },
                                    { &daKpa_c::act_charge_mario },
                                    { &daKpa_c::act_spit_fire_into_sky },
                                    { &daKpa_c::act_spit_fire_onto_floor },
                                    { &daKpa_c::act_hit_edge },
                                    { &daKpa_c::act_turn_from_edge },
                                    { &daKpa_c::act_hit_mine },
                                    { &daKpa_c::act_big_jump },
                                    { &daKpa_c::act_walk_to_mario },
                                    { &daKpa_c::act_breath_fire },
                                    { &daKpa_c::act_teleport },
                                    { &daKpa_c::act_quick_jump },
                                    { &daKpa_c::act_idle },
                                    { &daKpa_c::act_tilt_lava_platform } };
kpa_tail_state s_bowser_tail_state_table[3]
        = { &daKpaTail_c::act_free, &daKpaTail_c::act_cooldown, &daKpaTail_c::act_holding };
