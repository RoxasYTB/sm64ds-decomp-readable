enum DaDossyCAssetId {
    ASSET_DOSSY_BMD = 0x02e9,
    ASSET_DOSSY_ARM_L_KCL = 0x02ea,
    ASSET_DOSSY_ARM_R_KCL = 0x02eb,
    ASSET_DOSSY_BODY_KCL = 0x02ec,
    ASSET_DOSSY_HEAD_KCL = 0x02ed,
    ASSET_DOSSY_HEAD_DOWN_BCA = 0x02ee,
    ASSET_DOSSY_HEAD_UP_BCA = 0x02ef,
    ASSET_DOSSY_LEG_L_KCL = 0x02f0,
    ASSET_DOSSY_LEG_R_KCL = 0x02f1,
    ASSET_DOSSY_NECK_KCL = 0x02f2,
    ASSET_DOSSY_SWIM_BCA = 0x02f3
};

#include "engine/collision/surface_params.h"
#include "game/game_common.h"
#include "game/actors/npc/dorrie.h"
#include "game/actors/npc/dorrie_cap.h"
#include "engine/collision/terrain_world.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "engine/math/vector3_s16.h"
#include "nitro/fx/fx_types.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define HEAD_DOWN_STEP_PUSH_DOWN 0
#define HEAD_DOWN_STEP_SPRING_BACK 1

#define HEAD_UP_STEP_RAISE 0
#define HEAD_UP_STEP_WAIT_RIDER 1

#define CLSN_STATE_NONE 0
#define CLSN_STATE_BODY 1
#define CLSN_STATE_HEAD 2

#define STATE_SWIM 0

#define MFLAG_OFF_SCREEN 0x8
#define MFLAG_YOSHI_MOUTH_A 0x20000

#define ACTOR_DOSSY_CAP 169
#define ACTOR_PLAYER 191
#define ACTOR_OBJ_MARIO_CAP 269

#define DOSSY_NUM_ANIMS 3
#define DOSSY_NUM_PLATFORMS 7
#define DOSSY_HEAD_PLATFORM 2
#define DOSSY_CAP_SPAWN_PARAM 0x1210
#define DOSSY_NECK_REACH 0x190
#define DOSSY_POS_SHIFT 3
#define DOSSY_CAP_FORWARD_REACH 0x96
#define DOSSY_CAP_LIFT 0x1e
#define DOSSY_HOME_FORWARD_REACH 0x82
#define DOSSY_TURN_DIVISOR 100
#define DOSSY_TURN_STEP 5
#define DOSSY_WAIT_FRAMES 150
#define DOSSY_RIDE_COOLDOWN 30

namespace CoreLib {
s16 atan2(s32, s32);
}

typedef enum {
    FALSE = 0,
    TRUE = 1
} BOOL;

extern ModelFileRef g_dossy_model_file;
extern AnimationFileRef g_dossy_head_down_animation_file;
extern AnimationFileRef g_dossy_head_up_animation_file;
extern AnimationFileRef g_dossy_swim_animation_file;
extern CollisionFileRef g_dossy_arm_l_collision_file;
extern CollisionFileRef g_dossy_arm_r_collision_file;
extern CollisionFileRef g_dossy_leg_l_collision_file;
extern CollisionFileRef g_dossy_leg_r_collision_file;
extern CollisionFileRef g_dossy_neck_collision_file;
extern CollisionFileRef g_dossy_body_collision_file;
extern CollisionFileRef g_dossy_head_collision_file;

extern "C" {
extern const u8 s_platform_bones[8] = {
    0, 3, 4, 1, 2, 6, 7, 0,
};
extern SharedFileRef* const s_dossy_anim_files[3] = {
    &g_dossy_head_down_animation_file,
    &g_dossy_head_up_animation_file,
    &g_dossy_swim_animation_file,
};
extern SharedFileRef* const s_dossy_collision_files[7] = {
    &g_dossy_body_collision_file,  &g_dossy_neck_collision_file,  &g_dossy_head_collision_file,
    &g_dossy_arm_l_collision_file, &g_dossy_arm_r_collision_file, &g_dossy_leg_l_collision_file,
    &g_dossy_leg_r_collision_file,
};
extern CLPSBlock* s_dorrie_platform_clps[7];
extern ModelFileRef g_wario_cap_model_file;

int* vec3_lsl_in_place(FxVec3* v, s32 sh);
extern int angle_delta(int a, int b);
}

