enum DaTrsCAssetId {
    ASSET_BOSS_TERESA_BMD = 0x02cc,
    ASSET_BOSS_TERESA_FIRE_BCA = 0x02cd,
    ASSET_BOSS_TERESA_FIRE_ST_BCA = 0x02ce,
    ASSET_BOSS_TERESA_WAIT_BCA = 0x02cf,
    ASSET_TERESA_BMD = 0x0427,
    ASSET_TERESA_WAIT_BCA = 0x0428,
    ASSET_T_BASKET_BMD = 0x06c9
};

#pragma defer_codegen off

#include "game/game_common.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "base_types.h"
#include "game/actor/game_actor.h"
#include "game/actors/enemy/boo.h"
#include "game/actors/object/boo_cage.h"
#include "game/actors/object/big_boo_icon.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "game/camera/camera.h"
#include "engine/collision/terrain_query_ground.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/approach.h"
#include "engine/math/calc.h"
#include "engine/math/course_random.h"
#include "engine/save/save_section.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/matrix_stack.h"
#include "game/actors/item/coin.h"
#include "game/actors/object/mansion_trap_door.h"
#include "game/actors/enemy/piranha_fireball.h"

#define TRS_STAR_MARKER_TYPE 2

#define TRS_TERESA_POLYGON_ID 0x16

#define TRS_NUM_COURTYARD_BOO_TRIPLET_POSITIONS 3

#define TRS_BEGIN_DEFEAT_NO_CLSN_TIMER_FRAMES 10
#define TRS_UPDATE_CHILD_SPAWNER_STATE_TIMER_FRAMES_LIMIT 60
#define TRS_UPDATE_SCRIPTED_PATH_BOO_STATE_TIMER_FRAMES_LIMIT 6
#define TRS_UPDATE_KEY_BIG_BOO_RELOCATE_TIMER_FRAMES_LIMIT 90
#define TRS_UPDATE_KEY_BOO_RELOCATE_RELOCATE_TIMER_FRAMES_LIMIT 28
#define TRS_UPDATE_KEY_BOO_HIT_RELOCATE_TIMER_FRAMES 120
#define TRS_UPDATE_KEY_BOO_CHASE_RELOCATE_TIMER_FRAMES 120
#define TRS_UPDATE_BIG_BOO_APPROACH_STATE_TIMER_FRAMES_LIMIT 100
#define TRS_UPDATE_EMERGE_STATE_TIMER_FRAMES_LIMIT 30
#define TRS_VANISH_OR_APPEAR_CHASE_DELAY_FRAMES 30
#define TRS_STOP_CHASE_DELAY_FRAMES 30
#define TRS_BEHAVIOR_SOUND_TIMER_FRAMES_LIMIT 60

#define TRS_VARIANT_PARAM_MASK 0xf
#define TRS_HAD_BANK1_CAP_PARAM_SHIFT 0xc
#define TRS_HAD_BANK1_CAP_PARAM_MASK 0xf
#define TRS_CAP_IDX_PARAM_SHIFT 8
#define TRS_CAP_IDX_PARAM_MASK 0xf
#define TRS_PARAM1_PARAM_MASK 0xfff
#define TRS_STAR_ID_PARAM_SHIFT 8
#define TRS_STAR_ID_PARAM_MASK 0xf

#define TRS_MSG_UPDATE_DEFEATED 0xb5
#define TRS_MSG_UPDATE_DEFEATED_2 0xb4
#define TRS_MSG_BEHAVIOR 0x15a

#define TRS_POS_SHIFT 3
#define TRS_OPACITY_FULL 0xff

struct TrsBone {
    u8 pad_00[0x1a];
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    u8 pad_20[0x14];
};
typedef char TrsBoneSizeMustBe0x34[sizeof(TrsBone) == 0x34 ? 1 : -1];

struct TrsAngleTable {
    s16 angles[34];
    const void* typeinfo;
};
typedef char TrsAngleTableSizeMustBe0x48[sizeof(TrsAngleTable) == 0x48 ? 1 : -1];

extern "C" {
extern signed char g_current_sublevel;
extern unsigned char g_current_entrance_id;
extern const int s_death_mode_by_variant[16] = {
    1, 2, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 2, 1, 0, 1,
};
extern const int s_hurt_damage_by_variant[16] = {
    2, 2, 2, 0, 0, 3, 2, 0, 2, 2, 2, 0, 3, 3, 3, 3,
};
}
void load_key_models(int kind);
void unload_key_models(int kind);
unsigned char count_stars(void);
int is_star_collected_in_cur_level(int star_id);
u8 is_area_showing(int idx);

extern ModelFileRef g_teresa_model_file;
extern AnimationFileRef g_boss_teresa_fire_st_animation_file;
extern AnimationFileRef g_boss_teresa_fire_animation_file;
extern AnimationFileRef g_teresa_wait_animation_file;
extern AnimationFileRef g_boss_teresa_wait_animation_file;
extern ModelFileRef g_t_basket_model_file;
extern ModelFileRef g_boss_teresa_model_file;

extern ModelFileRef g_coin_blue_poly32_model_file;
extern ModelFileRef g_coin_red_poly32_model_file;
extern ModelFileRef g_coin_yellow_poly32_model_file;

extern "C" {
int camera_ease_out_toward(void* cam, void* out, void* target);
unsigned int sound_play_bank3_2_d(unsigned int a);
extern dCamera_c* g_camera;
extern void sound_set_range0(void);
extern const s16 s_key_boo_talk_messages[4] = { 223, 224, 225, 226 };
extern int g_mirror_luigi_fade;
extern const s16 s_key_boo_intro_messages[4] = { 219, 220, 221, 222 };
extern const s16 s_key_boo_intro_messages_alt[4] = { 235, 220, 221, 222 };
extern const s16 s_key_boo_turn_speed_by_hit_points[4] = { 0x380, 0x240, 0x180, 0x0 };
extern const int s_big_boo_clsn_scale_by_variant[3] = { 0x1000, 0xfa0, 0xee0 };
extern int g_music_volume;
extern u8 g_msg_box_open;
extern TrsAngleTable s_boo_hit_rotations;
}
void play_bank3_sound_at_position(unsigned int a, const FxVec3* p);

#include "game/actors/npc/mirror_luigi.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"
#include "game/player/player_dialog_ids.h"
#include "game/actor/enemy_defeat_ids.h"

#define TRS_SHADOW_MIN_OPACITY 0x10
#define TRS_MAX_LIVE_CHILD_BOOS 2
#define TRS_WARP_PTCL_HEIGHT 0xaf
#define TRS_PTCL_VANISH_A 0x95
#define TRS_PTCL_VANISH_B 0x96
#define TRS_PTCL_REAPPEAR_A 0x97
#define TRS_PTCL_REAPPEAR_B 0x98
#define TRS_KEY_DROP_FRAME 0xf
#define TRS_HIT_SHRINK 0x255
#define TRS_MUSIC_RESTORE_RATE 0x7222
#define TRS_INTRO_WAIT_FRAMES 150
#define TRS_INTRO_MIRROR_FADE_DELAY_FRAMES 30
#define TRS_INTRO_PAUSE_FRAMES 30
#define TRS_MIRROR_LUIGI_FADE_DONE 0x1f000
#define TRS_DEFEAT_STAR_FRAME 15
#define TRS_DEFEAT_TRAP_DELAY_FRAMES 60
#define TRS_BIG_BOO_DEFEAT_COUNT_PREPARED 0xa
#define TRS_FADE_START_FRAME 5
#define TRS_MIN_VISIBLE_OPACITY 8
#define TRS_FLY_AWAY_MAX_FRAMES 30
#define TRS_HIT_SHAKE_START_FRAME 31
#define TRS_LEASH_TURN_MIN_FRAMES 0x5a
#define TRS_LEASH_TURN_JITTER_MASK 0x3f
#define TRS_ALWAYS_NEAR_DIST 0x7fffffff

#define TRS_OPACITY_PARTIAL 0xb4
#define TRS_OPACITY_FADED 0x28
#define TRS_OPACITY_STEP 0x14
#define TRS_OPACITY_FADE_IN_STEP 5

#define TRS_POLYGON_ID_OPAQUE 1
#define TRS_POLYGON_ID_MIRRORED 2
#define TRS_POLYGON_ID_TRANSLUCENT 0x16

#define TRS_BOOS_TO_DEFEAT 5
#define TRS_NUM_CHILD_BOOS 5
#define TRS_STARS_REQUIRED 15
#define TRS_MAX_HIT_POINTS 3
#define TRS_CAP_ID_MASK 0xf
#define TRS_HIT_WOBBLE_SCALE 0x28
#define TRS_BOUNCED_WOBBLE_SCALE 0x14

#define TRS_HIT_MASK (DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | 0x20000)

#define TRS_SHADOW_ALPHA 15

#define INTRO_STEP_WAIT_PLAYER_ENTER 0
#define INTRO_STEP_WAIT 1
#define INTRO_STEP_START_TALK 2
#define INTRO_STEP_CAMERA_TO_PLAYER 3
#define INTRO_STEP_REQUEST_MIRROR_FADE 4
#define INTRO_STEP_WAIT_MIRROR_FADE 5
#define INTRO_STEP_PAUSE 6
#define INTRO_STEP_CAMERA_TO_BOO 7
#define INTRO_STEP_FADE_IN 8
#define INTRO_STEP_MESSAGE 9
#define INTRO_STEP_WAIT_TALK_END 10

#define TALK_STEP_START_TALK 0
#define TALK_STEP_SKIP_FRAME 1
#define TALK_STEP_MESSAGE 2
#define TALK_STEP_WAIT_TALK_END 3

#define BOO_STATE_INACTIVE 0
#define BOO_STATE_CHASE 1
#define BOO_STATE_BOUNCED_ON 2
#define BOO_STATE_DYING 3
#define BOO_STATE_NONLETHAL_HIT 4
#define BOO_STATE_DEFEATED 5
#define BOO_STATE_EMERGE 6

#define KEY_BOO_STATE_INIT 0
#define KEY_BOO_STATE_CHASE 1
#define KEY_BOO_STATE_BOUNCED_ON 2
#define KEY_BOO_STATE_HIT 3
#define KEY_BOO_STATE_ATTACK 4
#define KEY_BOO_STATE_DEFEATED 5
#define KEY_BOO_STATE_RELOCATE 6

#define TRS_VARIANT_GHOST_HUNT 2
#define TRS_VARIANT_CHILD_SPAWNER 3
#define TRS_VARIANT_STAR_GATED_PATH 4
#define TRS_VARIANT_CAGE 5
#define TRS_VARIANT_COIN 6
#define TRS_VARIANT_COURTYARD_TRIPLET 7
#define TRS_VARIANT_LEASHED 8
#define TRS_VARIANT_RED_COIN 10
#define TRS_VARIANT_SCRIPTED_PATH 11
#define TRS_VARIANT_BIG_GHOST_HUNT 0xc
#define TRS_VARIANT_BIG_MERRY_GO_ROUND 0xd
#define TRS_VARIANT_BIG_BALCONY 0xe
#define TRS_VARIANT_BIG_KEY 0xf

#define TRS_NO_CAP 6

#define TRS_SPAWN_HIGH_BITS 0xfff0
#define TRS_PATH_TURN_RATE 0x5a8
#define TRS_KEY_BOO_FULL_HP 3
#define TRS_KEY_BOO_HALF_HP 2
#define TRS_RELOCATE_RANGE_FRAMES 150
#define TRS_RELOCATE_MIN_FRAMES 300
#define TRS_ATTACK_JITTER_MASK 0x3f
#define TRS_FIRST_ATTACK_FRAMES 60
#define TRS_ATTACK_FRAMES 180
#define TRS_RELOCATE_WARP_IN_FRAMES 28
#define TRS_FIRE_BREATH_FRAME 6
#define TRS_FIREBALL_MOUTH_OFFSET 0x78
#define TRS_FIREBALL_TARGET_SPEED 0x6999
#define TRS_FIREBALL_PARAM1 4
#define TRS_SPEED_JITTER_MASK 0xfff
#define TRS_SPEED_JITTER_STEP 5
#define TRS_TURN_RATE_BASE 0x180
#define TRS_HIT_SPIN_FRAMES 0x20
#define TRS_HIT_SHAKE_END_FRAME 0x30
#define TRS_HIT_ROTATION_SCALE 5000
#define TRS_VARIANT_PLAIN_BOO 9
#define TRS_BIG_BOO_MUSIC_FRAMES 0x4b
#define TRS_NUM_KEY_MODELS 3
#define FILE_FLAG_KEY_BOO_ALT_INTRO 0x10
#define TRS_COIN_SPAWN_BEHAVIOR 2
#define TRS_RED_COIN_SPAWN_FILTER 0x10
#define TRS_CHASE_DY_UNITS 100
#define TRS_CAGE_CHASE_TURN_RATE 0x200
#define TRS_KEY_BOO_TURN_FULL_HP 0x180
#define TRS_KEY_BOO_SPEED_FULL_HP 0x999
#define TRS_KEY_BOO_TURN_HALF_HP 0x240
#define TRS_KEY_BOO_TURN_LOW_HP 0x380
#define TRS_LEASH_TURN_RATE DEG(16.875)
#define TRS_TURN_JITTER_SCALE 0x80
#define TRS_LEASH_CHASE_SPEED_FACTOR FX32_CONST(0.9921875)
#define TRS_RELOCATE_X_SPAN 1400
#define TRS_RELOCATE_X_MIN 400
#define TRS_RELOCATE_Z_SPAN 2600
#define TRS_RELOCATE_Z_HALF 1300
#define TRS_SHOW_MESSAGE_LAST 2
#define TRS_KEY_SPAWN_KIND 3
#define TRS_TRAP_STEP_MASK 3
#define TRS_TRAP_STEP_SHIFT 8
#define TRS_DEATH_MODE_STAR 0
#define TRS_DEATH_MODE_STAR_AND_TRAP 1
#define TRS_DEATH_MODE_VENEER 2
#define TRS_UNUSED_DEATH_WORD 0xa
#define TRS_STAR_SPAWN_MODE 4
#define TRS_LEASH_TURN_RANGE_MASK 0x3fff
#define TRS_STARED_AT_MAX_BEARING 0x1568
#define TRS_STARED_AT_MIN_FACING 0x6b58
#define TRS_WOBBLE_NUMER 8
#define TRS_WOBBLE_DENOM 100
#define TRS_FADE_SCALE_BASE 8
#define TRS_FADE_SCALE_DENOM 10
#define TRS_FADE_SCALE_OPACITY_DENOM 2550
#define TRS_BIG_BOO_HIDDEN_MATERIAL 2
#define TRS_KILLED_BY_INVINCIBLE_CHAR 2
#define TRS_CHILD_DEATH_VANISHED 2
#define TRS_VARIANT_NUM_WRAP 0x100
#define TRS_VARIANT_IN(v, lo, hi) ((unsigned)(unsigned char)((v) + (TRS_VARIANT_NUM_WRAP - (lo))) <= (unsigned)((hi) - (lo)))
#define TRS_MIN_STARS_FOR_RED_COIN 3
#define TRS_CAP_TYPE_MASK 7
#define TRS_LEASH_PARAM_SHIFT 8
#define TRS_LEASH_PARAM_MASK 0xff
#define TRS_LEASH_DIST_UNIT FX32_CONST(100)
#define TRS_TERESA_SPAWN_AREA 2
#define TRS_YOSHI_EAT_TERESA YOSHI_EAT_CARRY

#define SPAWNER_STATE_SPAWN 0
#define SPAWNER_STATE_COOLDOWN 1
#define SPAWNER_STATE_DONE 2

#define PATH_BOO_STATE_HIDDEN 0
#define PATH_BOO_STATE_WAIT_PLAYER 1
#define PATH_BOO_STATE_FLY_OUT 2
#define PATH_BOO_STATE_TURN 3
#define PATH_BOO_STATE_HOP 4
#define PATH_BOO_STATE_FLY_AWAY 5
#define PATH_BOO_STATE_GONE 6

#define DEFEATED_STEP_START_TALK 0
#define DEFEATED_STEP_MESSAGE 1
#define DEFEATED_STEP_COUNT_KILL 2
#define DEFEATED_STEP_SECRET_SOUND 3
#define KEY_BOO_STATE_INTRO 7
#define KEY_BOO_STATE_TALK 8

#define BIG_BOO_STATE_INACTIVE 0
#define BIG_BOO_STATE_CHASE 1
#define BIG_BOO_STATE_BOUNCED_ON 2
#define BIG_BOO_STATE_HIT 3
#define BIG_BOO_STATE_DEFEATED 4
#define BIG_BOO_STATE_APPROACH 5

#define MFLAG_CLIP_RENDER 0x2
#define MFLAG_YOSHI_MOUTH_B 0x40000

extern void sound_set_range6(void);

