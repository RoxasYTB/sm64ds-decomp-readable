enum DaObjMarioCapCAssetId {
    ASSET_MARIO_CAP_ED_L_CAP_OFF_BCA = 0x0476,
    ASSET_MARIO_CAP_ED_L_CAP_OFF_WAIT_BCA = 0x0477,
    ASSET_MARIO_CAP_ED_M_CAP_OFF_BCA = 0x0478,
    ASSET_MARIO_CAP_ED_M_CAP_OFF_WAIT_BCA = 0x0479,
    ASSET_MARIO_CAP_ED_M_KISS_TO_POSE_BCA = 0x047a,
    ASSET_MARIO_CAP_ED_M_KISS_WAIT_BCA = 0x047b,
    ASSET_MARIO_CAP_ED_W_CAP_OFF_BCA = 0x047c,
    ASSET_MARIO_CAP_ED_W_CAP_OFF_WAIT_BCA = 0x047d,
    ASSET_MARIO_CAP_L_FIRST_CHANGE_BCA = 0x047e,
    ASSET_MARIO_CAP_M_FIRST_CHANGE_BCA = 0x047f,
    ASSET_MARIO_CAP_W_FIRST_CHANGE_BCA = 0x0480,
    ASSET_MARIO_CAP_PUTON_BCA = 0x8012,
    ASSET_MARIO_CAP_PUTON_TRUE_BCA = 0x8013
};

#include "game/game_common.h"
#include "game/game_mode.h"
#include "msl/msl_core.h"
#include "nitro/fx/fx_types.h"
#include "game/actors/item/cap.h"
#include "game/actor/spawn_params.h"
#include "game/game_decls.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/save/save_file.h"
#include "audio/sound_player.h"
#include "engine/collision/surface_attributes.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/math/approach.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"

#define CAP_COUNTDOWN_VS_FRAMES 210
#define CAP_COUNTDOWN_FRAMES 120
#define CAP_COUNTDOWN_TYPE18_FRAMES 300
#define CAP_COUNTDOWN_TYPE11_FRAMES 180
#define CAP_MODEL_INDEX_MASK 0xff

#define OBJ_MARIO_CAP_INIT_TIMED_WAIT_STATE_TIMER_FRAMES 200
#define OBJ_MARIO_CAP_INIT_TIMED_WAIT2_STATE_TIMER_FRAMES 200
#define OBJ_MARIO_CAP_INIT_TAKEN_STATE_TIMER_FRAMES 150

#define OBJ_MARIO_CAP_MODEL_INDEX_PARAM_SHIFT 8
#define OBJ_MARIO_CAP_MODEL_INDEX_PARAM_MASK 0xf
#define OBJ_MARIO_CAP_ICON_KIND_PARAM_SHIFT 0xc
#define OBJ_MARIO_CAP_ICON_KIND_PARAM_MASK 0xf
#define OBJ_MARIO_CAP_PARAM1_PARAM_MASK 0xfff

#define OBJ_MARIO_CAP_POS_SHIFT 3

#define OBJ_MARIO_CAP_SHADOW_ALPHA 15

#define MFLAG_OFF_SCREEN 0x8
#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

typedef int (daObjMarioCap_c::*mcap_state_pmf)();
struct McapStateRec {
    mcap_state_pmf enter;
    mcap_state_pmf exec;
};

struct CapStateSelf { };
typedef void (CapStateSelf::*cap_state_pmf)();
struct CapStateRec {
    cap_state_pmf enter;
    cap_state_pmf fn;
};

struct CapEnterSelf;
typedef int (CapEnterSelf::*cap_enter_pmf)();
struct CapEnterSelf { };

struct Flags3Eb {
    u8 bank : 1;
    u8 real : 1;
};

#define CAP_TIMER(cap) ((cap)->m_state_timer)

#define CAP_PARAM_TYPE_MASK 0xff
#define CAP_ICON_NONE 0xff

#define CAP_ICON_KIND_RESPAWNING_LARGE 2
#define CAP_ICON_KIND_SLIDING 3
#define CAP_ICON_KIND_RESTING 4
#define CAP_MAX_ICON_KIND_WIDE 2
#define CAP_SPAWN_COOLDOWN_FRAMES 3
#define CAP_SHADOW_LIFT_BASE_MODELS -10
#define CAP_BLINK_SLOW_MASK 4
#define CAP_BLINK_FAST_MASK 2
#define CAP_TILT_UPDATE_RATE 4
#define CAP_ONE_UP_LOGO_PARAM 8
#define TAKEN_STEP_PUT_ON 1
#define TAKEN_STEP_WAIT_ANIM 2

#define TYPE_WAIT 0
#define TYPE_TIMED_WAIT 1
#define TYPE_TOUCH_WAIT 2
#define TYPE_TIMED_WAIT2 3
#define TYPE_ANIM 10
#define TYPE_FALL 12
#define TYPE_DORMANT 13
#define TYPE_RESPAWNING_LARGE 14
#define TYPE_FIRST_CHANGE 15
#define TYPE_ENDING_A 20
#define TYPE_ENDING_B 21
#define TYPE_ENDING_C 22
#define TYPE_SLIDE_TIMED 5
#define TYPE_SLIDE_TIMED_LONG 11
#define TYPE_SLIDE_TOUCH_A 16
#define TYPE_SLIDE_TOUCH_B 17
#define TYPE_SLIDE_SPAWNED 18
#define CAP_TYPE_UNSET 0xff
#define CAP_NUM_MODELS 3

enum {
    kActorPlayer = 0xbf,
    ACTOR_MARIO_CAP = 0x10d,
    ACTOR1_UP_LOGO = 0x14b
};

enum {
    SFX1_UP = 0x6e
};

enum {
    CLSN_SIZE_SMALL = 0x1e000,
    CLSN_SIZE_LARGE = 0x32000,
    CLIP_FAR = 0x1000000
};