typedef void (daDossy_c::*state_func)();
extern "C" state_func s_dossy_states[];

DorrieBackPlatform::DorrieBackPlatform()
{ }

daDossy_c* da_dossy_c_class_init(void)
{
    return new daDossy_c();
}

daDossyCap_c* da_dossy_cap_c_class_init(void)
{
    return new daDossyCap_c();
}

int daDossyCap_c::on_yoshi_try_eat()
{
    return YOSHI_EAT_SWALLOW;
}

#pragma long_calls on
void daDossy_c::body_stood_on_callback(dBgW* collider, dActor_c* owner, dActor_c* other)
{
    static_cast<daDossy_c*>(owner)->on_body_stood_on(other);
}
#pragma long_calls off

#pragma long_calls on
void daDossy_c::head_stood_on_callback(dBgW* collider, dActor_c* owner, dActor_c* other)
{
    static_cast<daDossy_c*>(owner)->on_head_stood_on(other);
}
#pragma long_calls off

void daDossy_c::on_body_stood_on(dActor_c* other)
{
    BOOL isPlayer = (other->actor_id_value == ACTOR_PLAYER) ? TRUE : FALSE;
    if (isPlayer) {
        m_clsn_state = CLSN_STATE_BODY;
        m_clsn_player = other;
    }
}

void daDossy_c::on_head_stood_on(dActor_c* other)
{
    BOOL isPlayer = (other->actor_id_value == ACTOR_PLAYER) ? TRUE : FALSE;
    if (isPlayer) {
        m_clsn_state = CLSN_STATE_HEAD;
        m_clsn_player = other;
    }
}

int daDossyCap_c::init_resources()
{
    m_model.set_file((BMDFile*)g_wario_cap_model_file.file_ptr, 1, -1);
    m_cap_icon.attach_to(this, 2, 2, 0);
    md_cc_ac_c.init(
            this, FX32_CONST(150), FX32_CONST(150), DCC_CHAR_MOVEMENT | DCC_COLLECTABLE, DCC_YOSHI_TONGUE
    );
    m_carrier = 0;
    return 1;
}