enum BooSpawnId {
    BOO_SPAWN_KAIDAN = 0x41,
    BOO_SPAWN_MERRYGOROUND = 0x9f,
    BOO_SPAWN_PLAYER = 0xbf,
    BOO_SPAWN_TERESA = 0xd1,
    BOO_SPAWN_BOSS_TERESA = 0xd2,
    BOO_SPAWN_ICON_TERESA = 0xd3,
    BOO_SPAWN_T_BASKET = 0xd4,
    BOO_SPAWN_OBJ_KEY = 0x11a,
    BOO_SPAWN_COIN = 0x120,
    BOO_SPAWN_RED_COIN = 0x121,
    BOO_SPAWN_BLUE_COIN = 0x122,
    BOO_SPAWN_END_OF = 0x187
};

enum BooFlag {
    TRS_FLAG_LIMIT_Z = 0x1,
    TRS_FLAG_CARRYING = 0x2,
    BOO_FLAG_FOLLOW_HEADING = 0x4,
    BOO_FLAG_VISIBLE = 0x8,
    BOO_FLAG_CAN_APPEAR = 0x10,
    BOO_FLAG_GROUND_SEEN = 0x20,
    BOO_FLAG_HIT_BY_PARAM3_PLAYER = 0x40,
    BOO_FLAG_DEFEATED = 0x80,
    BOO_FLAG_MIRRORED = 0x100,
    BOO_FLAG_SOUND_STARTED = 0x200,
    BOO_FLAG_CAM_HELD = 0x400
};

daTrs_c::~daTrs_c()
{ }

daTBasket_c::~daTBasket_c()
{ }

daTrsIcon_c::~daTrsIcon_c()
{ }

int daTrs_c::on_aimed_at_with_egg()
{
    return md_cc_ac_pos_c.height / 2;
}

void daTrs_c::update_clsn_offset()
{
    int* p;
    this->m_clsn_off.x = 0;
    this->m_clsn_off.y = 0;
    this->m_clsn_off.z = 0;
    matrix4_x3_from_translation(&g_scratch_mtx, this->m_pos.x, this->m_pos.y, this->m_pos.z);
    MTX_Concat43(this->m_anm_model.data.transforms, &g_scratch_mtx, &g_scratch_mtx);
    this->m_clsn_off.x = g_scratch_mtx.t.x;
    this->m_clsn_off.y = g_scratch_mtx.t.y;
    this->m_clsn_off.z = g_scratch_mtx.t.z;
    VEC_Subtract(&this->m_clsn_off, &this->m_pos, &this->m_clsn_off);
    VEC_Subtract(&this->m_clsn_off, &this->m_clsn_base, &this->m_clsn_off);
    vec3_mul_scalar_in_place(&this->m_clsn_off, FX32_CONST(6.5));
    p = &this->m_clsn_off.z;
    *p += this->m_clsn_z_bias;
}

int daTrs_c::is_player_beyond_limit()
{
    FxVec3 vec;
    daPly_c* p;

    if (this->m_boo_flags.limit_z) {
        p = closest_player();
        if (p != 0 && p->m_pos.z >= FX32_CONST(1000))
            return 1;
    } else if (this->m_pos.y <= -FX32_CONST(2200)) {
        p = closest_player();
        vec.x = -FX32_CONST(190);
        vec.y = -FX32_CONST(2450);
        vec.z = FX32_CONST(190);
        if (vec3_horz_dist(&vec, &p->m_pos) >= FX32_CONST(1850))
            return 1;
    }
    return 0;
}

void daTrs_c::spawn_star_marker()
{
    if (this->m_boo_defeat_count < TRS_BOOS_TO_DEFEAT)
        return;
    if (this->m_spawned_actor_id != 0)
        return;
    this->m_found_actor = dActor_c::spawn(
            BOO_SPAWN_ICON_TERESA, this->create_param, this->m_pos, (0), this->m_area_idx, -1
    );
    if (this->m_found_actor != 0)
        this->m_spawned_actor_id = this->m_found_actor->unique_id;
    this->m_found_actor = 0;
}

void daTrs_c::begin_defeat()
{
    if (this->m_boo_flags.hit_by_param3_player) {
        this->m_state = BOO_STATE_NONLETHAL_HIT;
    } else {
        this->m_state = BOO_STATE_DYING;
        FxVec3 v;
        v = this->m_cap_pos;
        release_cap(v);
        if (this->m_boo_flags.carrying) {
            unsigned int flags = TRS_COIN_SPAWN_BEHAVIOR;
            if (this->m_carried_id == BOO_SPAWN_RED_COIN)
                flags |= TRS_RED_COIN_SPAWN_FILTER;
            dActor_c* a = dActor_c::spawn(
                    this->m_carried_id, flags, this->m_carried_pos, 0, this->m_area_idx, -1
            );
            if (a != 0) {
                ((daCoin_c*)a)->m_no_clsn_timer = TRS_BEGIN_DEFEAT_NO_CLSN_TIMER_FRAMES;
                if (this->m_carried_id == BOO_SPAWN_RED_COIN)
                    ((daCoin_c*)a)->m_disappear_timer = 0;
            }
            this->m_boo_flags.carrying = 0;
        }
    }
    play_bank3_sound_at(NCS_SE_SCT_TEL_AWAY, &this->m_cam_space_pos);
}

unsigned char daTrs_c::is_trap_occupied()
{
    unsigned int id = this->m_cached_actor_id;
    if (id == 0)
        return 0;
    daTrsTrap_c* a = (daTrsTrap_c*)dActor_c::find_with_id(id);
    if (a == 0)
        return 0;
    return a->m_occupied_flag;
}

void daTrs_c::update_pose()
{
    struct FxVec3 pos, t1, t2;
    s16 ang;

    if (!this->m_boo_flags.visible)
        return;

    pos = this->m_pos;
    ang = this->m_angle.y;

    if (this->m_boo_flags.mirrored) {
        pos.x *= -1;
        ang *= -1;
    }

    if (this->m_state == BOO_STATE_DYING) {
        vec3_asr(&t1, &pos, TRS_POS_SHIFT);
        matrix4_x3_from_translation(&g_scratch_mtx, t1.x, t1.y, t1.z);
        this->m_anm_model.mat4x3 = g_scratch_mtx;
        this->m_anm_model.apply_opacity((u8)(this->m_opacity >> 3), 1);
        this->m_anm_model.update_bones_only();
        {
            TrsBone* m = (TrsBone*)this->m_anm_model.data.bones;
            m->rot_x = this->m_angle.x;
            m->rot_y = (s16)(ang - DEG(90));
            m->rot_z = this->m_angle.z;
        }
        this->m_anm_model.data.update_verts_using_bones();
    } else {
        vec3_asr(&t2, &pos, TRS_POS_SHIFT);
        matrix4_x3_from_translation(&g_scratch_mtx, t2.x, t2.y, t2.z);
        matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, ang);
        this->m_anm_model.mat4x3 = g_scratch_mtx;
        this->m_anm_model.apply_opacity((u8)(this->m_opacity >> 3), 1);
    }

    if (this->m_opacity >= TRS_SHADOW_MIN_OPACITY) {
        matrix4_x3_from_translation(&g_scratch_mtx, pos.x >> 3, pos.y >> 3, pos.z >> 3);
        this->m_shadow_mtx = g_scratch_mtx;
        drop_shadow_rad_height(
                this->m_shadow_model1, this->m_shadow_mtx, FX32_CONST(300), FX32_CONST(200), TRS_SHADOW_ALPHA
        );

        if (this->m_boo_flags.mirrored) {
            pos.x *= -1;
            matrix4_x3_from_translation(&g_scratch_mtx, pos.x >> 3, pos.y >> 3, pos.z >> 3);
            this->m_shadow_mtx2 = g_scratch_mtx;
            drop_shadow_rad_height(
                    this->m_shadow_model2,
                    this->m_shadow_mtx2,
                    FX32_CONST(300),
                    FX32_CONST(200),
                    TRS_SHADOW_ALPHA
            );
        }
    }

    update_clsn_offset();
}

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

void daTrs_c::update_model_and_shadow()
{
    Vector316 rot;
    FxVec3 t1;
    FxVec3 t2;
    FxVec3 pos;

    if (m_variant == TRS_VARIANT_BIG_KEY) {
        update_pose();
        return;
    }
    if (!m_boo_flags.visible)
        return;
    if (m_boo_flags.carrying) {
        if (this->m_carried_id != BOO_SPAWN_T_BASKET) {
            this->m_carried_angle_y += DEG(16.875);
        }
        matrix4_x3_from_rotation_y(&this->m_carried_model.mat4x3, this->m_carried_angle_y);
        this->m_carried_model.mat4x3.t.x = this->m_carried_pos.x >> 3;
        this->m_carried_model.mat4x3.t.y = this->m_carried_pos.y >> 3;
        this->m_carried_model.mat4x3.t.z = this->m_carried_pos.z >> 3;
    }

    if (m_state == BOO_STATE_DYING || m_state == BOO_STATE_DYING || m_state == BOO_STATE_DYING
        || m_state == BOO_STATE_DYING) {
        vec3_asr(&t1, &this->m_pos, TRS_POS_SHIFT);
        matrix4_x3_from_translation(&g_scratch_mtx, t1.x, t1.y, t1.z);
        this->m_anm_model.mat4x3 = g_scratch_mtx;
        this->m_anm_model.apply_opacity((u8)(this->m_opacity >> 3), 1);
        this->m_anm_model.update_bones_only();
        {
            TrsBone* p = (TrsBone*)this->m_anm_model.data.bones;
            p->rot_x = this->m_angle.x;
            p->rot_y = this->m_angle.y - DEG(90);
            p->rot_z = this->m_angle.z;
        }
        this->m_anm_model.data.update_verts_using_bones();
    } else {
        vec3_asr(&t2, &this->m_pos, TRS_POS_SHIFT);
        matrix4_x3_from_translation(&g_scratch_mtx, t2.x, t2.y, t2.z);
        matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, this->m_angle.y);
        this->m_anm_model.mat4x3 = g_scratch_mtx;
        this->m_anm_model.apply_opacity((u8)(this->m_opacity >> 3), 1);
    }

    matrix4_x3_from_translation(&g_scratch_mtx, this->m_pos.x >> 3, this->m_pos.y >> 3, this->m_pos.z >> 3);
    this->m_shadow_mtx = g_scratch_mtx;
    {
        if (is_actor_id(this, BOO_SPAWN_BOSS_TERESA))
            drop_shadow_rad_height(
                    this->m_shadow_model1,
                    this->m_shadow_mtx,
                    FX32_CONST(300),
                    FX32_CONST(200),
                    TRS_SHADOW_ALPHA
            );
        else
            drop_shadow_rad_height(
                    this->m_shadow_model1,
                    this->m_shadow_mtx,
                    FX32_CONST(100),
                    FX32_CONST(200),
                    TRS_SHADOW_ALPHA
            );
    }
    this->m_cap_pos.y = this->m_clsn_off.y + FX_MUL(this->m_scale.x, FX32_CONST(96));
    pos = this->m_cap_pos;
    {
        u16 ax = *(u16*)&this->m_angle.x;
        u16 ay = *(u16*)&this->m_angle.y;
        rot.y = ay;
        rot.x = ax;
        rot.z = *(u16*)&this->m_angle.z;
    }
    update_cap_pos(pos, this ? rot : rot);
    update_clsn_offset();
}

void daTBasket_c::update_basket_shadow()
{
    matrix4_x3_from_translation(
            &this->m_model.mat4x3, this->m_pos.x >> 3, this->m_pos.y >> 3, this->m_pos.z >> 3
    );
    drop_shadow_rad_height(
            this->m_shadow_model, this->m_model.mat4x3, FX32_CONST(100), FX32_CONST(100), TRS_SHADOW_ALPHA
    );
}

void daTrs_c::update_star_gated_path_boo()
{
    FxVec3 v;
    int a;
    int scale;

    v.x = this->m_home_pos.x;
    v.y = this->m_home_pos.y;
    v.z = this->m_home_pos.z;
    this->m_clsn_scale = FX32_CONST(2.0);

    a = this->m_state;
    if (a == 0) {
        this->m_boo_flags.visible = 0;
        if (count_stars() < TRS_STARS_REQUIRED) {
            this->mark_for_destruction();
            return;
        }
        if (this->m_boo_flags.can_appear) {
            this->m_trs_flags |= BOO_FLAG_VISIBLE;
            this->m_opacity = TRS_OPACITY_PARTIAL;
            scale = this->m_clsn_scale;
            this->m_scale.x = scale;
            this->m_scale.y = scale;
            this->m_scale.z = scale;
            this->md_cc_ac_pos_c.radius = this->m_clsn_radius * this->m_clsn_scale;
            this->md_cc_ac_pos_c.height = this->m_clsn_height * this->m_clsn_scale;
            this->m_state++;
        }
    } else if (a == 1) {
        if (this->m_dist_to_player < FX32_CONST(1000)) {
            this->m_state++;
            play_bank3_sound_at(NCS_SE_SCT_TEL_MESSAGE, &this->m_cam_space_pos);
        }
        this->m_horz_speed = 0;
    } else {
        int t;
        approach_linear(this->m_horz_speed, FX32_CONST(48), FX32_CONST(1.5));
        t = FX32_CONST(1000);
        v.x = -t;
        v.z = -FX32_CONST(9000);
        if (this->m_pos.z < -FX32_CONST(5000)) {
            if (this->m_opacity > TRS_OPACITY_STEP) {
                this->m_opacity -= TRS_OPACITY_STEP;
            } else {
                this->m_opacity = 0;
            }
        }
    }

    this->m_speed.y = 0;
    approach_linear(this->m_prev_angle.y, vec3_horz_angle(&this->m_pos, &v), TRS_PATH_TURN_RATE);
    oscillate(1);
}

void daTrs_c::set_secondary_camera_focus()
{ }

void daTrs_c::update_child_spawner()
{
    unsigned char st;

    this->m_trs_flags &= ~BOO_FLAG_VISIBLE;
    this->md_cc_ac_pos_c.flags = this->md_cc_ac_pos_c.flags | DCC_DISABLED;
    find_trap(BOO_SPAWN_MERRYGOROUND);

    st = this->m_state;
    switch (st) {
        case SPAWNER_STATE_SPAWN:
            if (this->m_dist_to_player >= FX32_CONST(1000))
                return;
            if (this->m_child_deaths < TRS_NUM_CHILD_BOOS) {
                unsigned char cb = this->m_spawn_count;
                if (cb != TRS_NUM_CHILD_BOOS && cb - this->m_child_deaths < TRS_MAX_LIVE_CHILD_BOOS) {
                    daTrs_c* p = (daTrs_c*)dActor_c::spawn(
                            BOO_SPAWN_TERESA,
                            TRS_SPAWN_HIGH_BITS | 1,
                            this->m_pos,
                            &this->m_prev_angle,
                            this->m_area_idx,
                            -1
                    );
                    if (p != 0) {
                        p->m_spawner_id = this->unique_id;
                        p->m_cached_actor_id = this->m_cached_actor_id;
                    }
                    this->m_spawn_count++;
                }
                this->m_state++;
            }
            if (this->m_child_deaths >= TRS_NUM_CHILD_BOOS)
                this->m_state = SPAWNER_STATE_DONE;
            break;
        case SPAWNER_STATE_COOLDOWN:
            if (this->m_state_timer > TRS_UPDATE_CHILD_SPAWNER_STATE_TIMER_FRAMES_LIMIT)
                this->m_state = SPAWNER_STATE_SPAWN;
            break;
        case SPAWNER_STATE_DONE:
            break;
    }
}

void daTrs_c::update_cage_boo()
{
    switch (this->m_state) {
        case BOO_STATE_INACTIVE:
            update_cage_inactive();
            break;
        case BOO_STATE_CHASE:
            update_cage_chase();
            break;
        case BOO_STATE_BOUNCED_ON:
            update_cage_bounced_on();
            break;
        case BOO_STATE_DYING:
            update_cage_dying();
            break;
        case BOO_STATE_NONLETHAL_HIT:
            update_cage_nonlethal_hit();
            break;
    }
    approach_target_opacity_and_update_scale();
}

void daTrs_c::update_cage_nonlethal_hit()
{
    if (update_during_nonlethal_hit(TRS_HIT_WOBBLE_SCALE)) {
        this->m_state = BOO_STATE_CHASE;
    }
}

void daTrs_c::update_cage_dying()
{
    if (update_during_death() == 0)
        return;
    this->mark_for_destruction();
    play_bank3_sound_at(NCS_SE_SCT_CHO_DOWN, &this->m_cam_space_pos);
}

void daTrs_c::update_cage_bounced_on()
{
    if (update_after_bounced_on(TRS_BOUNCED_WOBBLE_SCALE)) {
        this->m_state = BOO_STATE_CHASE;
    }
}