extern "C" {
extern int g_level_min_y;
extern u8 g_game_mode;

extern AnimationFileRef g_mario_cap_ed_w_cap_off_wait_animation_file, g_mario_cap_ed_l_cap_off_animation_file;
extern AnimationFileRef g_mario_cap_ed_l_cap_off_wait_animation_file, g_mario_cap_ed_m_kiss_to_pose_animation_file;
extern AnimationFileRef g_mario_cap_ed_w_cap_off_animation_file, g_mario_cap_ed_m_cap_off_animation_file;
extern AnimationFileRef g_mario_cap_puton_animation_file, g_mario_cap_puton_true_animation_file;
extern AnimationFileRef g_mario_cap_ed_m_cap_off_wait_animation_file, g_mario_cap_m_first_change_animation_file;
extern AnimationFileRef g_mario_cap_w_first_change_animation_file, g_mario_cap_ed_m_kiss_wait_animation_file;
extern AnimationFileRef g_mario_cap_l_first_change_animation_file;

extern McapStateRec s_mario_cap_touch_wait_state, s_mario_cap_fall_state;
extern McapStateRec s_mario_cap_timed_wait2_state, s_mario_cap_slide_state;
extern McapStateRec s_mario_cap_dormant_state, s_mario_cap_taken_state;
extern McapStateRec s_mario_cap_wait_state, s_mario_cap_anim_state;
extern McapStateRec s_mario_cap_timed_wait_state;

extern SharedFileRef* const s_mario_cap_first_change_animation_files[];
extern SharedFileRef* const s_mario_cap_model_files[];
extern SharedFileRef* const s_mario_cap_ending_cap_off_animation_files[];
extern SharedFileRef* const s_mario_cap_ending_cap_off_wait_animation_files[];
extern ModelFileRef g_mario_cap_model_file;
extern ModelFileRef g_luigi_cap_model_file;
extern ModelFileRef g_wario_cap_model_file;
}

static inline int IsVsMode(void)
{
    return g_game_mode == GAME_MODE_VS;
}

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
}

void player_regain_cap(void);

int slope_get_slide_loss_factor(int segment);

daObjMarioCap_c* da_obj_mario_cap_c_class_init(void)
{
    return new daObjMarioCap_c();
}

extern "C" SpawnInfo<daObjMarioCap_c> g_profile_obj_mario_cap = {
    da_obj_mario_cap_c_class_init, 0x010d, 0x0061, 0x00800002, 0x00032000, 0x00032000, 0x01000000, 0x01000000,
};

inline u32 daObjMarioCap_c::get_param1() const
{
    return create_param;
}