int daDossy_c::init_resources()
{
    int i;
    int j;
    BMDFile* f = dExtSimpleModel_c::load_file(g_dossy_model_file);
    m_anm_model.set_file(f, 1, -1);
    dExtSimpleModel_c::load_file(g_wario_cap_model_file);
    for (i = 0; i < DOSSY_NUM_ANIMS; i++)
        dExtFrameCtrl_c::load_file(*s_dossy_anim_files[i]);
    m_anm_model.set_anim((BCAFile*)g_dossy_swim_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    update_model_matrix();
    update_platform_matrices();

    for (j = 0; j < DOSSY_NUM_PLATFORMS; j++) {
        KCLFile* kcl = dBgW_Kc::load_file(*s_dossy_collision_files[j]);
        m_platforms[j].m_clsn.dBgW_KcMbg::set_file(
                kcl, m_platforms[j].m_clsn_next_mat, FX32_CONST(1.0), m_angle.y, *s_dorrie_platform_clps[j]
        );
        if ((unsigned)j <= DOSSY_HEAD_PLATFORM) {
            m_platforms[j].m_clsn.set_before_clsn_callback(&dBgW::update_pos_and_angs);
            if (j == DOSSY_HEAD_PLATFORM)
                m_platforms[j].m_clsn.set_stood_on_callback(daDossy_c::head_stood_on_callback);
            else
                m_platforms[j].m_clsn.set_stood_on_callback(daDossy_c::body_stood_on_callback);
        }
        m_platforms[j].m_clsn.enable_for(this);
    }

    m_spawn_pos = m_pos;
    m_pos.x += FX32_CONST(2000);
    m_with_mesh_clsn.init(this, FX32_CONST(480), FX32_CONST(160), 0, 0);
    m_cyl_clsn1.init(this, FX32_CONST(220), FX32_CONST(250), DCC_CHAR_MOVEMENT, DCC_GROUND_POUND);
    FxVec3 offset;
    offset.x = 0;
    offset.y = FX32_CONST(80);
    offset.z = FX32_CONST(336);
    m_cyl_clsn2.init(this, offset, FX32_CONST(96), FX32_CONST(432), DCC_CHAR_MOVEMENT, DCC_PLAYER);
    m_home_pos = m_pos;
    m_state_timer = 0;
    m_clsn_state = CLSN_STATE_NONE;
    m_clsn_player = 0;
    m_rider = 0;
    m_push_down_height = m_sink_height = 0;
    if ((param1 & 0xff) == 1)
        m_has_cap = 1;
    else
        m_has_cap = 0;
    m_cap = 0;
    if (m_has_cap != 0) {
        m_cap_pos.x = 0;
        m_cap_pos.y = 0;
        m_cap_pos.z = 0;
        update_platform_matrices();
        daDossyCap_c* cap
                = (daDossyCap_c*)dActor_c::spawn(ACTOR_DOSSY_CAP, 0, m_pos, &m_angle, m_area_id, -1);
        if (cap != 0) {
            m_cap = cap;
            cap->m_carrier = this;
        } else {
            m_has_cap = 0;
        }
    }
    return 1;
}

int daDossyCap_c::is_real_cap()
{
    u32 flags = this->m_cap_icon.m_flags << 30;
    return (flags >> 31) != 0;
}

int daDossyCap_c::behavior()
{
    daDossy_c* carrier = m_carrier;
    if (carrier == 0)
        return 1;
    int eaten = (m_flags & MFLAG_YOSHI_MOUTH_A) != 0;
    if (eaten != 0) {
        dActor_c* spit
                = dActor_c::spawn(ACTOR_OBJ_MARIO_CAP, DOSSY_CAP_SPAWN_PARAM, m_pos, &m_angle, m_area_id, -1);
        if (spit != 0) {
            spit->m_eating_player = m_eating_player;
            m_eating_player->m_obj_in_mouth = spit;
            spit->m_flags |= MFLAG_YOSHI_MOUTH_A;
            m_flags &= ~MFLAG_YOSHI_MOUTH_A;
            m_eating_player = 0;
            m_cap_icon.unlink();
            m_cap_icon.attach_to(this, 2, 0, 0);
        }
        return 1;
    }
    FxVec3* cap_pos = &carrier->m_cap_pos;
    m_pos = *cap_pos;
    m_angle.x = m_carrier->m_head_rot_x;
    m_angle.y = m_carrier->m_angle.y;
    unsigned int flags = m_cap_icon.m_flags;
    if ((flags << 30) >> 31) {
        this->update_model_matrix();
        if (this->release_cap_if_touched() != 0) {
            md_cc_ac_c.clear();
            return 1;
        }
        md_cc_ac_c.clear();
        md_cc_ac_c.refresh_frame();
    }
    return 1;
}

int daDossy_c::behavior()
{
    s16 off_center;
    int outer;
    int inner;
    int neck;
    int neck_reach;

    if (m_clsn_state != CLSN_STATE_NONE)
        approach_linear(m_sink_height, FX32_CONST(10), FX32_ONE);
    else
        approach_linear(m_sink_height, 0, FX32_ONE);

    (this->*s_dossy_states[m_state])();

    m_dist_to_center = vec3_horz_dist(&m_pos, &m_spawn_pos);
    m_ang_to_center = vec3_horz_angle(&m_pos, &m_spawn_pos);

    off_center = angle_delta(m_ang_to_center, m_angle.y);

    neck = FX_CosIdx((u16)off_center >> 4) * DOSSY_NECK_REACH;
    neck_reach = FX_MUL(neck, FX_SinIdx((u16)m_platforms[1].m_rot.x >> 4));
    if (off_center < DEG(90)) {
        inner = neck_reach + FX32_CONST(1528);
        outer = FX32_CONST(2428);
    } else {
        inner = FX32_CONST(1528);
        outer = neck_reach + FX32_CONST(2428);
    }

    if (m_dist_to_center >= outer) {
        m_pos.x = m_spawn_pos.x - FX_MUL(outer, FX_SinIdx((u16)m_ang_to_center >> 4));
        m_pos.z = m_spawn_pos.z - FX_MUL(outer, FX_CosIdx((u16)m_ang_to_center >> 4));
    } else if (m_dist_to_center <= inner) {
        m_pos.x = m_spawn_pos.x - FX_MUL(inner, FX_SinIdx((u16)m_ang_to_center >> 4));
        m_pos.z = m_spawn_pos.z - FX_MUL(inner, FX_CosIdx((u16)m_ang_to_center >> 4));
    }

    update_pos(0);
    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
    m_pos.y = m_spawn_pos.y - m_sink_height - m_push_down_height;
    m_anm_model.advance();
    update_model_matrix();
    update_platform_matrices();
    update_platform_clsn();
    m_clsn_state = CLSN_STATE_NONE;
    m_clsn_player = 0;
    return 1;
}

int daDossyCap_c::render()
{
    unsigned int flags = m_cap_icon.m_flags;
    if ((flags << 30) >> 31) {
        FxVec3 scale;
        scale.x = FX32_CONST(2.75);
        scale.y = FX32_CONST(2.75);
        scale.z = FX32_CONST(2.75);
        m_model.render(&scale);
    }
    return 1;
}

int daDossy_c::render()
{
    m_anm_model.render(0);
    return 1;
}

int daDossy_c::cleanup_resources()
{
    int i;
    g_wario_cap_model_file.release();
    for (i = 0; i < DOSSY_NUM_PLATFORMS; i++) {
        m_platforms[i].m_clsn.disable();
        s_dossy_collision_files[i]->release();
    }
    for (i = 0; i < DOSSY_NUM_ANIMS; i++)
        s_dossy_anim_files[i]->release();
    g_dossy_model_file.release();
    return 1;
}

void daDossy_c::update_model_matrix()
{
    matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = m_pos.y >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;
}

void daDossyCap_c::update_model_matrix()
{
    FxVec3 pos;
    vec3_asr(&pos, &this->m_pos, DOSSY_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, pos.x, pos.y, pos.z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, this->m_angle.y);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, this->m_angle.x);
    this->m_model.mat4x3 = g_scratch_mtx;
}