void daTrs_c::update_cage_chase()
{
    this->m_boo_flags.hit_by_param3_player = 0;
    if (this->m_chase_delay == 0) {
        chase_mario(TRS_CHASE_DY_UNITS, TRS_CAGE_CHASE_TURN_RATE, FX32_CONST(0.5));
    }
    {
        int attack_status = get_attack_status();
        if (should_be_stopped() != 0) {
            this->m_state = BOO_STATE_INACTIVE;
        }
        if (attack_status == -1) {
            this->m_state = BOO_STATE_BOUNCED_ON;
            return;
        }
        if (attack_status != 1)
            return;
    }
    if (this->m_boo_flags.hit_by_param3_player) {
        this->m_state = BOO_STATE_NONLETHAL_HIT;
        play_bank3_sound_at(NCS_SE_SCT_TEL_AWAY, &this->m_cam_space_pos);
        return;
    }
    this->m_state = BOO_STATE_DYING;
    {
        dActor_c* r = dActor_c::spawn(this->m_carried_id, 0, this->m_carried_pos, (0), this->m_area_idx, -1);
        if (r != 0) {
            r->m_speed.x = 0;
            r->m_speed.y = FX32_CONST(50);
            r->m_speed.z = 0;
        }
    }
    this->m_boo_flags.carrying = 0;
}

int daTrs_c::update_cage_inactive()
{
    this->m_big_boo_id = 0;
    this->m_target_opacity = TRS_OPACITY_FULL;
    this->m_clsn_scale = FX32_CONST(2.0);
    this->m_scale.x = FX32_CONST(2);
    this->m_scale.y = FX32_CONST(2);
    this->m_scale.z = FX32_CONST(2);
    this->md_cc_ac_pos_c.radius = this->m_clsn_radius * this->m_scale.x;
    this->md_cc_ac_pos_c.height = this->m_clsn_height * this->m_scale.x;
    int r = should_be_active();
    if (r) {
        this->m_state = BOO_STATE_CHASE;
        r = 1;
    }
    return r;
}

void daTrs_c::update_scripted_path_boo()
{
    FxVec3 target = this->m_home_pos;
    s16 turn_rate = TRS_LEASH_TURN_RATE;

    this->m_clsn_scale = FX32_CONST(1.0);

    switch (this->m_state) {
        case PATH_BOO_STATE_HIDDEN:
            this->m_boo_flags.visible = 0;
            if (this->m_boo_flags.can_appear) {
                this->m_state++;
                this->m_opacity = TRS_OPACITY_PARTIAL;
                this->m_boo_flags.visible = 1;
            }
            break;
        case PATH_BOO_STATE_WAIT_PLAYER:
            if (this->m_dist_to_player < FX32_CONST(600)) {
                this->m_state++;
                play_bank3_sound_at(NCS_SE_SCT_TEL_MESSAGE, &this->m_cam_space_pos);
            }
            this->m_horz_speed = 0;
            break;
        case PATH_BOO_STATE_FLY_OUT:
            approach_linear(this->m_horz_speed, FX32_CONST(58), FX32_CONST(1.5));
            target = FxVec3(-FX32_CONST(1000), 0, -FX32_CONST(5500));
            if (this->m_pos.z < -FX32_CONST(4600)) {
                this->m_state++;
            }
            break;
        case PATH_BOO_STATE_TURN:
            approach_linear(this->m_horz_speed, 0, FX32_CONST(9));
            target = FxVec3(-FX32_CONST(1000), 0, -FX32_CONST(4000));
            this->m_target_angle_y = vec3_horz_angle(&this->m_pos, &target);
            turn_rate = FX32_CONST(1);
            if (this->m_angle.y == this->m_target_angle_y && this->m_horz_speed == 0) {
                this->m_state++;
            }
            break;
        case PATH_BOO_STATE_HOP:
            if (this->m_state_timer == TRS_UPDATE_SCRIPTED_PATH_BOO_STATE_TIMER_FRAMES_LIMIT) {
                this->m_speed.y = FX32_CONST(15);
                this->m_vert_accel = -FX32_CONST(4);
                this->m_terminal_velocity = -FX32_CONST(15);
            }
            if (this->m_pos.y < this->m_home_pos.y) {
                this->m_pos.y = this->m_home_pos.y;
                this->m_state++;
                this->m_vert_accel = 0;
                this->m_terminal_velocity = 0;
            }
            break;
        case PATH_BOO_STATE_FLY_AWAY:
            approach_linear(this->m_horz_speed, FX32_CONST(58), FX32_CONST(1.5));
            target = FxVec3(-FX32_CONST(1000), 0, -FX32_CONST(5500));
            turn_rate = FX32_CONST(1);
            if (this->m_pos.z < -FX32_CONST(5000)) {
                this->m_state++;
            }
            break;
        case PATH_BOO_STATE_GONE:
            this->m_horz_speed = 0;
            this->m_opacity = 0;
            this->m_boo_flags.visible = 0;
            break;
    }

    if (this->m_state != PATH_BOO_STATE_HOP) {
        this->m_speed.y = 0;
        this->m_target_angle_y = vec3_horz_angle(&this->m_pos, &target);
    }
    approach_linear(this->m_prev_angle.y, this->m_target_angle_y, turn_rate);
    oscillate(1);
}

void daTrs_c::update_key_big_boo()
{
    switch (this->m_state) {
        case KEY_BOO_STATE_INIT:
            update_key_boo_init();
            break;
        case KEY_BOO_STATE_CHASE:
            update_key_boo_chase();
            break;
        case KEY_BOO_STATE_BOUNCED_ON:
            update_big_boo_bounced_on();
            break;
        case KEY_BOO_STATE_HIT:
            update_key_boo_hit();
            break;
        case KEY_BOO_STATE_ATTACK:
            update_key_boo_attack();
            break;
        case KEY_BOO_STATE_DEFEATED:
            update_key_boo_defeated();
            break;
        case KEY_BOO_STATE_RELOCATE:
            update_key_boo_relocate();
            break;
        case KEY_BOO_STATE_INTRO:
            update_key_boo_intro();
            break;
        case KEY_BOO_STATE_TALK:
            update_key_boo_talk();
            break;
    }
    {
        int state = this->m_state;
        if (state == KEY_BOO_STATE_INTRO)
            return;
        if (state == KEY_BOO_STATE_RELOCATE) {
            if (this->m_relocate_timer > TRS_UPDATE_KEY_BIG_BOO_RELOCATE_TIMER_FRAMES_LIMIT)
                return;
        }
        approach_target_opacity_and_update_scale();
    }
}

void daTrs_c::update_key_boo_relocate()
{
    FxVec3 pos = this->m_pos;

    if (this->m_relocate_timer != 0)
        (this->m_relocate_timer)--;

    if (this->m_target_opacity == 0) {
        if (this->m_opacity == 0) {
            if (this->m_relocate_timer != 0)
                return;
            {
                this->m_boo_flags.mirrored ^= 1;
            }
            relocate_away_from_player();
            this->m_target_opacity = TRS_OPACITY_FULL;
            this->m_particle1 = 0;
            this->m_particle0 = this->m_particle1;
            this->m_relocate_timer = TRS_UPDATE_KEY_BOO_HIT_RELOCATE_TIMER_FRAMES;
            play_bank3_sound_at_position(NCS_SE_SCT_KTL_WARP_OUT, &this->m_cam_space_pos);
            return;
        }
        pos.y += this->m_clsn_scale * TRS_WARP_PTCL_HEIGHT;
        if (this->m_boo_flags.mirrored)
            pos.x *= -1;
        this->m_particle0
                = ParticleFx::EffectSystem::New(this->m_particle0, TRS_PTCL_VANISH_A, pos.x, pos.y, pos.z, 0, 0);
        this->m_particle1
                = ParticleFx::EffectSystem::New(this->m_particle1, TRS_PTCL_VANISH_B, pos.x, pos.y, pos.z, 0, 0);
        return;
    }

    if (this->m_relocate_timer > TRS_UPDATE_KEY_BOO_RELOCATE_RELOCATE_TIMER_FRAMES_LIMIT) {
        pos.y += this->m_clsn_scale * TRS_WARP_PTCL_HEIGHT;
        if (this->m_boo_flags.mirrored)
            pos.x *= -1;
        this->m_particle0
                = ParticleFx::EffectSystem::New(this->m_particle0, TRS_PTCL_REAPPEAR_A, pos.x, pos.y, pos.z, 0, 0);
        this->m_particle1
                = ParticleFx::EffectSystem::New(this->m_particle1, TRS_PTCL_REAPPEAR_B, pos.x, pos.y, pos.z, 0, 0);
    }
    if (this->m_opacity != TRS_OPACITY_FULL)
        return;
    if (this->m_relocate_timer > TRS_UPDATE_KEY_BOO_RELOCATE_RELOCATE_TIMER_FRAMES_LIMIT)
        this->m_relocate_timer = TRS_RELOCATE_WARP_IN_FRAMES;
    if (this->m_relocate_timer != 0)
        return;
    this->m_state = KEY_BOO_STATE_CHASE;
    this->md_cc_ac_pos_c.flags &= ~DCC_DISABLED;
    this->m_attack_timer = ((u32)random_int_internal(&g_actor_rng.value) >> 16 & TRS_ATTACK_JITTER_MASK)
            + TRS_FIRST_ATTACK_FRAMES;
    this->m_next_relocate_timer
            = ((u32)random_int_internal(&g_actor_rng.value) >> 16) % TRS_RELOCATE_RANGE_FRAMES
            + TRS_RELOCATE_MIN_FRAMES;
    this->m_particle1 = 0;
    this->m_particle0 = this->m_particle1;
}

#undef New

void daTrs_c::relocate_away_from_player()
{
    struct FxVec3 ppos;
    struct FxVec3 npos;
    char* p;
    int neg1 = (int)(-1LL);

    p = (char*)closest_player();
    if (p == 0) {
        return;
    }

    {
        int* pp = &((daPly_c*)p)->m_pos.x;
        ppos.x = pp[0];
        ppos.y = pp[1];
        ppos.z = pp[2];
    }
    npos.y = this->m_pos.y;

    do {
        npos.x = ((int)(((unsigned int)random_int_internal(&g_actor_rng.value) >> 0x10) % TRS_RELOCATE_X_SPAN)
                          * neg1
                  - TRS_RELOCATE_X_MIN)
                << 0xc;
        npos.z = ((int)(((unsigned int)random_int_internal(&g_actor_rng.value) >> 0x10) % TRS_RELOCATE_Z_SPAN)
                  - TRS_RELOCATE_Z_HALF)
                << 0xc;
    } while (vec3_horz_dist(&ppos, &npos) < FX32_CONST(800));

    this->m_pos.x = npos.x;
    this->m_pos.y = npos.y;
    this->m_pos.z = npos.z;
    this->m_angle.y = vec3_horz_angle(&this->m_pos, &ppos);
    this->m_prev_angle.y = this->m_angle.y;
}

void daTrs_c::update_key_boo_defeated()
{
    stop();
    unsigned short v = this->m_state_timer;
    if (v > TRS_KEY_DROP_FRAME)
        return;
    if (v != TRS_KEY_DROP_FRAME)
        return;
    spawn_key();
    this->mark_for_destruction();
}

void daTrs_c::update_key_boo_hit()
{
    if (this->m_state_timer == 0)
        this->m_hit_points--;

    if (this->m_hit_points == 0) {
        dCamera_c* cam = g_camera;

        if (this->m_boo_flags.cam_held) {
            daPly_c* pl = closest_player();
            if (pl != 0) {
                FxVec3 v;
                FxVec3 mid;
                FxVec3 look;
                int dist;
                int scaled;
                short ang;
                short sn;
                int t;

                const FxVec3& player_pos = pl->m_pos;
                v = player_pos;
                dist = vec3_dist(&this->m_pos, &v);
                if (this->m_boo_flags.mirrored) {
                    mid.x = (v.x - this->m_pos.x) / 2;
                } else {
                    mid.x = (this->m_pos.x + v.x) / 2;
                }
                mid.y = (this->m_pos.y + v.y) / 2;
                mid.z = (this->m_pos.z + v.z) / 2;
                scaled = FX_MUL(dist, FX32_CONST(1.0));
                look.x = mid.x;
                look.y = mid.y;
                look.z = mid.z;
                look.x = mid.x - scaled;

                if (look.x <= -FX32_CONST(1900)) {
                    ang = vec3_horz_angle(&v, &this->m_pos);
                    sn = FX_CosIdx((unsigned short)ang >> 4);
                    t = -FX32_CONST(1900) - look.x;
                    mid.z = mid.z + FX_MUL(t, sn);
                    look.x = -FX32_CONST(1900);
                }

                camera_ease_out_toward(cam, &cam->pos, &look);
                camera_ease_out_toward(cam, &cam->lookAt, &mid);
            }
        } else {
            this->m_boo_flags.cam_held = 1;
            cam->hold_for_script();
        }

        if (update_during_death() == 0)
            return;

        this->m_boo_flags.visible = 0;
        this->m_state = KEY_BOO_STATE_TALK;
        stop();
        this->m_prev_angle.x = 0;
        this->m_prev_angle.y = 0;
        this->m_prev_angle.z = 0;
        this->m_sub_state = 0;

        {
            FxVec3 pos = this->m_pos;
            pos.y += FX32_CONST(200);
            if (this->m_boo_flags.mirrored)
                pos.x *= -1;
            ParticleFx::EffectSystem::new_simple(PTCL_BOO_DEFEAT_A, pos.x, pos.y, pos.z);
            ParticleFx::EffectSystem::new_simple(PTCL_BOO_DEFEAT_B, pos.x, pos.y, pos.z);
        }
        return;
    }

    if (this->m_state_timer == 0)
        this->m_clsn_scale -= TRS_HIT_SHRINK;
    if (update_during_nonlethal_hit(TRS_HIT_WOBBLE_SCALE) == 0)
        return;
    this->m_state = KEY_BOO_STATE_RELOCATE;
    this->md_cc_ac_pos_c.flags |= DCC_DISABLED;
    this->m_target_opacity = 0;
    stop();
    this->m_relocate_timer = TRS_UPDATE_KEY_BOO_HIT_RELOCATE_TIMER_FRAMES;
    play_bank3_sound_at_position(NCS_SE_SCT_KTL_WARP_IN, &this->m_cam_space_pos);
}

void daTrs_c::update_key_boo_talk()
{
    FxVec3 v;

    switch (this->m_sub_state) {
        case TALK_STEP_START_TALK:
            this->m_talk_player = closest_player();
            if (!this->m_talk_player->start_talk(*this, 1))
                return;
            this->m_sub_state++;
            Audio::change_music_volume(SOUND_VOLUME_DUCKED, FX32_CONST(21.4));
            break;
        case TALK_STEP_SKIP_FRAME:
            this->m_sub_state++;
            break;
        case TALK_STEP_MESSAGE:
            if (this->m_talk_player->get_talk_state() != PLAYER_TALK_STARTING)
                return;
            {
                int y = this->m_pos.y;
                int x = this->m_pos.x;
                int z = this->m_pos.z;
                int ny = y + FX32_CONST(200);
                int nx = -x;
                v.x = nx;
                v.y = ny;
                v.z = z;
            }
            {
                void* pl = this->m_talk_player;
                unsigned m = (int)s_key_boo_talk_messages[((daPly_c*)pl)->create_param];
                if (!this->m_closest_player->show_message(*this, m, &v, 0, TRS_SHOW_MESSAGE_LAST))
                    return;
                sound_play_bank3_2_d(NCS_SE_SCT_KTL_MESSAGE);
                this->m_sub_state++;
            }
            break;
        case TALK_STEP_WAIT_TALK_END:
            if (this->m_talk_player->get_talk_state() != PLAYER_TALK_NONE)
                return;
            this->m_state = KEY_BOO_STATE_DEFEATED;
            Audio::stop_loaded_music_layer3();
            Audio::change_music_volume(SOUND_VOLUME_MAX, TRS_MUSIC_RESTORE_RATE);
            sound_set_range0();
            this->m_trs_flags &= ~BOO_FLAG_CAM_HELD;
            {
                g_camera->m_flags &= ~CAMERA_FLAG_SCRIPT_HOLD;
            }
            break;
    }
}