int daObjMarioCap_c::init_resources()
{
    int flag;
    unsigned char v;

    m_type = create_param & CAP_PARAM_TYPE_MASK;
    m_model_index
            = (create_param >> OBJ_MARIO_CAP_MODEL_INDEX_PARAM_SHIFT) & OBJ_MARIO_CAP_MODEL_INDEX_PARAM_MASK;
    m_icon_kind = (create_param >> OBJ_MARIO_CAP_ICON_KIND_PARAM_SHIFT) & OBJ_MARIO_CAP_ICON_KIND_PARAM_MASK;

    if (m_type == CAP_TYPE_UNSET)
        m_type = 0;

    if (m_model_index >= CAP_NUM_MODELS)
        return 0;

    if (m_type == TYPE_SLIDE_TOUCH_B || m_type == TYPE_RESPAWNING) {
        if (m_icon_kind > CAP_MAX_ICON_KIND_WIDE)
            m_icon_kind = 0;
    } else {
        if (m_icon_kind > 1)
            m_icon_kind = 0;
    }

    switch (m_type) {
        case TYPE_FIRST_CHANGE:
            dExtFrameCtrl_c::load_file(g_mario_cap_w_first_change_animation_file);
            dExtFrameCtrl_c::load_file(g_mario_cap_l_first_change_animation_file);
            dExtFrameCtrl_c::load_file(g_mario_cap_m_first_change_animation_file);
            break;
        case TYPE_ENDING_A:
        case TYPE_ENDING_B:
        case TYPE_ENDING_C:
            dExtFrameCtrl_c::load_file(g_mario_cap_ed_m_cap_off_animation_file);
            dExtFrameCtrl_c::load_file(g_mario_cap_ed_l_cap_off_animation_file);
            dExtFrameCtrl_c::load_file(g_mario_cap_ed_w_cap_off_animation_file);
            dExtFrameCtrl_c::load_file(g_mario_cap_ed_m_cap_off_wait_animation_file);
            dExtFrameCtrl_c::load_file(g_mario_cap_ed_l_cap_off_wait_animation_file);
            dExtFrameCtrl_c::load_file(g_mario_cap_ed_w_cap_off_wait_animation_file);
            dExtFrameCtrl_c::load_file(g_mario_cap_ed_m_kiss_wait_animation_file);
            dExtFrameCtrl_c::load_file(g_mario_cap_ed_m_kiss_to_pose_animation_file);
            break;
        case TYPE_SLIDE_TOUCH_A:
        case TYPE_SLIDE_TOUCH_B:
        case TYPE_SLIDE_SPAWNED:
        case TYPE_START_TAKEN:
        default:
            dExtFrameCtrl_c::load_file(g_mario_cap_puton_animation_file);
            dExtFrameCtrl_c::load_file(g_mario_cap_puton_true_animation_file);
            break;
    }

    SharedFileRef* model_file = s_mario_cap_model_files[m_model_index];
    if (m_anm_model.set_file(dExtSimpleModel_c::load_file(*model_file), 1, -1) == 0)
        return 0;

    m_shadow_model.init_cylinder();

    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;

    flag = 0;

    md_cc_ac_c.init(this, CLSN_SIZE_SMALL, CLSN_SIZE_SMALL, DCC_CHAR_MOVEMENT | DCC_PLAYER_INTERACT, 0);
    m_with_mesh_clsn.init(this, CLSN_SIZE_SMALL, FX32_CONST(22), 0, 0);

    m_home_pos = m_pos;

    m_vert_accel = -FX32_CONST(1.0);
    m_terminal_velocity = -FX32_CONST(30);

    switch (m_type) {
        default:
            break;
        case TYPE_WAIT:
            md_cc_ac_c.vuln_flags |= DCC_YOSHI_TONGUE;
            m_icon_kind = CAP_ICON_KIND_RESTING;
            enter_state(&s_mario_cap_wait_state);
            break;
        case TYPE_TIMED_WAIT:
            m_icon_kind = CAP_ICON_NONE;
            enter_state(&s_mario_cap_timed_wait_state);
            break;
        case TYPE_TOUCH_WAIT:
            md_cc_ac_c.vuln_flags |= DCC_YOSHI_TONGUE;
            m_icon_kind = CAP_ICON_KIND_RESTING;
            enter_state(&s_mario_cap_touch_wait_state);
            break;
        case TYPE_TIMED_WAIT2:
            m_icon_kind = CAP_ICON_NONE;
            enter_state(&s_mario_cap_timed_wait2_state);
            break;
        case TYPE_START_TAKEN:
            m_icon_kind = CAP_ICON_NONE;
            m_player = closest_player();
            enter_state(&s_mario_cap_taken_state);
            m_taken_step = 1;
            break;
        case TYPE_ENDING_A:
        case TYPE_ENDING_B:
        case TYPE_ENDING_C:

            update_matrix();
        case TYPE_ANIM:
        case TYPE_FIRST_CHANGE:
            m_icon_kind = CAP_ICON_NONE;
            enter_state(&s_mario_cap_anim_state);
            break;
        case TYPE_FALL:
            m_icon_kind = CAP_ICON_KIND_RESTING;
            enter_state(&s_mario_cap_fall_state);
            break;
        case TYPE_DORMANT:
            m_icon_kind = CAP_ICON_KIND_RESTING;
            enter_state(&s_mario_cap_dormant_state);
            break;
        case TYPE_RESPAWNING_LARGE:
            m_icon_kind = CAP_ICON_KIND_RESPAWNING_LARGE;
            md_cc_ac_c.radius = CLSN_SIZE_LARGE;
            md_cc_ac_c.height = CLSN_SIZE_LARGE;
            create_param = get_param1() - 0xa;
            m_type = TYPE_RESPAWNING;
            enter_state(&s_mario_cap_slide_state);
            break;
        case TYPE_SLIDE_TOUCH_B:
            md_cc_ac_c.radius = CLSN_SIZE_LARGE;
            md_cc_ac_c.height = CLSN_SIZE_LARGE;
            flag = 1;
            enter_state(&s_mario_cap_slide_state);
            break;
        case TYPE_VANISH_LUIGI_A:
        case TYPE_VANISH_LUIGI_B:
        case TYPE_METAL_WARIO_A:
        case TYPE_METAL_WARIO_B:
            m_icon_kind = CAP_ICON_NONE;
            md_cc_ac_c.radius = CLSN_SIZE_LARGE;
            md_cc_ac_c.height = CLSN_SIZE_LARGE;
            enter_state(&s_mario_cap_slide_state);
            break;
        case TYPE_SLIDE_TIMED:
        case TYPE_SLIDE_TIMED_LONG:
        case TYPE_SLIDE_SPAWNED:
            m_area_id = -1;
        case TYPE_SLIDE_TOUCH_A:
            m_icon_kind = CAP_ICON_KIND_SLIDING;
        case TYPE_RESPAWNING:
            md_cc_ac_c.radius = CLSN_SIZE_LARGE;
            md_cc_ac_c.height = CLSN_SIZE_LARGE;
            enter_state(&s_mario_cap_slide_state);
            break;
    }

    m_anm_model.speed = FX32_ONE;

    if (m_icon_kind != CAP_ICON_NONE) {
        if (flag != 0)
            v = 1;
        else
            v = 0;
        m_cap_icon.attach_to(this, m_model_index & CAP_MODEL_INDEX_MASK, m_icon_kind, v);
    }

    create_param = get_param1() & OBJ_MARIO_CAP_PARAM1_PARAM_MASK;
    return 1;
}