void daDossy_c::update_platform_matrices()
{
    ShortVec3 rot;
    FxVec3 v;
    Mat4x3 base;
    s32 i;

    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x, m_pos.y, m_pos.z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle.y);
    base = g_scratch_mtx;
    for (i = 0; i < DOSSY_NUM_PLATFORMS; i++) {
        ModelJoint* bone = &m_anm_model.data.bones[s_platform_bones[i]];
        {
            u16 tz = bone->rot_z;
            u16 ty = bone->rot_y;
            u16 tx = bone->rot_x;
            rot.x = tx;
            rot.y = ty;
            rot.z = tz;
        }
        m_platforms[i].m_rot = rot;
        if (i == DOSSY_HEAD_PLATFORM) {
            m_platforms[i].m_rot.x += m_platforms[1].m_rot.x;
            m_platforms[i].m_rot.y += m_platforms[1].m_rot.y;
            m_platforms[i].m_rot.z += m_platforms[1].m_rot.z;
        }
        v.x = 0;
        v.y = 0;
        v.z = 0;
        g_scratch_mtx = base;
        MTX_Concat43(&m_anm_model.data.transforms[s_platform_bones[i]], &g_scratch_mtx, &g_scratch_mtx);
        v.x = g_scratch_mtx.t.x;
        v.y = g_scratch_mtx.t.y;
        v.z = g_scratch_mtx.t.z;
        VEC_Subtract(&v, &m_pos, &v);
        vec3_lsl_in_place(&v, DOSSY_POS_SHIFT);
        VEC_Add(&v, &m_pos, &v);
        if (i == DOSSY_HEAD_PLATFORM) {
            s32 scaled;
            m_head_rot_x = m_platforms[2].m_rot.x;
            m_home_pos = v;
            scaled = FX_SinIdx((u16)m_head_rot_x >> 4) * DOSSY_CAP_FORWARD_REACH;
            m_cap_pos = m_home_pos;
            m_cap_pos.x += FX_MUL(scaled, FX_SinIdx((u16)m_angle.y >> 4));
            m_cap_pos.y += FX32_CONST(140) - FX_SinIdx((u16)m_head_rot_x >> 4) * DOSSY_CAP_LIFT;
            m_cap_pos.z += FX_MUL(scaled, FX_CosIdx((u16)m_angle.y >> 4));
            m_home_pos.x += FX_SinIdx((u16)m_angle.y >> 4) * DOSSY_HOME_FORWARD_REACH;
            m_home_pos.y += FX32_CONST(80);
            m_home_pos.z += FX_CosIdx((u16)m_angle.y >> 4) * DOSSY_HOME_FORWARD_REACH;
        }
        matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
        matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle.y + m_platforms[i].m_rot.y);
        matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_platforms[i].m_rot.x);
        matrix4_x3_apply_in_place_to_rotation_z(&g_scratch_mtx, m_platforms[i].m_rot.z);
        m_platforms[i].m_clsn_next_mat = g_scratch_mtx;
        m_platforms[i].m_clsn.transform(m_platforms[i].m_clsn_next_mat, m_angle.y);
    }
}