void daTrs_c::update_key_boo_intro()
{
    s16 v[3];
    FxVec3 w;
    dCamera_c* cam;
    int neg;

    cam = g_camera;
    switch (this->m_sub_state) {
        case INTRO_STEP_WAIT_PLAYER_ENTER:
            this->m_talk_player = closest_player();
            if (this->m_talk_player->m_pos.x <= -FX32_CONST(700)) {
                return;
            }
            this->m_sub_state += 1;
            this->m_state_timer = 0;
            return;
        case INTRO_STEP_WAIT: {
            if (this->m_state_timer < TRS_INTRO_WAIT_FRAMES) {
                return;
            }
            this->m_sub_state++;
            return;
        }
        case INTRO_STEP_START_TALK: {
            if (this->m_talk_player == 0) {
                return;
            }
            w = this->m_talk_player->m_pos;
            if (VEC_Mag(&w) >= FX32_CONST(300)) {
                return;
            }
            if (this->m_talk_player->start_talk(*this, 1) == 0) {
                return;
            }
            cam->hold_for_script();
            this->m_talk_cam_pos.x = w.x;
            this->m_talk_cam_pos.y = w.y;
            this->m_talk_cam_pos.z = w.z;
            this->m_talk_cam_pos.x -= FX32_CONST(60) - (w.x / 8);
            this->m_talk_cam_pos.y = FX32_CONST(100);
            this->m_talk_cam_pos.z -= FX32_CONST(100) - (w.x / 6);
            this->m_talk_cam_look.x = w.x;
            this->m_talk_cam_look.y = w.y;
            this->m_talk_cam_look.z = w.z;
            this->m_talk_cam_look.x = 0;
            this->m_talk_cam_look.y = FX32_CONST(100);
            this->m_sub_state++;
            return;
        }
        case INTRO_STEP_CAMERA_TO_PLAYER: {
            s16 ang;
            int b;
            s16* q;
            w = this->m_talk_player->m_pos;
            w.x = 0;
            ang = vec3_horz_angle(&this->m_talk_player->m_pos, &w);
            q = &this->m_talk_player->m_angle.x;
            v[0] = q[0];
            v[1] = q[1];
            v[2] = q[2];
            b = camera_ease_out_toward(cam, &cam->pos, &this->m_talk_cam_pos);
            b = b & camera_ease_out_toward(cam, &cam->lookAt, &this->m_talk_cam_look);
            if (approach_linear(v[1], ang, DEG(2.8125)) != 0 && b != 0) {
                this->m_sub_state += 1;
                this->m_state_timer = 0;
            }
            {
                daPly_c* d = this->m_talk_player;
                d->m_angle.x = v[0];
                d->m_angle.y = v[1];
                d->m_angle.z = v[2];
            }
            {
                daPly_c* d = this->m_talk_player;
                d->m_prev_angle.x = v[0];
                d->m_prev_angle.y = v[1];
                d->m_prev_angle.z = v[2];
            }
            return;
        }
        case INTRO_STEP_REQUEST_MIRROR_FADE:
            if (this->m_state_timer < TRS_INTRO_MIRROR_FADE_DELAY_FRAMES) {
                return;
            }
            daLuigi_c::request_appear_fade();
            this->m_sub_state++;
            return;
        case INTRO_STEP_WAIT_MIRROR_FADE: {
            int v0;
            if (g_mirror_luigi_fade == TRS_MIRROR_LUIGI_FADE_DONE
                || (g_save_block.file.file_flags & FILE_FLAG_KEY_BOO_ALT_INTRO)) {
                v0 = 1;
            } else {
                v0 = 0;
            }
            if (v0 == 0) {
                if ((g_save_block.file.file_flags & FILE_FLAG_KEY_BOO_ALT_INTRO) == 0) {
                    return;
                }
            }
            w = this->m_talk_player->m_pos;
            this->m_talk_cam_look.z += FX32_CONST(80) - (w.x / 3);
            this->m_pos.x = w.x - FX32_CONST(200);
            this->m_pos.z = (this->m_talk_cam_look.z + FX32_CONST(300)) - ((w.x * 2) / 3);
            this->m_talk_cam_pos.x = w.x - FX32_CONST(130);
            this->m_talk_cam_pos.z = w.z - FX32_CONST(50);
            this->m_state_timer = 0;
            this->m_sub_state++;
            return;
        }
        case INTRO_STEP_PAUSE:
            if (this->m_state_timer < TRS_INTRO_PAUSE_FRAMES) {
                return;
            }
            this->m_sub_state++;
            return;
        case INTRO_STEP_CAMERA_TO_BOO: {
            int t0;
            t0 = camera_ease_out_toward(cam, &cam->pos, &this->m_talk_cam_pos);
            if ((t0 & camera_ease_out_toward(cam, &cam->lookAt, &this->m_talk_cam_look)) == 0) {
                return;
            }
            this->m_opacity = 0;
            this->m_sub_state += 1;
            neg = -1;
            w = this->m_talk_player->m_pos;
            w.x = w.x * neg;
            this->m_angle.y = vec3_horz_angle(&this->m_pos, &w);
            this->m_prev_angle.y = this->m_angle.y;
            sound_play_bank3_2_d(NCS_SE_SCT_KTL_APPEAR);
            return;
        }
        case INTRO_STEP_FADE_IN:
            if (this->m_opacity + TRS_OPACITY_FADE_IN_STEP < TRS_OPACITY_FULL) {
                this->m_opacity += TRS_OPACITY_FADE_IN_STEP;
            } else {
                this->m_opacity = TRS_OPACITY_FULL;
            }
            w.x = this->m_pos.x;
            w.y = this->m_pos.y;
            w.z = this->m_pos.z;
            neg = -1;
            w.x = w.x * neg;
            w.y = w.y + FX32_CONST(200);
            (this->m_talk_player)->set_talk_look_target(&w);
            if (this->m_opacity == TRS_OPACITY_FULL) {
                this->m_sub_state += 1;
                this->m_target_opacity = TRS_OPACITY_FULL;
            }
            this->m_angle.y = this->m_prev_angle.y;
            return;
        case INTRO_STEP_MESSAGE: {
            int tk = this->m_talk_player->get_talk_state();
            s16 msg;
            if (tk != 0) {
                return;
            }

            {
                int x = 0 - this->m_pos.x;
                int z = this->m_pos.z;
                int y = this->m_pos.y + FX32_CONST(200);
                int fl = g_save_block.file.file_flags & FILE_FLAG_KEY_BOO_ALT_INTRO;
                w.x = x;
                w.y = y;
                w.z = z;
                if (fl)
                    msg = s_key_boo_intro_messages_alt[this->m_talk_player->create_param];
                else
                    msg = s_key_boo_intro_messages[this->m_talk_player->create_param];
            }
            if (this->m_closest_player->show_message(*this, msg, &w, 0, TRS_SHOW_MESSAGE_LAST) == 0) {
                return;
            }
            Audio::load_and_set_music_layer3(NCS_BGM_BOSSINTRO);
            this->m_sub_state++;
            return;
        }
        case INTRO_STEP_WAIT_TALK_END: {
            int tk = this->m_talk_player->get_talk_state();
            u32 rr;
            if (tk != -1) {
                return;
            }
            this->m_state = KEY_BOO_STATE_CHASE;
            this->md_cc_ac_pos_c.flags &= ~DCC_DISABLED;
            this->m_attack_timer
                    = (((u32)random_int_internal(&g_actor_rng.value) >> 0x10) & TRS_ATTACK_JITTER_MASK)
                    + TRS_ATTACK_FRAMES;
            cam->m_flags &= ~CAMERA_FLAG_SCRIPT_HOLD;
            rr = random_int_internal(&g_actor_rng.value);
            this->m_next_relocate_timer
                    = ((rr >> 0x10) % TRS_RELOCATE_RANGE_FRAMES) + TRS_RELOCATE_MIN_FRAMES;
            Audio::load_and_set_music_layer3(NCS_BGM_BOSS);
            sound_set_range6();
            return;
        }
    }
    return;
}

void daTrs_c::update_key_boo_attack()
{
    int status = get_attack_status();

    approach_linear(
            this->m_prev_angle.y,
            this->m_angle_to_player,
            s_key_boo_turn_speed_by_hit_points[this->m_hit_points - 1]
    );

    if (this->m_anm_model.finished()) {
        if (vanish_or_appear()) {
            if (this->m_anm_model.file == (BCAFile*)g_boss_teresa_fire_st_animation_file.file_ptr) {
                play_bank3_sound_at_position(NCS_SE_SCT_KTL_TAME, &this->m_cam_space_pos);
                this->m_anm_model.set_anim(
                        (BCAFile*)g_boss_teresa_fire_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
                );
            } else if (this->m_attack_repeats != 0) {
                this->m_attack_repeats -= 1;
                this->m_anm_model.curr_frame = 0;
                play_bank3_sound_at_position(NCS_SE_SCT_KTL_TAME, &this->m_cam_space_pos);
            } else {
                int rnd;
                this->m_state = KEY_BOO_STATE_CHASE;
                this->md_cc_ac_pos_c.flags &= ~DCC_DISABLED;
                rnd = ((unsigned int)random_int_internal(&g_actor_rng.value) >> 16) & TRS_ATTACK_JITTER_MASK;
                this->m_attack_timer = rnd + TRS_ATTACK_FRAMES;
                this->m_anm_model.set_anim(
                        (BCAFile*)g_boss_teresa_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
                );
            }
        } else {
            int rnd;
            this->m_state = KEY_BOO_STATE_CHASE;
            this->md_cc_ac_pos_c.flags &= ~DCC_DISABLED;
            rnd = ((unsigned int)random_int_internal(&g_actor_rng.value) >> 16) & TRS_ATTACK_JITTER_MASK;
            this->m_attack_timer = rnd + TRS_ATTACK_FRAMES;
            this->m_anm_model.set_anim(
                    (BCAFile*)g_boss_teresa_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
            );
        }
    } else {
        if (this->m_anm_model.file == (BCAFile*)g_boss_teresa_fire_animation_file.file_ptr
            && this->m_anm_model.will_hit_frame(TRS_FIRE_BREATH_FRAME)) {
            FxVec3 v = this->m_pos;
            v.x += FX_SinIdx((u16)this->m_angle.y >> 4) * TRS_FIREBALL_MOUTH_OFFSET;
            v.z += FX_CosIdx((u16)this->m_angle.y >> 4) * TRS_FIREBALL_MOUTH_OFFSET;
            dActor_c* fb;
            this->m_angle.x = DEG(22.5);
            play_bank3_sound_at_position(NCS_SE_SCT_KTL_FIRE, &this->m_cam_space_pos);
            fb = spawn_fireball(
                    v, &this->m_angle, FX32_CONST(20.0), TRS_FIREBALL_TARGET_SPEED, TRS_FIREBALL_PARAM1
            );
            this->m_angle.x = 0;
            if (this->m_boo_flags.mirrored)
                ((daFPknBall_c*)fb)->m_mirrored = 1;
            else
                ((daFPknBall_c*)fb)->m_mirrored = 0;
            ((daFPknBall_c*)fb)->m_max_distance = FX32_CONST(1000);
            play_bank3_sound_at_position(NCS_SE_SCT_LPK_FIRE, &this->m_cam_space_pos);
        }
    }

    if (status == -1) {
        this->m_state = KEY_BOO_STATE_BOUNCED_ON;
        return;
    }
    if (status != 1)
        return;
    this->m_state = KEY_BOO_STATE_HIT;
    play_bank3_sound_at_position(NCS_SE_SCT_KTL_DAMAGE, &this->m_cam_space_pos);
}

void daTrs_c::update_key_boo_chase()
{
    short turn_rate;
    int speed_factor;
    int r;
    u8 st = this->m_hit_points;
    if (st == TRS_KEY_BOO_FULL_HP) {
        turn_rate = TRS_KEY_BOO_TURN_FULL_HP;
        speed_factor = TRS_KEY_BOO_SPEED_FULL_HP;
    } else if (st == TRS_KEY_BOO_HALF_HP) {
        turn_rate = TRS_KEY_BOO_TURN_HALF_HP;
        speed_factor = FX32_CONST(1.0);
    } else {
        turn_rate = TRS_KEY_BOO_TURN_LOW_HP;
        speed_factor = FX32_CONST(1.5);
    }
    if (this->m_chase_delay != 0) {
        turn_rate = 0;
        speed_factor = 0;
    }
    chase_mario(-TRS_CHASE_DY_UNITS, turn_rate, speed_factor);
    r = get_attack_status();
    if (r == -1) {
        this->m_state = KEY_BOO_STATE_BOUNCED_ON;
        return;
    }
    if (r == 1) {
        this->m_state = KEY_BOO_STATE_HIT;
        if (this->m_hit_points == 1)
            play_bank3_sound_at_position(NCS_SE_SCT_KTL_DOWN, &this->m_cam_space_pos);
        else
            play_bank3_sound_at_position(NCS_SE_SCT_KTL_DAMAGE, &this->m_cam_space_pos);
        return;
    }
    if (this->m_next_relocate_timer == 0) {
        this->m_state = KEY_BOO_STATE_RELOCATE;
        this->md_cc_ac_pos_c.flags |= DCC_DISABLED;
        this->m_target_opacity = 0;
        this->m_horz_speed = 0;
        stop();
        this->m_relocate_timer = TRS_UPDATE_KEY_BOO_CHASE_RELOCATE_TIMER_FRAMES;
        play_bank3_sound_at_position(NCS_SE_SCT_KTL_WARP_IN, &this->m_cam_space_pos);
        return;
    }
    if (this->m_attack_timer != 0)
        return;
    this->m_state = KEY_BOO_STATE_ATTACK;
    this->m_speed.y = 0;
    this->m_vert_accel = 0;
    play_bank3_sound_at_position(NCS_SE_SCT_KTL_BODYATTACK, &this->m_cam_space_pos);
    this->m_anm_model.set_anim(
            (BCAFile*)g_boss_teresa_fire_st_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
    );
    {
        unsigned int rnd = random_int_internal(&g_actor_rng.value);
        this->m_attack_repeats = (u8)((rnd >> 0x10) % 3);
    }
    this->m_horz_speed = 0;
}

void daTrs_c::update_key_boo_init()
{
    s32 scale;

    this->m_state = KEY_BOO_STATE_INTRO;
    this->m_opacity = 0;
    this->m_target_opacity = this->m_opacity;
    this->m_clsn_scale = FX32_CONST(1.0);
    this->m_hit_points = TRS_MAX_HIT_POINTS;

    scale = this->m_clsn_scale;
    this->m_scale.x = scale;
    this->m_scale.y = scale;
    this->m_scale.z = scale;
    this->md_cc_ac_pos_c.radius = this->m_clsn_radius * this->m_clsn_scale;
    this->md_cc_ac_pos_c.height = this->m_clsn_height * this->m_clsn_scale;
    this->m_boo_flags.visible = 1;
    this->md_cc_ac_pos_c.flags |= DCC_DISABLED;
    this->m_boo_flags.mirrored = 1;
    this->m_pos.x = -this->m_home_pos.x;
    this->m_angle.y += DEG(180);
    this->m_prev_angle.y += DEG(180);
    this->m_sub_state = 0;
    this->m_flags &= ~MFLAG_CLIP_RENDER;
}

void daTrs_c::update_big_boo()
{
    if (this->m_sound_count != 0) {
        if (this->m_variant == TRS_VARIANT_BIG_MERRY_GO_ROUND) {
            if (this->m_sound_count < TRS_BIG_BOO_MUSIC_FRAMES) {
                Audio::play_sub(NCS_BGM_NAZO, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(107), 1);
                this->m_sound_count += 1;
            } else {
                int r = Audio::play_sub(
                        NCS_BGM_NAZO, this->m_saved_music_volume >> 0xc, 0, FX32_CONST(127), 1
                );
                if (r != 0)
                    this->m_sound_count = 0;
            }
        } else {
            int r = Audio::play_secret_sound(this, (&this->m_sound_count));
            if (r != 0)
                this->m_sound_count = 0;
        }
    }

    switch (this->m_state) {
        case BIG_BOO_STATE_INACTIVE:
            update_big_boo_inactive();
            break;
        case BIG_BOO_STATE_CHASE:
            update_big_boo_chase();
            break;
        case BIG_BOO_STATE_BOUNCED_ON:
            update_big_boo_bounced_on();
            break;
        case BIG_BOO_STATE_HIT:
            update_big_boo_hit();
            break;
        case BIG_BOO_STATE_DEFEATED:
            update_big_boo_defeated();
            break;
        case BIG_BOO_STATE_APPROACH:
            update_big_boo_approach();
            break;
    }

    approach_target_opacity_and_update_scale();
}

void daTrs_c::update_big_boo_approach()
{
    m_horz_speed = FX32_CONST(5);
    int r = get_attack_status();
    if (r == -1) {
        m_state = BIG_BOO_STATE_BOUNCED_ON;
        return;
    }
    if (r == 1) {
        m_state = BIG_BOO_STATE_HIT;
        play_bank3_sound_at(NCS_SE_SCT_DSN_FALL, &m_cam_space_pos);
        return;
    }
    if (m_state_timer > TRS_UPDATE_BIG_BOO_APPROACH_STATE_TIMER_FRAMES_LIMIT)
        m_state = BIG_BOO_STATE_CHASE;
}

void daTrs_c::update_big_boo_defeated()
{
    this->m_boo_flags.hit_by_param3_player = 0;
    stop();

    if (this->m_state_timer <= TRS_DEFEAT_STAR_FRAME) {
        if (this->m_state_timer == TRS_DEFEAT_STAR_FRAME) {
            if (this->m_death_mode == 0) {
                award_star();
            } else if (this->m_death_mode == 1) {
                award_star_and_arm_trap();
            } else {
                award_star_veneer();
            }

            this->m_pos.x = this->m_home_pos.x;
            this->m_pos.y = this->m_home_pos.y;
            this->m_pos.z = this->m_home_pos.z;
        }
    } else if (this->m_death_mode == 0) {
        if (this->m_state_timer > TRS_DEFEAT_TRAP_DELAY_FRAMES && this->m_dist_to_player < FX32_CONST(600)) {
            dActor_c* trap = 0;
            for (;;) {
                trap = dActor_c::find_with_actor_id(BOO_SPAWN_KAIDAN, trap);
                if (trap == 0)
                    break;
                if ((trap->create_param >> TRS_TRAP_STEP_SHIFT & TRS_TRAP_STEP_MASK) == 0) {
                    ((daTrsTrap_c*)trap)->m_triggered = 1;
                    break;
                }
            }
            this->mark_for_destruction();
            play_bank3_sound_at(NCS_SE_SCT_CHO_DOWN, &this->m_cam_space_pos);
        }
    } else {
        this->mark_for_destruction();
        play_bank3_sound_at(NCS_SE_SCT_CHO_DOWN, &this->m_cam_space_pos);
    }
}