int daObjMarioCap_c::behavior()
{
    if (m_icon_kind != CAP_ICON_NONE) {
        if (((Flags3Eb*)&m_cap_icon.m_flags)->real == 0) {
            m_dormant = 1;
        } else if (m_dormant == 1) {
            m_scale.x = 0;
            m_scale.y = 0;
            m_scale.z = 0;
            m_dormant = 0;
            m_pop_scale = FX32_CONST(2.0);
            m_pop_in = 1;
            m_speed.y = FX32_CONST(15);
            small_poof_dust();
        }
    }

    if (m_dormant == 1) {
        return 1;
    }

    if (m_icon_kind != CAP_ICON_NONE && m_pop_in != 0) {
        approach_linear(m_pop_scale, FX32_ONE, FX32_CONST(0.125));
        approach_linear(m_scale.x, m_pop_scale, FX32_CONST(0.25));
        m_scale.z = m_scale.x;
        m_scale.y = m_scale.z;
        update_pos(&md_cc_ac_c);
        update_wm_clsn(m_with_mesh_clsn, 0);
        if (m_with_mesh_clsn.is_on_ground() != 0) {
            if (m_scale.x == FX32_ONE) {
                m_pop_in = 0;
            }
        }
    }

    {
        CapStateRec* q = (CapStateRec*)m_state_entry;
        if (q->fn != 0) {
            (((CapStateSelf*)this)->*(q->fn))();
        }
    }

    update_matrix();
    m_anm_model.advance();

    if (m_anm_model.file != 0) {
        m_anm_model.update_bones_only();
        m_anm_model.update_verts();
    }

    if (update_yoshi_eat(m_with_mesh_clsn) != 0) {
        return 1;
    }

    {
        int v = m_type;
        if (v != TYPE_RESPAWNING && v != TYPE_SLIDE_TOUCH_B && v != TYPE_VANISH_LUIGI_A
            && v != TYPE_METAL_WARIO_A && v != TYPE_FALL && v != TYPE_ANIM && v != TYPE_START_TAKEN
            && v != TYPE_FIRST_CHANGE && v != TYPE_ENDING_A && v != TYPE_ENDING_B && v != TYPE_ENDING_C
            && v != TYPE_DORMANT) {
            update_pos(&md_cc_ac_c);
            update_wm_clsn(m_with_mesh_clsn, 0);
        }
    }

    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daObjMarioCap_c::render()
{
    if (is_in_yoshi_mouth(this))
        return 1;
    if (m_dormant == 1 || m_scale.x < FX32_CONST(0.0625))
        return 1;

    int t = m_type;
    if (t == TYPE_RESPAWNING || t == TYPE_SLIDE_TOUCH_B || t == TYPE_SLIDE_TIMED || t == TYPE_SLIDE_SPAWNED
        || t == TYPE_SLIDE_TOUCH_A || t == TYPE_SLIDE_TIMED_LONG
        || (unsigned)(t - TYPE_VANISH_LUIGI_A) <= TYPE_METAL_WARIO_B - TYPE_VANISH_LUIGI_A) {
        if (!(m_blink_hidden & 1) || m_state_entry == (int)&s_mario_cap_taken_state) {
            m_anm_model.dExtSimpleModel_c::render(&m_scale);
        }
    } else {
        m_anm_model.dExtSimpleModel_c::render(&m_scale);
    }
    return 1;
}

void daObjMarioCap_c::on_pending_destroy()
{
    if (m_icon_kind == CAP_ICON_NONE)
        return;
    m_cap_icon.unlink();
}

int daObjMarioCap_c::cleanup_resources()
{
    int i = m_model_index;
    if (i >= CAP_NUM_MODELS)
        return 1;
    s_mario_cap_model_files[i]->release();
    switch (m_type) {
        case TYPE_FIRST_CHANGE:
            g_mario_cap_w_first_change_animation_file.release();
            g_mario_cap_l_first_change_animation_file.release();
            g_mario_cap_m_first_change_animation_file.release();
            break;
        case TYPE_ENDING_A:
        case TYPE_ENDING_B:
        case TYPE_ENDING_C:
            g_mario_cap_ed_m_cap_off_animation_file.release();
            g_mario_cap_ed_l_cap_off_animation_file.release();
            g_mario_cap_ed_w_cap_off_animation_file.release();
            g_mario_cap_ed_m_cap_off_wait_animation_file.release();
            g_mario_cap_ed_l_cap_off_wait_animation_file.release();
            g_mario_cap_ed_w_cap_off_wait_animation_file.release();
            g_mario_cap_ed_m_kiss_wait_animation_file.release();
            g_mario_cap_ed_m_kiss_to_pose_animation_file.release();
            break;
        default:
            g_mario_cap_puton_animation_file.release();
            g_mario_cap_puton_true_animation_file.release();
            break;
    }
    return 1;
}

s32 daObjMarioCap_c::on_yoshi_try_eat()
{
    if (m_type == TYPE_TOUCH_WAIT)
        return YOSHI_EAT_NONE;
    return YOSHI_EAT_SWALLOW;
}

void daObjMarioCap_c::on_turn_into_egg(daPly_c& player)
{
    if (player.set_no_control_state(PLAYER_NOCTRL_CHANGE_CAP, -1, 0) == 1) {
        player.set_new_hat_character(m_model_index & CAP_MODEL_INDEX_MASK, 1, 0);
        m_anm_model.set_anim(
                (BCAFile*)g_mario_cap_puton_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
        );
        m_anim_started = 1;
    }
    m_player = &player;
    enter_state(&s_mario_cap_taken_state);
}

void daObjMarioCap_c::update_matrix()
{
    FxVec3 probe;
    FxVec3 v;
    int m = m_type;
    if (m != TYPE_SLIDE_TIMED && m != TYPE_SLIDE_SPAWNED && m != TYPE_SLIDE_TOUCH_A
        && m != TYPE_SLIDE_TIMED_LONG && m != TYPE_VANISH_LUIGI_B && m != TYPE_METAL_WARIO_B
        && m != TYPE_ENDING_A && m != TYPE_ENDING_B && m != TYPE_ENDING_C) {
        m_angle.x = m_prev_angle.x;
        m_angle.y = m_prev_angle.y;
        m_angle.z = m_prev_angle.z;
    }

    if (m_carry_matrix != 0) {
        m_anm_model.mat4x3 = *m_carry_matrix;
        return;
    }

    if ((unsigned int)(m_type - TYPE_VANISH_LUIGI_A) <= TYPE_VANISH_LUIGI_B - TYPE_VANISH_LUIGI_A)
        m_anm_model.apply_opacity(0, 0);

    vec3_asr(&v, &m_pos, OBJ_MARIO_CAP_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    m_anm_model.mat4x3 = g_scratch_mtx;

    {
        McapStateRec* s = (McapStateRec*)m_state_entry;
        if (s == &s_mario_cap_taken_state)
            return;
        if (s == &s_mario_cap_anim_state)
            return;
        if (s == &s_mario_cap_dormant_state)
            return;
    }

    if (m_scale.x < FX32_CONST(0.3125))
        return;

    {
        int y = m_pos.y;
        int off;
        if (m_with_mesh_clsn.is_on_ground() == 0) {
            probe = m_pos;
            probe.y = probe.y + FX32_CONST(40);
            dBgCh_Gnd ray;
            ray.set_obj_and_pos(probe, 0);
            y = probe.y;
            if (ray.detect_clsn() != 0)
                y = ray.clsn_y;
        }

        off = 0;
        switch (m_model_index) {
            case 0:
            case 1:
                off = CAP_SHADOW_LIFT_BASE_MODELS;
                break;
        }
        matrix4_x3_from_rotation_y(&m_shadow_mat, m_angle.y);
        m_shadow_mat.t.x = m_pos.x >> 3;
        m_shadow_mat.t.y = (y + (off << 12)) >> 3;
        m_shadow_mat.t.z = m_pos.z >> 3;
        drop_shadow_rad_height(
                m_shadow_model, m_shadow_mat, FX32_CONST(80), FX32_CONST(50), OBJ_MARIO_CAP_SHADOW_ALPHA
        );
    }
}

int daObjMarioCap_c::enter_state(void* rec)
{
    m_state_entry = (int)rec;
    cap_enter_pmf* q = (cap_enter_pmf*)m_state_entry;
    if (*q == 0)
        return 0;
    return (((CapEnterSelf*)this)->**q)();
}

int daObjMarioCap_c::init_wait()
{
    return 1;
}

int daObjMarioCap_c::state_waiting()
{
    if (m_carry_matrix == 0 && !SaveImage::has_player_lost_cap()) {
        if (CAP_TIMER(this) == 0 && m_with_mesh_clsn.is_on_ground()) {
            if (dActor_c::spawn(
                        ACTOR_MARIO_CAP, create_param | TYPE_SLIDE_SPAWNED, m_pos, 0, m_area_id, -1
                )) {
                CAP_TIMER(this) = CAP_SPAWN_COOLDOWN_FRAMES;
            }
        }
        if (dec_if_above0_short(&CAP_TIMER(this)) == 1) {
            mark_for_destruction();
        }
        return 1;
    }
    if (m_carry_matrix == 0) {
        set_ranges(FX32_CONST(50), FX32_CONST(50), CLIP_FAR, CLIP_FAR);
    }
    check_touch();
    if (g_level_min_y > m_pos.y) {
        SaveImage::player_lose_cap();
        mark_for_destruction();
    }
    return 1;
}

int daObjMarioCap_c::init_timed_wait()
{
    m_state_timer = OBJ_MARIO_CAP_INIT_TIMED_WAIT_STATE_TIMER_FRAMES;
    return 1;
}

int daObjMarioCap_c::timed_wait()
{
    if (g_level_min_y > m_pos.y || m_with_mesh_clsn.is_on_ground() || !dec_if_above0_short(&m_state_timer)
        || (m_flags & MFLAG_OFF_SCREEN)) {
        mark_for_destruction();
        return 1;
    }
    return 1;
}

int daObjMarioCap_c::init_touch_wait()
{
    return 1;
}

int daObjMarioCap_c::touch_wait()
{
    if (m_carry_matrix == 0)
        check_touch();
    return 1;
}

int daObjMarioCap_c::init_timed_wait2()
{
    m_state_timer = OBJ_MARIO_CAP_INIT_TIMED_WAIT2_STATE_TIMER_FRAMES;
    return 1;
}

int daObjMarioCap_c::timed_wait2()
{
    if (g_level_min_y > m_pos.y || m_with_mesh_clsn.is_on_ground() || !dec_if_above0_short(&m_state_timer)
        || (m_flags & MFLAG_OFF_SCREEN)) {
        mark_for_destruction();
        return 1;
    }
    return 1;
}

int daObjMarioCap_c::init_fall()
{
    m_vert_accel = 0;
    return 1;
}

int daObjMarioCap_c::state_falling()
{
    if (m_vert_accel != 0) {
        update_pos(&md_cc_ac_c);
        update_wm_clsn(m_with_mesh_clsn, 0);
        md_cc_ac_c.vuln_flags |= DCC_YOSHI_TONGUE;
        if (m_with_mesh_clsn.is_on_ground()) {
            m_horz_speed = 0;
            check_touch();
            set_ranges(FX32_CONST(50), FX32_CONST(50), CLIP_FAR, CLIP_FAR);
        }
    }
    if (g_level_min_y > m_pos.y) {
        SaveImage::player_lose_cap();
        mark_for_destruction();
    }
    return 1;
}

int daObjMarioCap_c::init_slide()
{
    int state;

    state = m_type;
    if (state == TYPE_SLIDE_TIMED || state == TYPE_VANISH_LUIGI_B || state == TYPE_METAL_WARIO_B) {
        CAP_TIMER(this) = CAP_COUNTDOWN_VS_FRAMES;
        if (!IsVsMode())
            CAP_TIMER(this) = CAP_COUNTDOWN_FRAMES;
        m_start_timer = CAP_TIMER(this);
    }

    state = m_type;
    if (state == TYPE_SLIDE_SPAWNED) {
        CAP_TIMER(this) = CAP_COUNTDOWN_TYPE18_FRAMES;
        m_start_timer = CAP_TIMER(this);
    }

    state = m_type;
    if (state == TYPE_SLIDE_TIMED_LONG) {
        CAP_TIMER(this) = CAP_COUNTDOWN_TYPE11_FRAMES;
        m_start_timer = CAP_TIMER(this);
    }

    md_cc_ac_c.vuln_flags |= DCC_YOSHI_TONGUE;
    return 1;
}

int daObjMarioCap_c::state_slide()
{
    struct FxVec3 own_vel;
    struct FxVec3 slope_vel;
    struct FxVec3 out;
    int st;
    dBgPi* fr;
    int surface;
    int slope_push;
    int spd;
    short ang;
    short pitch;
    short roll;
    int b;
    int s;
    int co;

    st = m_type;
    if (st == TYPE_RESPAWNING || st == TYPE_SLIDE_TOUCH_B || st == TYPE_VANISH_LUIGI_A
        || st == TYPE_METAL_WARIO_A || st == TYPE_SLIDE_TOUCH_A) {
        check_touch();
        return 1;
    }
    if (dec_if_above0_short(&m_state_timer) == 0)
        return 1;
    if (CAP_TIMER(this) == 1) {
        b = ((m_flags & (MFLAG_YOSHI_MOUTH_A | MFLAG_YOSHI_MOUTH_B)) != 0);
        if (b == 0) {
            mark_for_destruction();
            return 1;
        }
    }
    if (m_with_mesh_clsn.is_on_ground() == 0) {
        m_saved_horz_speed = m_horz_speed;
        return 1;
    }
    check_touch();
    if (CAP_TIMER(this) < m_start_timer >> 1) {
        m_blink_hidden = (CAP_TIMER(this) & CAP_BLINK_SLOW_MASK) >> 2;
        if (CAP_TIMER(this) < m_start_timer >> 2)
            m_blink_hidden = (CAP_TIMER(this) & CAP_BLINK_FAST_MASK) >> 1;
    }
    if (m_type == TYPE_SLIDE_SPAWNED) {
        m_horz_speed = 0;
        return 1;
    }
    fr = m_with_mesh_clsn.get_floor_result();
    fr->surface.copy_normal_to(m_floor_normal);
    surface = fr->surface.clps.get_floor_class();
    m_slope_angle = CoreLib::atan2(m_floor_normal.x, m_floor_normal.z);
    slope_push = slope_get_slide_accel(surface);
    slope_get_slide_loss_factor(surface);
    spd = m_horz_speed;
    s = FX_SinIdx((u16)m_prev_angle.y >> 4);
    co = FX_CosIdx((u16)m_prev_angle.y >> 4);

    own_vel.x = FX_MUL(spd, s);
    own_vel.y = 0;
    own_vel.z = FX_MUL(spd, co);
    s = FX_SinIdx((u16)m_slope_angle >> 4);
    co = FX_CosIdx((u16)m_slope_angle >> 4);
    slope_vel.x = FX_MUL(slope_push, s);
    slope_vel.y = 0;
    slope_vel.z = FX_MUL(slope_push, co);
    vec3_mul_scalar_in_place(&slope_vel, vec3_horz_len(&m_floor_normal));
    vec3_add(&out, &own_vel, &slope_vel);
    ang = CoreLib::atan2(out.x, out.z);
    m_horz_speed = vec3_horz_len(&out);
    if (m_horz_speed > FX32_CONST(15))
        m_horz_speed = FX32_CONST(15);
    m_prev_angle.y = ang;
    m_speed.y
            = -(FX_Div(FX_MUL(m_floor_normal.x, m_speed.x) + FX_MUL(m_floor_normal.z, m_speed.z),
                       m_floor_normal.y)
                + FX32_CONST(8));
    pitch = get_pitch_along_heading(&m_floor_normal, m_angle.y);
    roll = get_pitch_along_heading(&m_floor_normal, m_angle.y - DEG(90));
    update_angle(m_angle.x, pitch, CAP_TILT_UPDATE_RATE, DEG(22.5));
    update_angle(m_angle.z, roll, CAP_TILT_UPDATE_RATE, DEG(22.5));
    return 1;
}

int daObjMarioCap_c::init_taken()
{
    m_speed.x = 0;
    m_speed.y = 0;
    m_speed.z = 0;
    m_vert_accel = 0;
    m_taken_step = 0;
    m_blink_hidden = 0;
    m_carry_matrix = 0;
    m_taken = 1;

    m_flags &= ~MFLAG_YOSHI_MOUTH_B;
    md_cc_ac_c.vuln_flags &= ~DCC_YOSHI_TONGUE;

    if (m_player == 0) {
        m_player = closest_player();
    }

    if (!IsVsMode()) {
        daPly_c* p = m_player;
        if (p->m_character == PLAYER_CHAR_YOSHI) {
            if (m_model_index == p->create_param) {
                struct FxVec3 v;
                Audio::play_bank3(SFX1_UP, m_cam_space_pos);
                give_lives(1);
                v.x = m_pos.x;
                v.y = m_pos.y;
                v.z = m_pos.z;
                v.y += FX32_CONST(100);
                dActor_c::spawn(ACTOR1_UP_LOGO, CAP_ONE_UP_LOGO_PARAM, v, 0, m_area_id, -1);
            }
        }
    }

    m_state_timer = OBJ_MARIO_CAP_INIT_TAKEN_STATE_TIMER_FRAMES;
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    return 1;
}

int daObjMarioCap_c::taken()
{
    if (dec_if_above0_short(&m_state_timer) == 0) {
        mark_for_destruction();
        return 1;
    }

    if (m_player == 0) {
        m_player = closest_player();
        return 1;
    }

    m_carry_matrix = 0;

    {
        s16* q = &m_player->m_angle.x;
        m_prev_angle.x = q[0];
        m_prev_angle.y = q[1];
        m_prev_angle.z = q[2];
    }
    m_angle.x = m_prev_angle.x;
    m_angle.y = m_prev_angle.y;
    m_angle.z = m_prev_angle.z;

    {
        s32* q = &m_player->m_pos.x;
        m_pos.x = q[0];
        m_pos.y = q[1];
        m_pos.z = q[2];
    }

    switch (m_taken_step) {
        case TAKEN_STEP_PUT_ON:
            if (m_player->set_no_control_state(PLAYER_NOCTRL_PUT_CAP_BACK_ON, -1, 0) == 1) {
                m_player->set_new_hat_character(m_model_index & CAP_MODEL_INDEX_MASK, 0, 0);
                player_regain_cap();
                m_anm_model.set_anim(
                        (BCAFile*)g_mario_cap_puton_true_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
                );
                m_taken_step = TAKEN_STEP_WAIT_ANIM;
            }
            break;
        case TAKEN_STEP_WAIT_ANIM:
            if (m_anm_model.finished() != 0) {
                mark_for_destruction();
            }
            break;
    }

    if (m_taken_step != 0) {
        return 1;
    }

    if (m_anim_started == 0) {
        if (m_player->is_in_no_control_kind(PLAYER_NOCTRL_CHANGE_CAP) == 1) {
            m_anm_model.set_anim(
                    (BCAFile*)g_mario_cap_puton_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
            );
            m_anim_started = 1;
        }
    }

    if (m_anim_started == 1) {
        if (m_anm_model.finished() != 0) {
            if (m_type == TYPE_RESPAWNING) {
                dActor_c::spawn(ACTOR_MARIO_CAP, create_param, m_home_pos, 0, m_area_id, -1);
            }
            mark_for_destruction();
        }
    }

    return 1;
}

int daObjMarioCap_c::init_anim()
{
    int state;

    m_blink_hidden = 0;
    m_anim_started = 0;

    state = m_type;
    if (state == TYPE_ANIM || state == TYPE_FIRST_CHANGE) {
        daPly_c* closest = closest_player();
        if (closest != 0) {
            s16* src = &closest->m_angle.x;
            m_prev_angle.x = src[0];
            m_prev_angle.y = src[1];
            m_prev_angle.z = src[2];
            m_angle.x = m_prev_angle.x;
            m_angle.y = m_prev_angle.y;
            m_angle.z = m_prev_angle.z;
            m_player = closest;
        }
    }

    switch (m_type) {
        case TYPE_ANIM:
            m_anm_model.set_anim(
                    (BCAFile*)g_mario_cap_puton_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
            );
            break;
        case TYPE_FIRST_CHANGE:
            m_anm_model.set_anim(
                    (BCAFile*)(s_mario_cap_first_change_animation_files[m_model_index]->file_ptr),
                    ANIM_PLAY_ONCE,
                    FX32_ONE,
                    0
            );
            break;
        case TYPE_ENDING_A:
            m_anm_model.set_anim(
                    (BCAFile*)(s_mario_cap_ending_cap_off_animation_files[m_model_index]->file_ptr),
                    ANIM_PLAY_ONCE,
                    FX32_ONE,
                    0
            );
            break;
        case TYPE_ENDING_B:
            m_anm_model.set_anim(
                    (BCAFile*)g_mario_cap_ed_m_kiss_wait_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
            );
            break;
        case TYPE_ENDING_C:
            m_anm_model.set_anim(
                    (BCAFile*)g_mario_cap_ed_m_kiss_to_pose_animation_file.file_ptr,
                    ANIM_PLAY_ONCE,
                    FX32_ONE,
                    0
            );
            break;
    }

    return 1;
}

int daObjMarioCap_c::state_animate()
{
    short* sp;
    int* ip;

    if (m_type == TYPE_ANIM || m_type == TYPE_FIRST_CHANGE) {
        if (m_player != 0) {
            sp = &m_player->m_angle.x;
            m_prev_angle.x = sp[0];
            m_prev_angle.y = sp[1];
            m_prev_angle.z = sp[2];
            m_angle.x = m_prev_angle.x;
            m_angle.y = m_prev_angle.y;
            m_angle.z = m_prev_angle.z;

            ip = &m_player->m_pos.x;
            m_pos.x = ip[0];
            m_pos.y = ip[1];
            m_pos.z = ip[2];
        }
    }

    if (m_anm_model.finished() != 0) {
        switch (m_type) {
            case TYPE_ANIM:
            case TYPE_FIRST_CHANGE:
            case TYPE_ENDING_C:
                mark_for_destruction();
                break;

            case TYPE_ENDING_B:
                break;

            case TYPE_ENDING_A:
                if (m_anim_started == 0) {
                    m_anm_model.set_anim(
                            (BCAFile*)(s_mario_cap_ending_cap_off_wait_animation_files[m_model_index]
                                               ->file_ptr),
                            ANIM_LOOP,
                            FX32_ONE,
                            0
                    );
                    m_anim_started = 1;
                }
                break;
        }
    }

    return 1;
}

int daObjMarioCap_c::init_dormant()
{
    m_blink_hidden = 0;
    return 1;
}

int daObjMarioCap_c::dormant()
{
    return 1;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == kActorPlayer;
}

void daObjMarioCap_c::check_touch()
{
    Vector316 v;
    FxVec3 normal;
    int state;

    if (m_with_mesh_clsn.is_on_wall() != 0) {
        dBgPi* wr = m_with_mesh_clsn.get_wall_result();
        wr->surface.copy_normal_to(normal);
        m_prev_angle.y = reflect_angle(normal.x, normal.z, m_prev_angle.y);
    }

    if (md_cc_ac_c.other_owner == 0)
        return;

    m_player = (daPly_c*)dActor_c::find_with_id(md_cc_ac_c.other_owner);
    if (m_player == 0)
        return;

    {
        if (!is_player_actor(m_player))
            return;
    }

    if ((md_cc_ac_c.hit_flags & DCC_YOSHI_TONGUE) != 0)
        return;
    if (m_player->is_collecting_cap() != 0)
        return;

    if (m_player->create_param == PLAYER_CHAR_YOSHI) {
        if (m_player->m_obj_in_mouth != 0)
            return;
    }

    state = m_type;
    if ((unsigned)(state - TYPE_VANISH_LUIGI_A) <= TYPE_VANISH_LUIGI_B - TYPE_VANISH_LUIGI_A) {
        m_player->init_vanish_luigi();
        mark_for_destruction();
        return;
    }
    if ((unsigned)(state - TYPE_METAL_WARIO_A) <= TYPE_METAL_WARIO_B - TYPE_METAL_WARIO_A) {
        m_player->init_metal_wario();
        mark_for_destruction();
        return;
    }

    if (m_carry_matrix != 0) {
        if (state != 0)
            return;
    }

    if (SaveImage::has_player_lost_cap() != 0) {
        enter_state(&s_mario_cap_taken_state);
        m_taken_step = 1;
        return;
    }

    if (m_player->set_no_control_state(PLAYER_NOCTRL_CHANGE_CAP, -1, 0) == 0)
        return;

    m_player->set_new_hat_character(m_model_index & CAP_MODEL_INDEX_MASK, 0, 0);

    {
        daPly_c* found = m_player;
        int a = *(u16*)&found->m_angle.x;
        int b = *(u16*)&found->m_angle.y;
        a = b ? a : a;
        v.x = a;
        v.y = b;
        v.z = *(u16*)&found->m_angle.z;
        m_prev_angle.x = v.x;
        m_prev_angle.y = v.y;
        m_prev_angle.z = *(s16*)&v.z;
        m_angle.x = m_prev_angle.x;
        m_angle.y = m_prev_angle.y;
        m_angle.z = m_prev_angle.z;
    }

    enter_state(&s_mario_cap_taken_state);
}

AnimationFileRef g_mario_cap_puton_animation_file(ASSET_MARIO_CAP_PUTON_BCA);
AnimationFileRef g_mario_cap_puton_true_animation_file(ASSET_MARIO_CAP_PUTON_TRUE_BCA);
AnimationFileRef g_mario_cap_w_first_change_animation_file(ASSET_MARIO_CAP_W_FIRST_CHANGE_BCA);
AnimationFileRef g_mario_cap_l_first_change_animation_file(ASSET_MARIO_CAP_L_FIRST_CHANGE_BCA);
AnimationFileRef g_mario_cap_m_first_change_animation_file(ASSET_MARIO_CAP_M_FIRST_CHANGE_BCA);
AnimationFileRef g_mario_cap_ed_m_cap_off_animation_file(ASSET_MARIO_CAP_ED_M_CAP_OFF_BCA);
AnimationFileRef g_mario_cap_ed_l_cap_off_animation_file(ASSET_MARIO_CAP_ED_L_CAP_OFF_BCA);
AnimationFileRef g_mario_cap_ed_w_cap_off_animation_file(ASSET_MARIO_CAP_ED_W_CAP_OFF_BCA);
AnimationFileRef g_mario_cap_ed_m_cap_off_wait_animation_file(ASSET_MARIO_CAP_ED_M_CAP_OFF_WAIT_BCA);
AnimationFileRef g_mario_cap_ed_l_cap_off_wait_animation_file(ASSET_MARIO_CAP_ED_L_CAP_OFF_WAIT_BCA);
AnimationFileRef g_mario_cap_ed_w_cap_off_wait_animation_file(ASSET_MARIO_CAP_ED_W_CAP_OFF_WAIT_BCA);
AnimationFileRef g_mario_cap_ed_m_kiss_wait_animation_file(ASSET_MARIO_CAP_ED_M_KISS_WAIT_BCA);
AnimationFileRef g_mario_cap_ed_m_kiss_to_pose_animation_file(ASSET_MARIO_CAP_ED_M_KISS_TO_POSE_BCA);

McapStateRec s_mario_cap_wait_state = { &daObjMarioCap_c::init_wait, &daObjMarioCap_c::state_waiting };
McapStateRec s_mario_cap_timed_wait_state
        = { &daObjMarioCap_c::init_timed_wait, &daObjMarioCap_c::timed_wait };
McapStateRec s_mario_cap_touch_wait_state
        = { &daObjMarioCap_c::init_touch_wait, &daObjMarioCap_c::touch_wait };
McapStateRec s_mario_cap_timed_wait2_state
        = { &daObjMarioCap_c::init_timed_wait2, &daObjMarioCap_c::timed_wait2 };
McapStateRec s_mario_cap_slide_state = { &daObjMarioCap_c::init_slide, &daObjMarioCap_c::state_slide };
McapStateRec s_mario_cap_taken_state = { &daObjMarioCap_c::init_taken, &daObjMarioCap_c::taken };
McapStateRec s_mario_cap_anim_state = { &daObjMarioCap_c::init_anim, &daObjMarioCap_c::state_animate };
McapStateRec s_mario_cap_fall_state = { &daObjMarioCap_c::init_fall, &daObjMarioCap_c::state_falling };
McapStateRec s_mario_cap_dormant_state = { &daObjMarioCap_c::init_dormant, &daObjMarioCap_c::dormant };

SharedFileRef* const s_mario_cap_first_change_animation_files[3] = {
    &g_mario_cap_m_first_change_animation_file,
    &g_mario_cap_l_first_change_animation_file,
    &g_mario_cap_w_first_change_animation_file,
};
SharedFileRef* const s_mario_cap_model_files[3] = {
    &g_mario_cap_model_file,
    &g_luigi_cap_model_file,
    &g_wario_cap_model_file,
};
SharedFileRef* const s_mario_cap_ending_cap_off_animation_files[3] = {
    &g_mario_cap_ed_m_cap_off_animation_file,
    &g_mario_cap_ed_l_cap_off_animation_file,
    &g_mario_cap_ed_w_cap_off_animation_file,
};
SharedFileRef* const s_mario_cap_ending_cap_off_wait_animation_files[3] = {
    &g_mario_cap_ed_m_cap_off_wait_animation_file,
    &g_mario_cap_ed_l_cap_off_wait_animation_file,
    &g_mario_cap_ed_w_cap_off_wait_animation_file,
};