void daDossy_c::update_swim()
{
    int landed = 0;

    if (m_cyl_clsn2.other_owner != 0) {
        daPly_c* player = (daPly_c*)dActor_c::find_with_id(m_cyl_clsn2.other_owner);
        if (player != 0 && player->m_is_airborne == 0)
            landed = 1;
    }

    if (m_cyl_clsn1.other_owner != 0 || landed != 0) {
        m_state++;
        m_horz_speed = 0;
        m_ang_vel_y = 0;
        m_anm_model.set_anim(
                (BCAFile*)g_dossy_head_down_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
        );
        m_cyl_clsn1.clear();
        m_cyl_clsn2.clear();
        m_state_timer = 0;
        m_push_down_height = m_state_state = 0;
        play_bank3_sound_at(NCS_SE_SCT_DSY_VOICE, &m_cam_space_pos);
    } else {
        s16 target;
        int speed;
        dActor_c* player = m_clsn_player;
        if (player != 0) {
            target = player->m_angle.y;
            speed = FX32_CONST(7);
        } else {
            s16 a = CoreLib::atan2(FX32_CONST(2000), m_dist_to_center - FX32_CONST(2000.0));
            if ((s16)(m_angle.y - m_ang_to_center) < 0)
                a = -a;
            target = m_ang_to_center + a;
            speed = FX32_CONST(3.5);
        }
        approach_linear(m_horz_speed, speed, FX32_CONST(0.25));

        approach_linear(m_ang_vel_y, (s16)(target - m_angle.y) / DOSSY_TURN_DIVISOR, DOSSY_TURN_STEP);

        m_angle.y += m_ang_vel_y;
        m_prev_angle.y = m_angle.y;

        m_cyl_clsn1.clear();
        m_cyl_clsn2.clear();
        m_cyl_clsn1.refresh_frame();
        FxVec3 offset;
        offset.x = 0;
        offset.y = FX32_CONST(80);
        offset.z = FX32_CONST(336);
        m_cyl_clsn2.set_pos_relative_to_actor(offset);
        m_cyl_clsn2.refresh_frame();
    }
}