void daTrs_c::update_big_boo_hit()
{
    if (this->m_state_timer == 0) {
        if (!this->m_boo_flags.hit_by_param3_player) {
            this->m_hit_points--;
        }
    }
    if (this->m_hit_points == 0) {
        if (update_during_death() == 0)
            return;
        this->md_cc_ac_pos_c.flags |= DCC_DISABLED;
        this->m_trs_flags &= ~BOO_FLAG_VISIBLE;
        this->m_state = BIG_BOO_STATE_DEFEATED;
        this->m_prev_angle.x = 0;
        this->m_prev_angle.y = 0;
        this->m_prev_angle.z = 0;
        this->m_trs_flags |= BOO_FLAG_DEFEATED;
        return;
    }
    if (this->m_state_timer == 0) {
        this->m_clsn_scale -= TRS_HIT_SHRINK;
    }
    if (update_during_nonlethal_hit(TRS_HIT_WOBBLE_SCALE) != 0) {
        this->m_state = BIG_BOO_STATE_CHASE;
    }
}

void daTrs_c::spawn_key()
{
    struct FxVec3 v;
    v.x = this->m_pos.x;
    int y = this->m_pos.y;
    v.y = y;
    v.z = this->m_pos.z;
    v.y = y + FX32_CONST(100);
    int s = this->m_pos.x;
    if (s < 0)
        s = -s;
    v.x = s;
    dActor_c::spawn(BOO_SPAWN_OBJ_KEY, TRS_KEY_SPAWN_KIND, v, (0), this->m_area_idx, -1);
    play_bank3_sound_at_position(NCS_SE_SCT_KUPPA_KEYFALL, &this->m_cam_space_pos);
}

void daTrs_c::award_star_and_arm_trap()
{
    award_star();
    unsigned int id = this->m_cached_actor_id;
    if (id == 0)
        return;
    void* actor = dActor_c::find_with_id(id);
    this->m_found_actor = (dActor_c*)actor;
    void* p = this->m_found_actor;
    if (p != 0) {
        ((daTrsTrap_c*)p)->m_state = 1;
    }
    this->m_found_actor = 0;
}

void daTrs_c::award_star_veneer()
{
    award_star();
}

void daTrs_c::award_star()
{
    FxVec3 v;
    void* p;
    unsigned int id;

    v.x = this->m_pos.x;
    v.y = this->m_pos.y;
    v.z = this->m_pos.z;
    this->m_pos.y = this->m_pos.y + FX32_CONST(100);
    if (this->m_spawned_actor_id == 0) {
        return;
    }
    id = this->m_spawned_actor_id;
    p = dActor_c::find_with_id(id);
    this->m_found_actor = (dActor_c*)p;
    if (this->m_found_actor != 0) {
        (static_cast<daTrsIcon_c*>(this->m_found_actor))->spawn_tracked_star(v);
    }
    this->m_found_actor = 0;
}

void daTrsIcon_c::spawn_tracked_star(const FxVec3& pos)
{
    unsigned int val = TRS_STAR_SPAWN_MODE;
    this->untrack_and_spawn_star(this->m_track_star_id, this->mStarID, pos, val);
}

void daTrs_c::update_big_boo_bounced_on()
{
    if (update_after_bounced_on(TRS_BOUNCED_WOBBLE_SCALE))
        this->m_state = BIG_BOO_STATE_CHASE;
}

void daTrs_c::update_big_boo_chase()
{
    short turn_rate;
    int speed_factor;
    int attack_status;
    unsigned char mode;

    this->m_boo_flags.hit_by_param3_player = 0;
    mode = this->m_hit_points;
    if (mode == TRS_KEY_BOO_FULL_HP) {
        turn_rate = TRS_KEY_BOO_TURN_FULL_HP;
        speed_factor = TRS_KEY_BOO_SPEED_FULL_HP;
    } else if (mode == TRS_KEY_BOO_HALF_HP) {
        turn_rate = TRS_KEY_BOO_TURN_HALF_HP;
        speed_factor = FX32_CONST(1.0);
    } else {
        turn_rate = TRS_KEY_BOO_TURN_LOW_HP;
        speed_factor = FX32_CONST(1.5);
    }
    if (this->m_chase_delay != 0) {
        turn_rate = 0;
        speed_factor = 0;
    }
    chase_mario(-TRS_CHASE_DY_UNITS, turn_rate, speed_factor);
    attack_status = get_attack_status();
    if (this->m_variant == TRS_VARIANT_BIG_MERRY_GO_ROUND) {
        if (is_trap_occupied() == 0) {
            this->m_state = BIG_BOO_STATE_INACTIVE;
        }
    } else {
        if (should_be_stopped() != 0) {
            this->m_state = BIG_BOO_STATE_INACTIVE;
        }
    }
    if (attack_status == -1) {
        this->m_state = BIG_BOO_STATE_BOUNCED_ON;
        return;
    }
    if (attack_status != 1) {
        return;
    }
    this->m_state = BIG_BOO_STATE_HIT;
    play_bank3_sound_at(NCS_SE_SCT_DSN_FALL, &this->m_cam_space_pos);
}

void daTrs_c::update_big_boo_inactive()
{
    if (this->m_variant == TRS_VARIANT_BIG_GHOST_HUNT || this->m_variant == TRS_VARIANT_BIG_KEY) {
        set_secondary_camera_focus();
        this->m_boo_defeat_count = TRS_BIG_BOO_DEFEAT_COUNT_PREPARED;
    }

    if (this->m_variant == TRS_VARIANT_BIG_MERRY_GO_ROUND)
        find_trap(BOO_SPAWN_MERRYGOROUND);

    this->m_big_boo_id = 0;
    this->m_opacity = TRS_OPACITY_FADED;

    if (should_be_active() != 0 && this->m_boo_defeat_count >= TRS_BOOS_TO_DEFEAT) {
        char* r;
        s32 scale;

        this->m_boo_flags.visible = 1;
        this->m_hit_points = TRS_MAX_HIT_POINTS;
        this->m_clsn_scale = s_big_boo_clsn_scale_by_variant[this->m_variant - TRS_VARIANT_BIG_GHOST_HUNT];
        scale = this->m_clsn_scale;
        this->m_scale = FxVec3(scale, scale, scale);

        this->m_anm_model.set_polygon_id(TRS_POLYGON_ID_TRANSLUCENT);

        if (this->m_variant == TRS_VARIANT_BIG_MERRY_GO_ROUND) {
            this->m_saved_music_volume = g_music_volume;

            if (!this->m_boo_flags.sound_started) {
                Audio::play_sub(NCS_BGM_NAZO, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(107), 1);
                this->m_sound_count = 1;
                this->m_boo_flags.sound_started = 1;
            }

            this->m_horz_speed = FX32_CONST(0.5);
            this->m_state = BIG_BOO_STATE_APPROACH;
            r = (char*)dActor_c::find_with_actor_id(BOO_SPAWN_MERRYGOROUND, 0);

            if (r != 0)
                this->m_prev_angle.y = vec3_horz_angle(&this->m_pos, &((dActor_c*)r)->m_pos);
        } else {
            if (this->m_variant == TRS_VARIANT_BIG_BALCONY)
                spawn_star_marker();
            this->m_state = BIG_BOO_STATE_CHASE;
        }

        this->m_target_opacity = TRS_OPACITY_FULL;
        this->md_cc_ac_pos_c.radius = this->m_clsn_radius * this->m_clsn_scale;
        this->md_cc_ac_pos_c.height = this->m_clsn_height * this->m_clsn_scale;
        this->md_cc_ac_pos_c.flags &= ~DCC_DISABLED;
    } else {
        this->m_boo_flags.visible = 0;
        this->md_cc_ac_pos_c.flags |= DCC_DISABLED;
        stop();
    }
}

void daTrs_c::update_leashed_boo()
{
    switch (this->m_state) {
        case BOO_STATE_INACTIVE:
            update_leashed_inactive();
            break;
        case BOO_STATE_CHASE:
            update_leashed_chase();
            break;
        case BOO_STATE_BOUNCED_ON:
            update_bounced_on();
            break;
        case BOO_STATE_DYING:
            update_dying();
            break;
        case BOO_STATE_NONLETHAL_HIT:
            update_nonlethal_hit();
            break;
    }
    approach_target_opacity_and_update_scale();
}

void daTrs_c::update_boo()
{
    switch (this->m_state) {
        case BOO_STATE_INACTIVE:
            update_inactive();
            break;
        case BOO_STATE_CHASE:
            update_chase();
            break;
        case BOO_STATE_BOUNCED_ON:
            update_bounced_on();
            break;
        case BOO_STATE_DYING:
            update_dying();
            break;
        case BOO_STATE_NONLETHAL_HIT:
            update_nonlethal_hit();
            break;
        case BOO_STATE_DEFEATED:
            update_defeated();
            break;
        case BOO_STATE_EMERGE:
            update_emerge();
            break;
    }
    approach_target_opacity_and_update_scale();
}

void daTrs_c::update_defeated()
{
    void* talker;
    u8 st;

    talker = this->m_talk_player;
    if (talker == 0 || this->m_variant != TRS_VARIANT_GHOST_HUNT) {
        kill_and_track_in_death_table();
        play_bank3_sound_at(NCS_SE_SCT_CHO_DOWN, &this->m_cam_space_pos);
        if ((this->m_cap_id & TRS_CAP_ID_MASK) >= TRS_NO_CAP)
            return;

        {
            void* cap;
            this->m_pos.x = this->m_home_pos.x;
            this->m_pos.y = this->m_home_pos.y;
            this->m_pos.z = this->m_home_pos.z;
            this->m_area_id = this->m_area_idx;
            this->m_prev_angle.x = this->m_home_angle_x;
            this->m_prev_angle.y = this->m_home_angle_y;
            this->m_prev_angle.z = this->m_home_angle_z;

            s16* src = &this->m_prev_angle.x;
            this->m_angle.x = src[0];
            this->m_angle.y = src[1];
            this->m_angle.z = src[2];

            cap = respawn_if_has_cap();
            if (cap == 0)
                return;
            ((daTrs_c*)cap)->m_trs_flags &= ~TRS_FLAG_CARRYING;
        }
        return;
    }

    st = this->m_sub_state;
    switch (st) {
        case DEFEATED_STEP_START_TALK:
            if (((daPly_c*)talker)->start_talk(*this, 1) == 0)
                return;
            this->m_sub_state++;
            return;

        case DEFEATED_STEP_MESSAGE: {
            void* found;
            this->m_found_actor = dActor_c::find_with_id(this->m_big_boo_id);
            found = this->m_found_actor;
            if (found != 0) {
                s32* cnt = &((daTrs_c*)found)->m_boo_defeat_count;
                *cnt = *cnt + 1;
            }
            found = this->m_found_actor;
            if (found != 0 && ((daTrs_c*)found)->m_boo_defeat_count == TRS_BOOS_TO_DEFEAT) {
                ((daPly_c*)talker)
                        ->show_message(
                                *this, TRS_MSG_UPDATE_DEFEATED, &this->m_pos, 0, TRS_SHOW_MESSAGE_LAST
                        );
            } else {
                ((daPly_c*)talker)
                        ->show_message(
                                *this, TRS_MSG_UPDATE_DEFEATED_2, &this->m_pos, 0, TRS_SHOW_MESSAGE_LAST
                        );
            }
            this->m_found_actor = 0;
            this->m_sub_state++;
            play_bank3_sound_at(NCS_SE_SCT_TEL_MESSAGE, &this->m_cam_space_pos);
            return;
        }

        case DEFEATED_STEP_COUNT_KILL:
            if (g_msg_box_open != 0)
                return;
            play_bank3_sound_at(NCS_SE_SCT_CHO_DOWN, &this->m_cam_space_pos);
            if (this->m_big_boo_id != 0) {
                void* found;
                this->m_found_actor = dActor_c::find_with_id(this->m_big_boo_id);
                found = this->m_found_actor;
                if (found != 0 && ((daTrs_c*)found)->m_boo_defeat_count == TRS_BOOS_TO_DEFEAT) {
                    ((daTrs_c*)found)->spawn_star_marker();
                    this->m_sound_count++;
                }
            }
            this->m_sub_state++;
            return;

        case DEFEATED_STEP_SECRET_SOUND:
            if (this->m_sound_count != 0) {
                if (Audio::play_secret_sound(this, (&this->m_sound_count)) == 0)
                    return;
                this->mark_for_destruction();
                if ((this->m_cap_id & TRS_CAP_ID_MASK) >= TRS_NO_CAP)
                    return;

                {
                    void* cap2;
                    this->m_pos.x = this->m_home_pos.x;
                    this->m_pos.y = this->m_home_pos.y;
                    this->m_pos.z = this->m_home_pos.z;
                    this->m_area_id = this->m_area_idx;
                    this->m_prev_angle.x = this->m_home_angle_x;
                    this->m_prev_angle.y = this->m_home_angle_y;
                    this->m_prev_angle.z = this->m_home_angle_z;
                    s16* src = &this->m_prev_angle.x;
                    this->m_angle.x = src[0];
                    this->m_angle.y = src[1];
                    this->m_angle.z = src[2];

                    cap2 = respawn_if_has_cap();
                    if (cap2 == 0)
                        return;
                    ((daTrs_c*)cap2)->m_trs_flags &= ~TRS_FLAG_CARRYING;
                }
                return;
            }
            this->mark_for_destruction();
            if ((this->m_cap_id & TRS_CAP_ID_MASK) >= TRS_NO_CAP)
                return;

            {
                void* cap3;
                this->m_pos.x = this->m_home_pos.x;
                this->m_pos.y = this->m_home_pos.y;
                this->m_pos.z = this->m_home_pos.z;
                this->m_area_id = this->m_area_idx;
                this->m_prev_angle.x = this->m_home_angle_x;
                this->m_prev_angle.y = this->m_home_angle_y;
                this->m_prev_angle.z = this->m_home_angle_z;
                s16* src = &this->m_prev_angle.x;
                this->m_angle.x = src[0];
                this->m_angle.y = src[1];
                this->m_angle.z = src[2];

                cap3 = respawn_if_has_cap();
                if (cap3 != 0) {
                    ((daTrs_c*)cap3)->m_trs_flags &= ~TRS_FLAG_CARRYING;
                }
            }
            return;
    }
}

void daTrs_c::update_dying()
{
    if (!update_during_death())
        return;
    if (this->m_death_mode != 0) {
        kill_and_track_in_death_table();
        play_bank3_sound_at(NCS_SE_SCT_CHO_DOWN, &this->m_cam_space_pos);
        if ((this->m_cap_id & TRS_CAP_ID_MASK) >= TRS_NO_CAP)
            return;
        this->m_pos.x = this->m_home_pos.x;
        this->m_pos.y = this->m_home_pos.y;
        this->m_pos.z = this->m_home_pos.z;
        this->m_area_id = this->m_area_idx;
        this->m_prev_angle.x = this->m_home_angle_x;
        this->m_prev_angle.y = this->m_home_angle_y;
        this->m_prev_angle.z = this->m_home_angle_z;

        s16* src = &this->m_prev_angle.x;
        this->m_angle.x = src[0];
        this->m_angle.y = src[1];
        this->m_angle.z = src[2];
        daTrs_c* r = (daTrs_c*)respawn_if_has_cap();
        if (r == 0)
            return;
        r->m_trs_flags &= ~TRS_FLAG_CARRYING;
    } else {
        this->m_state = BOO_STATE_DEFEATED;
        this->m_sub_state = 0;
        {
            this->md_cc_ac_pos_c.flags |= DCC_DISABLED;
        }
        this->m_trs_flags &= ~BOO_FLAG_VISIBLE;
    }
}

void daTrs_c::update_bounced_on()
{
    if (update_after_bounced_on(TRS_BOUNCED_WOBBLE_SCALE))
        this->m_state = BOO_STATE_CHASE;
}

void daTrs_c::update_leashed_chase()
{
    this->m_boo_flags.hit_by_param3_player = 0;
    if (this->m_state_timer == 0) {
        unsigned random = random_int_internal(&g_actor_rng.value);
        this->m_speed_jitter = ((random >> 16) & TRS_SPEED_JITTER_MASK) * TRS_SPEED_JITTER_STEP;
        random = random_int_internal(&g_actor_rng.value);
        {
            int x = (random >> 16) & TRS_SPEED_JITTER_MASK;
            this->m_turn_jitter = FX_MUL(x, TRS_TURN_JITTER_SCALE);
        }
    }
    if (this->m_chase_delay == 0) {
        chase_mario_on_leash(
                -TRS_CHASE_DY_UNITS, (short)(this->m_turn_jitter + TRS_TURN_RATE_BASE), FX32_CONST(0.75)
        );
    }
    handle_attack_status();
}

void daTrs_c::update_chase()
{
    this->m_trs_flags &= ~BOO_FLAG_HIT_BY_PARAM3_PLAYER;
    if (this->m_state_timer == 0) {
        u32 random = random_int_internal(&g_actor_rng.value);
        this->m_speed_jitter = ((random >> 16) & TRS_SPEED_JITTER_MASK) * TRS_SPEED_JITTER_STEP;
        u32 ri = random_int_internal(&g_actor_rng.value);
        int x = TRS_SPEED_JITTER_MASK & (ri >> 16);
        this->m_turn_jitter = FX_MUL(x, TRS_TURN_JITTER_SCALE);
    }
    if (this->m_chase_delay == 0) {
        chase_mario(
                -TRS_CHASE_DY_UNITS,
                (short)(this->m_turn_jitter + TRS_TURN_RATE_BASE),
                TRS_LEASH_CHASE_SPEED_FACTOR
        );
    }
    handle_attack_status();
}

#undef M

void daTrs_c::update_nonlethal_hit()
{
    if (update_during_nonlethal_hit(TRS_HIT_WOBBLE_SCALE))
        this->m_state = BOO_STATE_CHASE;
}

void daTrs_c::update_emerge()
{
    this->m_boo_flags.hit_by_param3_player = 0;
    if (this->m_state_timer >= TRS_UPDATE_EMERGE_STATE_TIMER_FRAMES_LIMIT) {
        this->m_state = BOO_STATE_CHASE;
    } else {
        this->m_speed.y = 0;
        this->m_horz_speed = 0x7ccc;
        oscillate(0);
    }
    handle_attack_status();
}

void daTrs_c::update_carried_item_pos()
{
    if (!this->m_boo_flags.carrying)
        return;

    this->m_carried_pos = this->m_pos;

    if (this->m_carried_id == BOO_SPAWN_T_BASKET) {
        this->m_carried_pos.y += FX32_CONST(60);
        return;
    }
    this->m_carried_pos.y += FX32_CONST(10);
}

void daTrs_c::handle_attack_status()
{
    int attack_status = get_attack_status();
    if (should_be_stopped() != 0)
        this->m_state = BOO_STATE_INACTIVE;
    if (attack_status == -1) {
        this->m_state = BOO_STATE_BOUNCED_ON;
        return;
    }
    if (attack_status != 1)
        return;
    begin_defeat();
}

void daTrs_c::update_leashed_inactive()
{
    stop();
    this->m_state = BOO_STATE_CHASE;
    this->m_clsn_scale = FX32_CONST(1.0);
    this->m_target_opacity = TRS_OPACITY_FULL;
}

void daTrs_c::update_inactive()
{
    if (this->m_death_mode == TRS_DEATH_MODE_VENEER)
        this->m_unused_death_word = TRS_UNUSED_DEATH_WORD;
    stop();
    find_parent_big_boo();
    if (should_be_active() != 0) {
        if (this->m_death_mode != TRS_DEATH_MODE_VENEER)
            this->m_state = BOO_STATE_EMERGE;
        else
            this->m_state = BOO_STATE_CHASE;
    }
    this->m_clsn_scale = FX32_CONST(1.0);
    this->m_target_opacity = TRS_OPACITY_FULL;
}

void daTrs_c::find_trap(unsigned int id)
{
    void* r = (void*)this->m_cached_actor_id;
    if (r != 0)
        return;
    void* a = dActor_c::find_with_actor_id(id, 0);
    this->m_found_actor = (dActor_c*)a;
    a = this->m_found_actor;
    if (a != 0) {
        this->m_cached_actor_id = ((dActor_c*)a)->unique_id;
    }
}

void daTrs_c::find_parent_big_boo()
{
    unsigned int id;
    dActor_c* a;
    if (this->m_big_boo_id != 0)
        return;
    id = BOO_SPAWN_BOSS_TERESA;
    a = 0;
    for (;;) {
        a = dActor_c::find_with_actor_id(id, a);
        if (a == 0)
            return;
        unsigned char t = ((daTrs_c*)a)->m_variant;
        if (t == TRS_VARIANT_BIG_BALCONY)
            break;
        if (t == TRS_VARIANT_BIG_MERRY_GO_ROUND)
            break;
    }
    this->m_big_boo_id = a->unique_id;
}

void daTrs_c::chase_mario_on_leash(int unused, s16 a2, int a3)
{
    if (vanish_or_appear() != 0) {
        if (vec3_horz_dist(&this->m_pos, &this->m_home_pos) >= this->m_leash_dist) {
            this->m_target_angle_y = vec3_horz_angle(&this->m_pos, &this->m_home_pos);
            this->m_state_timer = 0;
        } else if (vec3_horz_dist(&this->m_home_pos, &this->m_closest_player->m_pos) < this->m_leash_dist) {
            this->m_target_angle_y = this->m_angle_to_player;
            this->m_state_timer = 0;
        } else {
            unsigned rnd
                    = (unsigned)random_int_internal(&g_actor_rng.value) >> 16 & TRS_LEASH_TURN_JITTER_MASK;
            if (this->m_state_timer >= rnd + TRS_LEASH_TURN_MIN_FRAMES) {
                int rnd2 = (int)((unsigned)random_int_internal(&g_actor_rng.value) >> 16
                                 & TRS_LEASH_TURN_RANGE_MASK)
                        - DEG(45);
                this->m_target_angle_y = this->m_prev_angle.y + rnd2;
                this->m_state_timer = 0;
            }
        }

        approach_linear(this->m_prev_angle.y, this->m_target_angle_y, a2);
        this->m_speed.y = 0;
        set_vel_from_player_vel(FX32_CONST(10) - this->m_speed_jitter, a3);

        if (this->m_horz_speed != 0) {
            oscillate(0);
        } else {
            empty_oscillate_step();
        }
    } else {
        this->m_horz_speed = 0;
        this->m_speed.y = 0;
        empty_oscillate_step();
    }
}

void daTrs_c::chase_mario(int min_dy_units, short turn_rate, int speed_factor)
{
    int thresh;
    short angle;

    if (vanish_or_appear() != 0) {
        if (this->m_boo_flags.mirrored) {
        } else {
            if (this->m_attack_timer != 0) {
                this->m_attack_timer--;
            }
        }
        if (this->m_next_relocate_timer != 0) {
            this->m_next_relocate_timer--;
        }

        {
            unsigned char st = this->m_variant;
            if (st == TRS_VARIANT_BIG_KEY || st == TRS_VARIANT_PLAIN_BOO)
                thresh = 0x7fffffff;
            else
                thresh = FX32_CONST(1500);
        }

        if (g_current_sublevel == SUBLEVEL_MAIN_GARDEN
            && vec3_horz_dist(&this->m_home_pos, &this->m_closest_player->m_pos) > thresh) {
            angle = vec3_horz_angle(&this->m_pos, &this->m_home_pos);
        } else {
            if (vec3_horz_dist(&this->m_pos, &this->m_closest_player->m_pos) <= thresh)
                angle = this->m_angle_to_player;
            else
                angle = vec3_horz_angle(&this->m_pos, &this->m_home_pos);
        }

        approach_linear(this->m_prev_angle.y, angle, turn_rate);
        this->m_speed.y = 0;

        {
            daPly_c* p = this->m_closest_player;
            if (p->m_is_airborne == 0) {
                int my_y = this->m_pos.y;
                int other_y = p->m_pos.y;
                int dy = my_y - other_y;
                if ((min_dy_units << 0xc) < dy && dy < FX32_CONST(500)
                    && (this->m_home_pos.y - my_y) < FX32_CONST(250)) {
                    this->m_speed.y = this->deadband_step(my_y, other_y, FX32_CONST(10), FX32_CONST(2));
                }
            }
        }

        set_vel_from_player_vel(FX32_CONST(10) - this->m_speed_jitter, speed_factor);
        if (this->m_horz_speed != 0) {
            oscillate(0);
            return;
        }
        empty_oscillate_step();
        return;
    }

    this->m_horz_speed = 0;
    this->m_speed.y = 0;
    empty_oscillate_step();
}

void daTrs_c::set_vel_from_player_vel(int min_speed, int speed_factor)
{
    int half_factor = speed_factor >> 1;
    int player_speed = this->m_closest_player->m_horz_speed;
    int scaled_min = FX_MUL(min_speed, half_factor);
    if (player_speed < scaled_min) {
        this->m_horz_speed = scaled_min;
        return;
    }
    this->m_horz_speed = FX_MUL(player_speed, half_factor);
}

int daTrs_c::deadband_step(int value, int target, int deadband, int step)
{
    int diff = value - target;
    if (diff > 0) {
        if (diff < deadband)
            return 0;
        return -step;
    } else {
        deadband = -deadband;
        if (diff > deadband)
            return 0;
        return step;
    }
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == BOO_SPAWN_PLAYER;
}

int daTrs_c::get_attack_status()
{
    dActor_c* actor;
    daPly_c* player;
    u32 id;
    FxVec3 v1, v2;

    id = this->md_cc_ac_pos_c.other_owner;
    if (id != 0) {
        if (this->md_cc_ac_pos_c.hit_flags & TRS_HIT_MASK) {
            void* found;

            this->md_cc_ac_pos_c.flags |= DCC_DISABLED;
            found = (void*)dActor_c::find_with_id(this->md_cc_ac_pos_c.other_owner);
            if (found) {
                this->m_talk_player = (daPly_c*)found;

                {
                    if (is_player_actor((dActor_c*)found)) {
                        if (((dActor_c*)found)->create_param == PLAYER_CHAR_YOSHI) {
                            this->m_trs_flags |= BOO_FLAG_HIT_BY_PARAM3_PLAYER;
                        }
                    }
                }
            }
            return 1;
        }

        actor = dActor_c::find_with_id(id);
        if (actor != 0) {
            if (this->md_cc_ac_pos_c.hit_flags & DCC_PLAYER) {
                player = static_cast<daPly_c*>(actor);
                if (player->m_is_vanish != 0)
                    return 0;

                if (player->m_is_metal != 0) {
                    this->md_cc_ac_pos_c.flags |= DCC_DISABLED;
                    this->m_talk_player = (daPly_c*)dActor_c::find_with_id(this->md_cc_ac_pos_c.other_owner);
                    return 1;
                }

                if (this->jumped_on_by_player(this->md_cc_ac_pos_c, *player) != 0) {
                    player->bounce_off(FX32_CONST(40));
                    play_bank3_sound_at(NCS_SE_SCT_TEL_CRASH, &this->m_cam_space_pos);
                    return -1;
                }

                {
                    if (is_actor_id(this, BOO_SPAWN_BOSS_TERESA)) {
                        if (player->m_is_airborne != 0) {
                            player->bounce_off(FX32_CONST(40));
                            play_bank3_sound_at(NCS_SE_SCT_TEL_CRASH, &this->m_cam_space_pos);
                            return -1;
                        }

                        v1 = this->m_pos;
                        player->hurt(v1, this->m_hurt_damage, FX32_CONST(12), 1, 0, 1);
                        play_bank3_sound_at(NCS_SE_SCT_TEL_CRASH, &this->m_cam_space_pos);
                        return -1;
                    }
                }

                if ((this->md_cc_ac_pos_c.hit_flags & DCC_MEGA_CHARACTER) != 0
                    && (this->m_variant < TRS_VARIANT_GHOST_HUNT || this->m_variant >= TRS_VARIANT_COIN
                        || this->m_variant <= TRS_VARIANT_PLAIN_BOO)) {
                    daPly_c* found2;
                    Vector316 spin;

                    this->md_cc_ac_pos_c.flags |= DCC_DISABLED;
                    found2 = (daPly_c*)dActor_c::find_with_id(this->md_cc_ac_pos_c.other_owner);
                    if (found2) {
                        this->m_talk_player
                                = (daPly_c*)dActor_c::find_with_id(this->md_cc_ac_pos_c.other_owner);

                        spin.x = -FX32_CONST(2);
                        spin.y = 0;
                        spin.z = 0;
                        kill_by_invincible_char(spin, *found2, 0);

                        this->m_angle.y += DEG(180);
                        return 1;
                    }
                } else {
                    v2 = this->m_pos;
                    player->hurt(v2, this->m_hurt_damage, FX32_CONST(12), 1, 0, 1);
                    play_bank3_sound_at(NCS_SE_SCT_TEL_CRASH, &this->m_cam_space_pos);
                    return -1;
                }
            }
        }
    }
    return 0;
}

int daTrs_c::update_during_death()
{
    FxVec3 v, w;

    if (this->m_state_timer == 0) {
        this->m_horz_speed = FX32_CONST(40);
        this->m_prev_angle.y = this->m_closest_player->m_angle.y;
        this->m_child_deaths = 1;
        this->m_boo_flags.follow_heading = 0;
    } else {
        if (this->m_state_timer == TRS_FADE_START_FRAME)
            this->m_target_opacity = TRS_MIN_VISIBLE_OPACITY;

        if (this->m_state_timer > TRS_FLY_AWAY_MAX_FRAMES || this->m_with_mesh_clsn.is_on_wall() != 0) {
            if (this->m_variant == TRS_VARIANT_BIG_KEY) {
                int x = this->m_pos.x;
                v.x = x;
                v.y = this->m_pos.y;
                v.z = this->m_pos.z;
                if (this->m_boo_flags.mirrored)
                    v.x = x * (u32)-1;
                w = v;
                this->poof_dust_at(w);
            } else {
                poof_dust();
            }

            this->m_child_deaths = TRS_CHILD_DEATH_VANISHED;

            if (this->m_variant != 0 && this->m_big_boo_id != 0) {
                this->m_found_actor = dActor_c::find_with_id(this->m_big_boo_id);
                if (this->m_found_actor != 0) {
                    if (this->m_variant != TRS_VARIANT_GHOST_HUNT) {
                        ((daTrs_c*)this->m_found_actor)->m_boo_defeat_count += 1;
                    }
                    ((daTrs_c*)this->m_found_actor)->spawn_star_marker();
                }
                this->m_found_actor = 0;
            }
            return 1;
        }
    }

    this->m_speed.y = FX32_CONST(5);
    this->m_angle.z += DEG(11.25);
    this->m_angle.y += DEG(11.25);
    return 0;
}

int daTrs_c::update_during_nonlethal_hit(int speed)
{
    u16 t;

    stop();
    if (m_state_timer == 0)
        set_move_yaw_for_during_hit(1);
    t = m_state_timer;
    if (t < TRS_HIT_SPIN_FRAMES) {
        move_during_hit(1, ((speed * s_boo_hit_rotations.angles[t]) << 12) / TRS_HIT_ROTATION_SCALE);
    } else if (t < TRS_HIT_SHAKE_END_FRAME) {
        shake_after_hit();
    } else {
        md_cc_ac_pos_c.flags &= ~DCC_DISABLED;
        reset_after_hit();
        m_state = BOO_STATE_CHASE;
        return 1;
    }
    return 0;
}

int daTrs_c::update_after_bounced_on(int arg)
{
    unsigned int t;

    stop();
    if (m_state_timer == 0)
        set_move_yaw_for_during_hit(0);
    t = m_state_timer;
    if (t < TRS_HIT_SPIN_FRAMES) {
        move_during_hit(0, ((arg * s_boo_hit_rotations.angles[t]) << 12) / TRS_HIT_ROTATION_SCALE);
    } else {
        md_cc_ac_pos_c.flags &= ~DCC_DISABLED;
        reset_after_hit();
        m_state = BOO_STATE_CHASE;
        return 1;
    }
    return 0;
}

void daTrs_c::reset_after_hit()
{
    this->m_prev_angle.y = this->m_pre_knockback_angle_y;
    this->m_boo_flags.follow_heading = 1;
}

void daTrs_c::shake_after_hit()
{
    m_angle.y
            += (FX_CosIdx((u16)(s16)((m_state_timer - TRS_HIT_SHAKE_START_FRAME) << 13) >> 4) << 10) / 0x1000;
}

void daTrs_c::move_during_hit(int cond, int val)
{
    s16 ang = (m_state_timer + 1) << 11;

    m_horz_speed = val;
    m_speed.y = FX_CosIdx((u16)ang >> 4);
    m_prev_angle.y = m_knockback_angle_y;
    if (cond == 0)
        return;

    m_angle.y += s_boo_hit_rotations.angles[m_state_timer];
    m_angle.z += s_boo_hit_rotations.angles[m_state_timer];
}

void daTrs_c::set_move_yaw_for_during_hit(int cond)
{
    md_cc_ac_pos_c.flags |= DCC_DISABLED;
    m_boo_flags.follow_heading = 0;
    m_pre_knockback_angle_y = m_prev_angle.y;
    if (cond != 0) {
        m_knockback_angle_y = m_closest_player->m_angle.y;
        return;
    }
    s16 base = m_prev_angle.y;
    if (FX_CosIdx((u16)(s16)(base - m_angle_to_player) >> 4) < 0)
        m_knockback_angle_y = base;
    else
        m_knockback_angle_y = base + DEG(180);
}