void daDossy_c::update_head_down()
{
    FxVec3 player_pos;

    if (m_state_state == HEAD_DOWN_STEP_PUSH_DOWN) {
        m_push_down_height += FX32_CONST(10);
        if (m_push_down_height >= FX32_CONST(100)) {
            m_push_down_height = FX32_CONST(100);
            m_state_state++;
        }
    } else if (m_state_state == HEAD_DOWN_STEP_SPRING_BACK) {
        m_push_down_height -= FX32_CONST(5);
        if (m_push_down_height <= 0) {
            m_push_down_height = 0;
            m_state_state++;
        }
    }

    if (m_anm_model.finished() == 0)
        return;

    m_state_timer++;
    dec_if_above0_short(&m_ride_cooldown);

    if (m_clsn_player != 0) {
        if (m_clsn_state == CLSN_STATE_HEAD && m_ride_cooldown == 0) {
            if (m_cap == 0 || m_cap->is_real_cap() == 0) {
                player_pos = m_clsn_player->m_pos;
                if (player_pos.y >= m_home_pos.y && vec3_horz_dist(&player_pos, &m_home_pos) < FX32_CONST(136)
                    && ((daPly_c*)m_clsn_player)->set_no_control_state(PLAYER_NOCTRL_WATCH_EVENT, -1, 0)
                            != 0) {
                    m_state++;
                    m_state_state = HEAD_UP_STEP_RAISE;
                    m_anm_model.set_anim(
                            (BCAFile*)g_dossy_head_up_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
                    );
                    m_rider = m_clsn_player;
                }
            }
        }
        if (vec3_horz_dist(&m_pos, &m_clsn_player->m_pos) < FX32_CONST(500))
            m_state_timer = 0;
    } else {
        if (m_state_timer > DOSSY_WAIT_FRAMES) {
            m_state++;
            m_state_state = HEAD_UP_STEP_RAISE;
            m_anm_model.set_anim(
                    (BCAFile*)g_dossy_head_up_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
            );
        }
        m_state_timer++;
    }
}

void daDossy_c::update_head_up()
{
    switch (m_state_state) {
        case HEAD_UP_STEP_RAISE:
            if (m_anm_model.finished() == 0)
                return;
            m_state_state = HEAD_UP_STEP_WAIT_RIDER;
            m_anm_model.set_anim((BCAFile*)g_dossy_swim_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
            if (m_rider == 0)
                return;
            ((daPly_c*)m_rider)->end_watch_event(5);
            return;
        case HEAD_UP_STEP_WAIT_RIDER:
            if (m_rider != 0) {
                if (((daPly_c*)m_rider)->is_in_no_control_kind(PLAYER_NOCTRL_WATCH_EVENT) != 0)
                    return;
            }
            m_state = STATE_SWIM;
            m_state_state = 0;
            m_rider = 0;
            return;
    }
}

static inline int is_off_screen(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_OFF_SCREEN) != 0;
}