int daTrs_c::vanish_or_appear()
{
    int bearing_to_player = get_subtraction(this->m_angle_to_player, this->m_prev_angle.y);
    int facing_diff = get_subtraction(this->m_prev_angle.y, this->m_closest_player->m_angle.y);
    int ret = 0;
    this->m_speed.y = 0;
    if (bearing_to_player > TRS_STARED_AT_MAX_BEARING || facing_diff < TRS_STARED_AT_MIN_FACING) {
        if (this->m_opacity == TRS_OPACITY_FADED) {
            this->m_target_opacity = TRS_OPACITY_FULL;
            if (this->m_variant != TRS_VARIANT_BIG_KEY)
                play_bank3_sound_at(NCS_SE_SCT_TEL_MESSAGE, &this->m_cam_space_pos);
            this->m_chase_delay = TRS_VANISH_OR_APPEAR_CHASE_DELAY_FRAMES;
        }
        if (this->m_opacity > TRS_OPACITY_PARTIAL)
            ret = 1;
    } else {
        if (this->m_opacity == TRS_OPACITY_FULL)
            this->m_target_opacity = TRS_OPACITY_FADED;
    }
    return ret;
}

void daTrs_c::empty_oscillate_step()
{ }

void daTrs_c::oscillate(int force)
{
    if (m_opacity != TRS_OPACITY_FULL && force == 0)
        return;
    m_scale.x = m_clsn_scale + (FX_SinIdx(m_wobble_phase >> 4) << 3) / TRS_WOBBLE_DENOM;
    m_scale.y = m_clsn_scale + -(FX_SinIdx(m_wobble_phase >> 4) << 3) / TRS_WOBBLE_DENOM;
    m_scale.z = m_scale.x;
    empty_oscillate_step();
    md_cc_ac_pos_c.radius = m_clsn_radius * m_scale.x;
    md_cc_ac_pos_c.height = m_clsn_height * m_scale.y;
}

void daTrs_c::approach_target_opacity_and_update_scale()
{
    u8 cur = this->m_opacity;
    u8 tgt = this->m_target_opacity;
    int v;
    if (tgt != cur) {
        if (tgt > cur) {
            if (cur + TRS_OPACITY_STEP >= tgt) {
                this->m_opacity = tgt;
            } else {
                this->m_opacity += TRS_OPACITY_STEP;
            }
        } else {
            if (cur - TRS_OPACITY_STEP > tgt) {
                this->m_opacity -= TRS_OPACITY_STEP;
            } else {
                this->m_opacity = tgt;
            }
        }
    }
    if (this->m_opacity == TRS_OPACITY_FULL) {
        this->m_anm_model.set_polygon_id(1);
    } else if (this->m_boo_flags.mirrored) {
        this->m_anm_model.set_polygon_id(TRS_POLYGON_ID_MIRRORED);
    } else {
        this->m_anm_model.set_polygon_id(TRS_POLYGON_ID_TRANSLUCENT);
    }
    v = this->m_clsn_scale * TRS_FADE_SCALE_BASE / TRS_FADE_SCALE_DENOM
            + this->m_clsn_scale * (this->m_opacity * 2) / TRS_FADE_SCALE_OPACITY_DENOM;
    this->m_scale.x = v;
    this->m_scale.y = v;
    this->m_scale.z = v;
    this->md_cc_ac_pos_c.radius = this->m_clsn_radius * v;
    this->md_cc_ac_pos_c.height = this->m_clsn_height * v;
}

void daTrs_c::spawn_courtyard_boo_triplet()
{
    FxVec3 pos;
    FxVec3 spawn_pos;
    Vector316 rot;
    int i;

    static FxVec3 s_courtyard_boo_triplet_positions[3] = {
        FxVec3(0, FX32_CONST(50), 0),
        FxVec3(FX32_CONST(210), FX32_CONST(110), FX32_CONST(210)),
        FxVec3(-FX32_CONST(210), FX32_CONST(70), -FX32_CONST(210)),
    };

    if (count_stars() < TRS_STARS_REQUIRED) {
        this->mark_for_destruction();
        return;
    }

    for (i = 0; i < TRS_NUM_COURTYARD_BOO_TRIPLET_POSITIONS; i++) {
        vec3_add(&spawn_pos, &this->m_pos, &s_courtyard_boo_triplet_positions[i]);
        pos = spawn_pos;
        rot.x = this->m_prev_angle.x;
        rot.y = this->m_prev_angle.y;
        rot.z = this->m_prev_angle.z;
        rot.y = (u32)random_int_internal(&g_actor_rng.value) >> 16;
        dActor_c::spawn(
                BOO_SPAWN_TERESA, TRS_SPAWN_HIGH_BITS | TRS_VARIANT_COIN, pos, &rot, this->m_area_idx, -1
        );
    }
    this->mark_for_destruction();
}

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
}

int daTrs_c::should_be_active()
{
    int active_dist;
    int v;
    if (is_actor_id(this, BOO_SPAWN_BOSS_TERESA) && this->m_variant != TRS_VARIANT_BIG_KEY) {
        active_dist = FX32_CONST(742);
    } else {
        v = this->m_variant;
        if (v == TRS_VARIANT_PLAIN_BOO)
            active_dist = TRS_ALWAYS_NEAR_DIST;
        else
            active_dist = FX32_CONST(1500);
    }
    v = this->m_variant;
    if (v == TRS_VARIANT_BIG_MERRY_GO_ROUND || v == 1) {
        if (is_trap_occupied() != 0)
            return 1;
        return 0;
    }
    if (should_be_stopped() == 0) {
        if (this->m_dist_to_player < active_dist)
            return 1;
    }
    return 0;
}

int daTrs_c::should_be_stopped()
{
    unsigned char v = this->m_variant;
    if (v == TRS_VARIANT_BIG_MERRY_GO_ROUND || v == 1) {
        return is_trap_occupied() == 0;
    }
    return 0;
}

void daTrs_c::stop()
{
    this->m_horz_speed = 0;
    this->m_speed.y = 0;
    this->m_vert_accel = 0;
    this->m_chase_delay = TRS_STOP_CHASE_DELAY_FRAMES;
}

int daTBasket_c::cleanup_resources()
{
    g_t_basket_model_file.release();
    return 1;
}

int daTrs_c::cleanup_resources()
{
    int b;
    int* cnt;

    if (m_spawned_actor_id != 0) {
        m_found_actor = dActor_c::find_with_id(m_spawned_actor_id);
        if (m_found_actor != 0)
            m_found_actor->mark_for_destruction();
        m_found_actor = 0;
    }
    if (m_spawner_id != 0) {
        m_found_actor = dActor_c::find_with_id(m_spawner_id);
        if (m_found_actor != 0) {
            cnt = &((daTrs_c*)m_found_actor)->m_child_deaths;
            (*cnt)++;
        }
        m_found_actor = 0;
    }
    if (m_carried_id == BOO_SPAWN_BLUE_COIN)
        unload_blue_coin_model();
    else if (m_carried_id == BOO_SPAWN_T_BASKET)
        g_t_basket_model_file.release();

    b = (actor_id_value == BOO_SPAWN_TERESA);
    if (b != 0) {
        g_teresa_model_file.release();
        g_teresa_wait_animation_file.release();
    } else {
        g_boss_teresa_model_file.release();
        g_boss_teresa_wait_animation_file.release();
        if (m_variant == TRS_VARIANT_BIG_KEY) {
            unload_key_models(TRS_NUM_KEY_MODELS);
            g_boss_teresa_fire_animation_file.release();
            g_boss_teresa_fire_st_animation_file.release();
        }
    }
    unload_cap_model();
    return 1;
}

void daTrs_c::on_pending_destroy()
{ }

int daTrs_c::render()
{
    if (is_in_yoshi_mouth(this))
        return 1;

    {
        if (!m_boo_flags.visible)
            return 1;
        if (m_boo_flags.carrying) {
            m_carried_model.render(&m_carried_scale);
        }
        render_cap_model(0);
    }

    if (m_opacity < TRS_MIN_VISIBLE_OPACITY)
        return 1;

    {
        unsigned char st = m_variant;
        if (st >= TRS_VARIANT_BIG_GHOST_HUNT && st != TRS_VARIANT_BIG_KEY)
            m_anm_model.hide_material(0, TRS_BIG_BOO_HIDDEN_MATERIAL);
    }

    if (m_death_state != ENEMY_DEATH_INVINCIBLE_CHAR
        && (m_state == BOO_STATE_DYING || m_state == BOO_STATE_DYING || m_state == BOO_STATE_DYING
            || m_state == BOO_STATE_DYING)) {
        m_anm_model.dExtSimpleModel_c::render(&m_scale);
    } else {
        m_anm_model.render(&m_scale);
    }

    return 1;
}

int daTBasket_c::render()
{
    m_model.render(0);
    return 1;
}

int daTrs_c::behavior()
{
    FxVec3 pv;
    FxVec3 v1;
    FxVec3 v2;
    FxVec3 ve;
    int t;
    void* p;
    char* q;
    Vector316* prev;
    s32* unused_ptr;
    u8* bp;
    s32 y;
    s32 w;
    s32 z;
    s32 x;
    int d1;

    make_vanish_luigi_work_by_ptr(&md_cc_ac_pos_c);
    if (m_spawned_actor_id != 0) {
        m_found_actor = dActor_c::find_with_id(m_spawned_actor_id);
        q = (char*)m_found_actor;
        if (q != 0) {
            ((dActor_c*)q)->m_pos.x = m_pos.x;
            ((dActor_c*)q)->m_pos.y = m_pos.y;
            ((dActor_c*)q)->m_pos.z = m_pos.z;
        }
        m_found_actor = 0;
    }
    if (get_cap_state() == 0)
        return 1;

    t = update_kill_by_invincible_char(m_with_mesh_clsn, m_anm_model, 0);
    if (t != 0) {
        if (t == TRS_KILLED_BY_INVINCIBLE_CHAR) {
            poof_dust();
            if (m_death_mode != 0) {
                kill_and_track_in_death_table();
                play_bank3_sound_at(NCS_SE_SCT_CHO_DOWN, &m_cam_space_pos);
                if ((m_cap_id & TRS_CAP_ID_MASK) < TRS_NO_CAP) {
                    m_pos.x = m_home_pos.x;
                    m_pos.y = m_home_pos.y;
                    m_pos.z = m_home_pos.z;
                    m_area_id = m_area_idx;
                    m_prev_angle.x = m_home_angle_x;
                    m_prev_angle.y = m_home_angle_y;
                    m_prev_angle.z = m_home_angle_z;
                    {
                        s16(*ap)[3] = (s16(*)[3]) & this->m_prev_angle.x;
                        m_angle.x = (*ap)[0];
                        m_angle.y = (*ap)[1];
                        m_angle.z = (*ap)[2];
                    }
                    p = respawn_if_has_cap();
                    if (p != 0) {
                        ((daTrs_c*)p)->m_trs_flags &= ~TRS_FLAG_CARRYING;
                    }
                }
            } else {
                m_state = BOO_STATE_DEFEATED;
                m_sub_state = 0;
                this->md_cc_ac_pos_c.flags = this->md_cc_ac_pos_c.flags | DCC_DISABLED;
                this->m_trs_flags &= ~BOO_FLAG_VISIBLE;
            }
        }
        return 1;
    }

    m_area_id = -1;
    if (m_sound_count == 0) {
        if ((is_area_showing(m_area_idx) == 0) || (is_player_beyond_limit() != 0)) {
            if (m_boo_flags.defeated == 0) {
                prev = &m_prev_angle;
                m_pos.x = m_home_pos.x;
                m_pos.y = m_home_pos.y;
                m_pos.z = m_home_pos.z;
                m_prev_angle.x = m_home_angle_x;
                m_prev_angle.y = m_home_angle_y;
                m_prev_angle.z = m_home_angle_z;
                m_angle.x = prev->x;
                m_angle.y = prev->y;
                m_angle.z = prev->z;
                m_trs_flags |= BOO_FLAG_CAN_APPEAR;
                m_state = 0;
                m_horz_speed = 0;
                m_vert_accel = 0;
                m_speed.y = 0;
                m_sub_state = 0;
                m_area_id = m_area_idx;
            }
            return 1;
        }
    }
    refresh_cap_ownership();
    t = update_yoshi_eat(m_with_mesh_clsn);
    if (t != 0) {
        if (t == 1) {
            ve = m_cap_pos;
            if (get_cap_eaten_off_it(ve) != 0)
                return 1;
        }
        m_vert_accel = -FX32_CONST(2);
        update_carried_item_pos();
        if (m_eaten_by_yoshi != 0 && m_spit_out_timer == 0) {
            m_eaten_by_yoshi = 0;
            m_spit_out_timer = 0;
            m_vert_accel = 0;
            m_speed.y = 0;
        } else {
            if (is_in_yoshi_mouth(this)) {
                u8 st = m_talk_step;
                daPly_c* pl = m_eating_player;
                switch (st) {
                    case 0:
                        if (pl->show_message(*this, TRS_MSG_BEHAVIOR, 0, 0, TRS_SHOW_MESSAGE_LAST) != 0) {
                            bp = &this->m_talk_step;
                            *bp = (*bp) + 1;
                            play_bank3_sound_at(NCS_SE_SCT_TEL_MESSAGE, &m_cam_space_pos);
                        }
                        break;
                    case 1:
                        if (pl->get_talk_state() == PLAYER_TALK_NONE) {
                            pl->drop_actor();
                            bp = &this->m_talk_step;
                            *bp = (*bp) + 1;
                        }
                        break;
                }
            }
            update_model_and_shadow();
            md_cc_ac_pos_c.clear();
            return 1;
        }
    }
    m_talk_step = 0;

    {
        m_closest_player = closest_player();
        daPly_c* plr = m_closest_player;
        if (plr != 0) {
            s32* pp = &plr->m_pos.x;
            pv.x = pp[0];
            pv.y = pp[1];
            pv.z = pp[2];
            m_angle_to_player = vec3_horz_angle(&m_pos, &pv);
            m_dist_to_player = vec3_horz_dist(&m_pos, &pv);
        } else {
            this->m_angle_to_player = m_angle.y;
            m_dist_to_player = FX32_CONST(10000);
        }
    }
    m_prev_state = m_state;
    switch (m_variant) {
        case 0:
        case 1:
        case TRS_VARIANT_GHOST_HUNT:
            update_boo();
            break;
        case TRS_VARIANT_CHILD_SPAWNER:
            update_child_spawner();
            break;
        case TRS_VARIANT_STAR_GATED_PATH:
            update_star_gated_path_boo();
            break;
        case TRS_VARIANT_CAGE:
            update_cage_boo();
            break;
        case TRS_VARIANT_COIN:
        case TRS_VARIANT_RED_COIN:
            update_boo();
            break;
        case TRS_VARIANT_COURTYARD_TRIPLET:
            spawn_courtyard_boo_triplet();
            break;
        case TRS_VARIANT_BIG_GHOST_HUNT:
        case TRS_VARIANT_BIG_MERRY_GO_ROUND:
        case TRS_VARIANT_BIG_BALCONY:
            update_big_boo();
            break;
        case TRS_VARIANT_BIG_KEY:
            update_key_big_boo();
            break;
        case TRS_VARIANT_LEASHED:
            update_leashed_boo();
            break;
        case TRS_VARIANT_PLAIN_BOO:
            update_boo();
            break;
        case TRS_VARIANT_SCRIPTED_PATH:
            update_scripted_path_boo();
    }

    if (m_boo_flags.follow_heading != 0)
        m_angle.y = m_prev_angle.y;
    m_state_timer += 1;
    dec_if_above0_short(&m_chase_delay);
    if (m_prev_state != m_state)
        m_state_timer = 0;
    if (m_variant != TRS_VARIANT_CHILD_SPAWNER) {
        update_pos(&md_cc_ac_pos_c);
        update_carried_item_pos();
        if ((m_boo_flags.limit_z != 0) && (m_pos.z < -FX32_CONST(300)))
            m_pos.z = -FX32_CONST(300);
        dBgCh_Gnd rc1;
        y = m_pos.y;
        z = m_pos.z;
        w = y + FX32_CONST(50);
        x = m_pos.x;
        v1.x = x;
        v1.y = w;
        v1.z = z;
        rc1.set_obj_and_pos(v1, this);
        if (rc1.detect_clsn() != 0) {
            s32 ground = rc1.clsn_y + FX32_CONST(2);
            if (m_pos.y < ground)
                m_pos.y = ground;
        }
        if ((m_variant != TRS_VARIANT_STAR_GATED_PATH) && (m_variant != TRS_VARIANT_SCRIPTED_PATH)) {
            dBgCh_Gnd rc2;
            y = m_pos.y;
            z = m_pos.z;
            w = y + FX32_CONST(50);
            x = m_pos.x;
            v2.x = x;
            v2.y = w;
            v2.z = z;
            rc2.set_obj_and_pos(v2, this);
            d1 = (actor_id_value == BOO_SPAWN_TERESA);
            if (d1 != 0 && m_variant < TRS_VARIANT_LEASHED && m_boo_flags.ground_seen != 0) {
                if ((rc2.detect_clsn() == 0) || ((m_pos.y - rc2.clsn_y) > FX32_CONST(300))) {
                    m_pos = m_last_ground_pos;
                } else {
                    m_last_ground_pos = m_pos;
                }
            } else {
                if ((rc2.detect_clsn() != 0) && ((m_pos.y - rc2.clsn_y) < FX32_CONST(300))) {
                    m_trs_flags |= BOO_FLAG_GROUND_SEEN;
                    m_last_ground_pos = m_pos;
                }
            }
            update_wm_clsn(m_with_mesh_clsn, 0);
        }
    }
    if ((((m_state != BOO_STATE_DYING) && (m_state != BOO_STATE_DYING)) && (m_state != BOO_STATE_DYING))
        && (m_state != BOO_STATE_DYING))
        m_anm_model.advance();
    update_model_and_shadow();
    md_cc_ac_pos_c.clear();
    if (m_opacity == TRS_OPACITY_FULL) {
        md_cc_ac_pos_c.set_pos_relative_to_actor(m_clsn_off);
        md_cc_ac_pos_c.refresh_frame();
    }
    return 1;
}