int daDossy_c::update_platform_clsn()
{
    int i;

    if (is_off_screen(this)) {
        for (i = 0; i < DOSSY_NUM_PLATFORMS; i++) {
            if (m_platforms[i].m_clsn.is_enabled())
                m_platforms[i].m_clsn.disable();
        }
        return 1;
    }
    for (i = 0; i < DOSSY_NUM_PLATFORMS; i++) {
        if (!m_platforms[i].m_clsn.is_enabled())
            m_platforms[i].m_clsn.enable_for(this);
    }
    return 0;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

int daDossyCap_c::release_cap_if_touched()
{
    daPly_c* player;
    u32 id;

    id = this->md_cc_ac_c.other_owner;
    if (id != 0 && (this->md_cc_ac_c.hit_flags & DCC_PLAYER)) {
        player = (daPly_c*)dActor_c::find_with_id(id);
        if (player != 0) {
            if (is_player_actor(player) && player->m_is_airborne == 0
                && player->is_in_no_control_kind(PLAYER_NOCTRL_WATCH_EVENT) == 0) {
                FxVec3* player_pos = &player->m_pos;
                FxVec3 pos = *player_pos;
                int idx = (u16)player->m_angle.y >> 4;
                int speed = player->m_horz_speed;

                pos.y += FX32_CONST(80);
                pos.x += FX_MUL(speed, FX_SinIdx(idx));
                pos.z += FX_MUL(speed, FX_CosIdx(idx));
                if (dActor_c::spawn(
                            ACTOR_OBJ_MARIO_CAP,
                            DOSSY_CAP_SPAWN_PARAM,
                            pos,
                            &this->m_angle,
                            this->m_area_id,
                            -1
                    )
                    != 0) {
                    this->m_cap_icon.unlink();
                    this->m_cap_icon.attach_to(this, 2, 0, 0);
                    this->m_carrier->m_ride_cooldown = DOSSY_RIDE_COOLDOWN;
                }
                return 1;
            }
        }
    }
    return 0;
}

DorrieBackPlatform::~DorrieBackPlatform()
{ }

ModelFileRef g_dossy_model_file(ASSET_DOSSY_BMD);
AnimationFileRef g_dossy_head_down_animation_file(ASSET_DOSSY_HEAD_DOWN_BCA);
AnimationFileRef g_dossy_head_up_animation_file(ASSET_DOSSY_HEAD_UP_BCA);
AnimationFileRef g_dossy_swim_animation_file(ASSET_DOSSY_SWIM_BCA);
CollisionFileRef g_dossy_arm_l_collision_file(ASSET_DOSSY_ARM_L_KCL);
CollisionFileRef g_dossy_arm_r_collision_file(ASSET_DOSSY_ARM_R_KCL);
CollisionFileRef g_dossy_leg_l_collision_file(ASSET_DOSSY_LEG_L_KCL);
CollisionFileRef g_dossy_leg_r_collision_file(ASSET_DOSSY_LEG_R_KCL);
CollisionFileRef g_dossy_neck_collision_file(ASSET_DOSSY_NECK_KCL);
CollisionFileRef g_dossy_body_collision_file(ASSET_DOSSY_BODY_KCL);
CollisionFileRef g_dossy_head_collision_file(ASSET_DOSSY_HEAD_KCL);

extern "C" state_func s_dossy_states[3] = {
    &daDossy_c::update_swim,
    &daDossy_c::update_head_down,
    &daDossy_c::update_head_up,
};

CLPSBlock s_dorrie_platform_clps_blocks[7] = {
    {
            CLPS_TAG,
            CLPS_ENTRY_STRIDE,
            0x0001,
            { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH }, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY },
    },
    {
            CLPS_TAG,
            CLPS_ENTRY_STRIDE,
            0x0001,
            { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH }, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY },
    },
    {
            CLPS_TAG,
            CLPS_ENTRY_STRIDE,
            0x0001,
            { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH }, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY },
    },
    {
            CLPS_TAG,
            CLPS_ENTRY_STRIDE,
            0x0001,
            { { CLPS_W0(0, 1, 0, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH }, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY },
    },
    {
            CLPS_TAG,
            CLPS_ENTRY_STRIDE,
            0x0001,
            { { CLPS_W0(0, 1, 0, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH }, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY },
    },
    {
            CLPS_TAG,
            CLPS_ENTRY_STRIDE,
            0x0001,
            { { CLPS_W0(0, 1, 0, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH }, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY },
    },
    { CLPS_TAG,
      CLPS_ENTRY_STRIDE,
      0x0001,
      { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH }, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY } }
};

CLPSBlock* s_dorrie_platform_clps[7] = {
    &s_dorrie_platform_clps_blocks[5], &s_dorrie_platform_clps_blocks[4], &s_dorrie_platform_clps_blocks[3],
    &s_dorrie_platform_clps_blocks[2], &s_dorrie_platform_clps_blocks[1], &s_dorrie_platform_clps_blocks[0],
    &s_dorrie_platform_clps_blocks[6],
};