int daTBasket_c::behavior()
{
    int onGround = 0;
    int secret_done = 1;

    if (m_mute_secret_sound == 0)
        secret_done = Audio::play_secret_sound(this, &m_sound_timer);

    if (m_with_mesh_clsn.just_hit_ground()) {
        int vert_speed = m_speed.y;
        m_speed.y = (-vert_speed) >> 1;
        landing_dust(false);
    } else if (m_with_mesh_clsn.is_on_ground()) {
        onGround = 1;
        if (secret_done != 0 || m_sound_timer > TRS_BEHAVIOR_SOUND_TIMER_FRAMES_LIMIT) {
            unsigned int id = md_cc_ac_c.other_owner;
            if (id != 0) {
                dActor_c* touched = dActor_c::find_with_id(id);
                if (touched != 0) {
                    if ((md_cc_ac_c.hit_flags & DCC_PLAYER) != 0)
                        ((daPly_c*)touched)->jump_into_boo_cage(m_pos);
                }
            }
        }
    }

    if (onGround == 0) {
        int z = m_pos.z;
        int y = m_pos.y;
        int x = m_pos.x;
        unsigned int pid = mParticleID;
        mParticleID = ParticleFx::EffectSystem::New(pid, PTCL_BOO_CAGE_FALL, x, y + FX32_CONST(100), z, 0, 0);
    }

    update_pos(0);
    update_wm_clsn(m_with_mesh_clsn, 0);
    update_basket_shadow();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

inline u32 daTrs_c::get_param1() const
{
    return create_param;
}

int daTrs_c::init_resources()
{
    int cond;
    int z_bias;
    dActor_c* spawned;
    daPly_c* pp;

    m_trs_flags = 0;
    m_spawned_actor_id = 0;
    cond = 0;
    if (actor_id_value == BOO_SPAWN_BOSS_TERESA)
        cond = 1;
    if (cond) {
        m_variant = (create_param & TRS_VARIANT_PARAM_MASK) + TRS_VARIANT_BIG_GHOST_HUNT;
        if (m_variant == TRS_VARIANT_BIG_KEY) {
            load_key_models(TRS_NUM_KEY_MODELS);
            dExtFrameCtrl_c::load_file(g_boss_teresa_fire_animation_file);
            dExtFrameCtrl_c::load_file(g_boss_teresa_fire_st_animation_file);
        } else if (m_variant == TRS_VARIANT_BIG_GHOST_HUNT) {
            m_found_actor = dActor_c::spawn(BOO_SPAWN_ICON_TERESA, create_param, m_pos, 0, m_area_idx, -1);
            if (m_found_actor != 0) {
                m_spawned_actor_id = m_found_actor->unique_id;
            }
            m_found_actor = 0;
        }
        dExtFrameCtrl_c::load_file(g_boss_teresa_wait_animation_file);
        m_anm_model.set_file(dExtSimpleModel_c::load_file(g_boss_teresa_model_file), 1, 1);
        m_anm_model.set_anim((BCAFile*)g_boss_teresa_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
        m_hit_points = TRS_MAX_HIT_POINTS;
        m_clsn_radius = 0xc8;
        m_clsn_height = 0x104;
        m_clsn_z_bias = -0x14000;
        z_bias = m_clsn_z_bias;
        m_clsn_off.x = 0;
        m_clsn_off.y = 0;
        m_clsn_off.z = z_bias;
        md_cc_ac_pos_c.init(
                this, m_clsn_off, m_clsn_radius << 0xc, m_clsn_height << 0xc, DCC_ENEMY, TRS_HIT_MASK
        );
        if (m_variant != TRS_VARIANT_BIG_KEY) {
            m_with_mesh_clsn.init(this, FX32_CONST(220), FX32_CONST(220), 0, 0);
        } else {
            m_with_mesh_clsn.init(this, FX32_CONST(200), FX32_CONST(180), 0, 0);
        }
    } else {
        m_variant = create_param & TRS_VARIANT_PARAM_MASK;
        dExtFrameCtrl_c::load_file(g_teresa_wait_animation_file);
        m_anm_model.set_file(dExtSimpleModel_c::load_file(g_teresa_model_file), 1, TRS_TERESA_POLYGON_ID);
        m_anm_model.set_anim((BCAFile*)g_teresa_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
        m_hit_points = 1;
        if (m_variant == TRS_VARIANT_CAGE) {
            m_clsn_z_bias = -0x24000;
            z_bias = m_clsn_z_bias;
            m_clsn_off.x = 0;
            m_clsn_off.y = 0;
            m_clsn_off.z = z_bias;
            m_clsn_radius = 0x43;
            m_clsn_height = 0x5a;
        } else {
            m_clsn_z_bias = -0x14000;
            z_bias = m_clsn_z_bias;
            m_clsn_off.x = 0;
            m_clsn_off.y = 0;
            m_clsn_off.z = z_bias;
            m_clsn_radius = 0x4a;
            m_clsn_height = 0x64;
        }
        md_cc_ac_pos_c.init(
                this, m_clsn_off, m_clsn_radius << 0xc, m_clsn_height << 0xc, DCC_ENEMY, TRS_HIT_MASK
        );
        if (g_current_sublevel == SUBLEVEL_TERESA_HOUSE && m_pos.x == FX32_CONST(3000)
            && m_area_id == TRS_TERESA_SPAWN_AREA) {
            m_boo_flags.limit_z = 1;
        }
        m_with_mesh_clsn.init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
    }

    m_carried_id = BOO_SPAWN_END_OF;
    if (m_variant == TRS_VARIANT_CAGE) {
        m_boo_flags.carrying = 1;
        m_carried_id = BOO_SPAWN_T_BASKET;
        dExtSimpleModel_c::load_file(g_t_basket_model_file);
    } else if (m_variant == 0 || m_variant == 1 || m_variant == TRS_VARIANT_GHOST_HUNT
               || m_variant == TRS_VARIANT_COIN
               || TRS_VARIANT_IN(m_variant, TRS_VARIANT_LEASHED, TRS_VARIANT_SCRIPTED_PATH)) {
        md_cc_ac_pos_c.vuln_flags |= DCC_YOSHI_TONGUE;
        m_boo_flags.carrying = 1;
        if (m_variant == TRS_VARIANT_COIN) {
            m_carried_id = BOO_SPAWN_COIN;
        } else if (TRS_VARIANT_IN(m_variant, TRS_VARIANT_RED_COIN, TRS_VARIANT_SCRIPTED_PATH)) {
            m_carried_id = BOO_SPAWN_RED_COIN;
        } else {
            m_carried_id = BOO_SPAWN_BLUE_COIN;
            load_blue_coin_model();
        }
    }

    m_cap_id = TRS_NO_CAP;
    m_cap_pos.x = 0;
    m_cap_pos.y = FX32_CONST(96);
    m_cap_pos.z = 0;
    cond = 0;
    if (actor_id_value == BOO_SPAWN_TERESA)
        cond = 1;
    if (cond && m_variant != TRS_VARIANT_LEASHED) {
        unsigned char cap_idx;
        m_had_bank1_cap = (create_param >> TRS_HAD_BANK1_CAP_PARAM_SHIFT) & TRS_HAD_BANK1_CAP_PARAM_MASK;
        cap_idx = (create_param >> TRS_CAP_IDX_PARAM_SHIFT) & TRS_CAP_IDX_PARAM_MASK;
        add_cap(cap_idx);
        if ((m_cap_id & TRS_CAP_TYPE_MASK) < TRS_NO_CAP) {
            create_param = get_param1() & TRS_PARAM1_PARAM_MASK;
        }
        if (destroy_if_cap_not_needed() == 0) {
            return 0;
        }
    }

    if (TRS_VARIANT_IN(m_variant, TRS_VARIANT_RED_COIN, TRS_VARIANT_SCRIPTED_PATH)) {
        if ((unsigned)count_stars() < TRS_MIN_STARS_FOR_RED_COIN) {
            mark_for_destruction();
            return 0;
        }
        if (m_variant == TRS_VARIANT_SCRIPTED_PATH && (unsigned)count_stars() >= TRS_STARS_REQUIRED) {
            mark_for_destruction();
            return 0;
        }
        if (is_star_collected_in_cur_level(1) != 0) {
            m_carried_id = BOO_SPAWN_COIN;
        }
    }

    if (m_shadow_model1.init_cylinder() == 0)
        return 0;
    if (m_shadow_model2.init_cylinder() == 0)
        return 0;

    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_home_angle_x = m_angle.x;
    m_home_angle_y = m_angle.y;
    m_home_angle_z = m_angle.z;
    m_state_timer = 0;
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    m_opacity = TRS_OPACITY_FULL;
    m_with_mesh_clsn.start_ignoring_vanish_surfaces();
    m_state = 0;
    m_yaw_snapshot = m_prev_angle.y;
    m_wobble_phase = 0;
    m_boo_flags.follow_heading = 1;
    m_big_boo_id = 0;
    m_spawner_id = 0;
    m_cached_actor_id = 0;
    m_talk_player = 0;
    m_child_deaths = 0;
    m_wobble_phase = 0;
    m_death_mode = s_death_mode_by_variant[m_variant];
    m_hurt_damage = s_hurt_damage_by_variant[m_variant];
    m_unused_death_word = 0;
    m_boo_flags.visible = 1;
    m_boo_defeat_count = 0;
    m_terminal_velocity = -FX32_CONST(60);
    m_area_idx = m_area_id;
    m_sound_count = 0;
    m_relocate_timer = 0;
    m_next_relocate_timer = 0;
    m_leash_dist = ((create_param >> TRS_LEASH_PARAM_SHIFT) & TRS_LEASH_PARAM_MASK) * TRS_LEASH_DIST_UNIT;
    m_unused_flag = 0;
    m_carried_scale.x = FX32_CONST(0.75);
    m_carried_scale.y = FX32_CONST(0.75);
    m_carried_scale.z = FX32_CONST(0.75);

    if (m_variant == TRS_VARIANT_CAGE) {
        if ((unsigned)count_stars() < TRS_STARS_REQUIRED) {
            mark_for_destruction();
            return 1;
        }

        if (g_current_entrance_id == 0) {
            spawned = dActor_c::spawn(m_carried_id, 0, m_pos, 0, m_area_idx, -1);
            if (spawned != 0) {
                ((daTBasket_c*)spawned)->m_mute_secret_sound = 1;
                mark_for_destruction();
                return 1;
            }
        }
        m_carried_model.set_file((BMDFile*)g_t_basket_model_file.file_ptr, 1, -1);
    } else if (m_variant == 0 || m_variant == 1 || m_variant == TRS_VARIANT_GHOST_HUNT
               || m_variant == TRS_VARIANT_COIN
               || TRS_VARIANT_IN(m_variant, TRS_VARIANT_LEASHED, TRS_VARIANT_SCRIPTED_PATH)) {
        unsigned short t = m_carried_id;
        if (t == BOO_SPAWN_BLUE_COIN) {
            m_carried_model.set_file((BMDFile*)g_coin_blue_poly32_model_file.file_ptr, 1, -1);
        } else if (t == BOO_SPAWN_RED_COIN) {
            m_carried_model.set_file((BMDFile*)g_coin_red_poly32_model_file.file_ptr, 1, -1);
        } else {
            m_carried_model.set_file((BMDFile*)g_coin_yellow_poly32_model_file.file_ptr, 1, -1);
        }
        if (m_variant == TRS_VARIANT_SCRIPTED_PATH) {
            m_area_id = -1;
            pp = closest_player();
            if (pp != 0 && pp->m_pos.z > -FX32_CONST(1300)) {
                m_boo_flags.can_appear = 1;
            }
        }
    } else {
        if ((unsigned)m_variant < TRS_VARIANT_BIG_GHOST_HUNT) {
            md_cc_ac_pos_c.flags |= DCC_DISABLED;
        }
        if (m_variant == TRS_VARIANT_STAR_GATED_PATH) {
            m_area_id = -1;
            pp = closest_player();
            if (pp != 0 && pp->m_pos.z > -FX32_CONST(1300)) {
                m_boo_flags.can_appear = 1;
            }
        } else if (m_variant == TRS_VARIANT_COURTYARD_TRIPLET) {
            m_boo_flags.carrying = 1;
            m_carried_id = BOO_SPAWN_COIN;
        } else if (m_variant == TRS_VARIANT_BIG_BALCONY) {
            m_area_id = -1;
        }
    }

    m_clsn_base.x = 0;
    m_clsn_base.y = 0;
    m_clsn_base.z = 0;
    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x, m_pos.y, m_pos.z);
    MTX_Concat43(this->m_anm_model.data.transforms, &g_scratch_mtx, &g_scratch_mtx);
    m_clsn_base.x = g_scratch_mtx.t.x;
    m_clsn_base.y = g_scratch_mtx.t.y;
    m_clsn_base.z = g_scratch_mtx.t.z;
    VEC_Subtract(&m_clsn_base, &m_pos, &m_clsn_base);
    m_talk_step = 0;
    m_target_angle_y = m_prev_angle.y;
    m_particle1 = 0;
    m_particle0 = m_particle1;
    return 1;
}

int daTBasket_c::init_resources()
{
    BMDFile* bmd = dExtSimpleModel_c::load_file(g_t_basket_model_file);
    if (m_model.set_file(bmd, 1, -1) == 0)
        return 0;
    if (m_shadow_model.init_cylinder() == 0)
        return 0;
    m_vert_accel = -FX32_CONST(4);
    m_terminal_velocity = -FX32_CONST(70);
    md_cc_ac_c.init(this, FX32_CONST(100), FX32_CONST(100), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
    m_with_mesh_clsn.init(this, FX32_CONST(100), FX32_CONST(100), 0, 0);
    m_with_mesh_clsn.set_lim_mov_flag();
    mParticleID = 0;
    m_sound_timer = 0;
    m_mute_secret_sound = 0;
    return 1;
}

int daTrsIcon_c::init_resources()
{
    mStarID = (create_param >> TRS_STAR_ID_PARAM_SHIFT) & TRS_STAR_ID_PARAM_MASK;
    m_track_star_id = -1;
    m_track_star_id = track_star(mStarID, TRS_STAR_MARKER_TYPE);
    return 1;
}

int daTrs_c::on_yoshi_try_eat()
{
    unsigned short v = actor_id_value;
    int r;
    if (v == BOO_SPAWN_TERESA)
        r = 1;
    else
        r = 0;
    if (r != 0)
        r = TRS_YOSHI_EAT_TERESA;
    else
        r = 0;
    return r;
}

daTrsIcon_c* da_trs_icon_c_class_init()
{
    return new daTrsIcon_c();
}

daTBasket_c* da_t_basket_c_class_init()
{
    return new daTBasket_c();
}

daTrs_c* da_trs_c_class_init_boss_teresa()
{
    return new daTrs_c();
}

daTrs_c* da_trs_c_class_init_teresa()
{
    return new daTrs_c();
}

ModelFileRef g_teresa_model_file(ASSET_TERESA_BMD);
ModelFileRef g_t_basket_model_file(ASSET_T_BASKET_BMD);
ModelFileRef g_boss_teresa_model_file(ASSET_BOSS_TERESA_BMD);
AnimationFileRef g_teresa_wait_animation_file(ASSET_TERESA_WAIT_BCA);
AnimationFileRef g_boss_teresa_wait_animation_file(ASSET_BOSS_TERESA_WAIT_BCA);
AnimationFileRef g_boss_teresa_fire_animation_file(ASSET_BOSS_TERESA_FIRE_BCA);
AnimationFileRef g_boss_teresa_fire_st_animation_file(ASSET_BOSS_TERESA_FIRE_ST_BCA);

extern char da_trs_c_typeinfo[];
TrsAngleTable s_boo_hit_rotations = {
    {
            0x179f, 0x1620, 0x14ac, 0x1346, 0x11eb, 0x109e, 0x0f5d, 0x0e28, 0x0d01, 0x0be6, 0x0ad7, 0x09d5,
            0x08df, 0x07f7, 0x071a, 0x064b, 0x0588, 0x04d1, 0x0427, 0x038a, 0x02f9, 0x0275, 0x01fd, 0x0192,
            0x0134, 0x00e2, 0x009d, 0x0064, 0x0038, 0x0019, 0x0004, 0x0000, 0x0000, 0x0000,
    },
    &da_trs_c_typeinfo,
};
