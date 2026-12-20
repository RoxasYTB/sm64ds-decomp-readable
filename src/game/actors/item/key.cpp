enum DaObjKeyCAssetId {
    ASSET_KOOPA_KEY_BMD = 0x044d,
    ASSET_KOOPA_KEY_GET_BCA = 0x044e,
    ASSET_KOOPA_KEY_GET_DEMO_BCA = 0x044f,
    ASSET_KOOPA_KEY_OPEN_BCA = 0x0450,
    ASSET_KOOPA_KEY_W_GET_BCA = 0x0451,
    ASSET_LUIGI_KEY_BMD = 0x049c,
    ASSET_MARIO_KEY_BMD = 0x049d,
    ASSET_WARIO_KEY_BMD = 0x049e
};

#include "base_types.h"
#include "game/game_common.h"
#include "game/game_decls.h"
#include "game/actors/item/key.h"
#include "game/player/player_actor.h"
#include "game/camera/camera.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "menu/message/message_screen.h"
#include "msl/msl_core.h"
#include "engine/math/approach.h"
#include "engine/particle/particle_engine.h"
#include "nitro/fx/fx_types.h"
#include "engine/save/save_section.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"

#define OBJ_KEY_STATE_FLY_TO_CENTER_STATE_TIMER_FRAMES_LIMIT 70
#define OBJ_KEY_STATE_STAR_JUMP_STATE_TIMER_FRAMES_LIMIT 30

#define OBJ_KEY_KIND_PARAM_MASK 7

#define OBJ_KEY_NUM_KINDS 8
#define OBJ_KEY_NUM_COLLECT_ANIMS 4
#define OBJ_KEY_BGM_DUCK_DIVISOR 15
#define OBJ_KEY_FLY_FRAMES 80
#define OBJ_KEY_TRAIL_OFFSET_SHIFT 3
#define OBJ_KEY_TRAIL_LIFT 13
#define OBJ_KEY_SAVE_FLAG_BIT_BASE 2
#pragma defer_codegen off

#define FLY_STEP_TAKE_CAMERA 0
#define FLY_STEP_FLY 1
#define FLY_STEP_BOUNCE 2
#define FLY_STEP_WAIT_TOUCH 3

#define JUMP_STEP_TAKE_CAMERA 0
#define JUMP_STEP_JUMP 1
#define JUMP_STEP_LAND 2
#define JUMP_STEP_RETURN_CAMERA 3
#define JUMP_STEP_WAIT_TOUCH 4
#define JUMP_STEP_COLLECTED 5

#define DROP_STEP_TAKE_CAMERA 0
#define DROP_STEP_FALL 1
#define DROP_STEP_WAIT_TOUCH 2

namespace Event {
void set_bit(unsigned int bit);
int clear_bit(unsigned int bit);
}

namespace Audio {
void load_and_set_music_layer3(unsigned int music_id);
}

enum {
    ACTOR_OBJ_KEY = 0x11a,
    KEY_KIND_POWER_STAR = 7,
    KEY_ANIM_CARRY = 3,
    KEY_EVENT = 0x1d,
    KEY_FLAG_CAMERA_TAKEOVER = 0x4000000,
    KEY_FLAG_HIDDEN = 0x40000,
    KEY_HIT_PLAYER = 0x400000,
    KEY_HITBOX_OFF = 1,
    FX_FALL = 0x81,
    FX_BURST_A = 0x82,
    FX_BURST_B = 0x83,
    SND_LAND = 0x36,
    SND_APPEAR = 0x57,
    KEY_MUSIC = 0x17,
    KEY_LOOK_Y = 0x64000,
    KEY_SPARK_Y = 0x1c000,
    KEY_BONE_Y = 0x48000,
    SPIN_FAST = 0x400,
    SPIN_STEP = 0x100,
    KEY_SCALE_STAR = 0x2000,
    KEY_SCALE_KEY = 0x3000,
    KEY_GRAVITY = -0x2000,
    KEY_TERMINAL_SPEED_Y = -0x32000,
    KEY_POP_SPEED_Y = 0x23000,
    KEY_STAR_COLLISION_RADIUS = 0xa0000,
    KEY_COLLISION_RADIUS = 0x48000,
    KEY_STAR_HITBOX_HEIGHT = 0xfa000,
    KEY_HITBOX_HEIGHT = 0x64000,
    KEY_HITBOX_RADIUS = 0x50000,
    KEY_HITBOX_FLAGS = 0x800003,
    KEY_HITBOX_VULNERABLE = 0x8000,
    KEY_SHADOW_RADIUS = 0x96000,
    KEY_SHADOW_DEPTH = 0x3e8000,
    KEY_SHADOW_OPACITY = 15,
    KEY_BONE_Y_FACTOR = 35,
    KEY_ANIM_FLAGS = 0x40000000,
    KEY_ANIM_SPEED = 0x1000,
    KEY_JUMP_FRAMES = 30,
    KEY_JUMP_HEIGHT = 0x190000,
    KEY_JUMP_TARGET_Y = 0x64000,
    KEY_CAMERA_Y = 0x78000,
    KEY_LAND_Y = 0xa000,
    SND_FLY = 0x73,
    SND_BOUNCE = 0x74,
    KEY_FLY_SPEED_Y = 0x50000,
    KEY_BOUNCE_SPEED_Y = 0x41000,
    KEY_HOVER_Y = 0xc8000,
    KEY_CAMERA_STEP = 0x28000,
    FX_TRAIL_A = 0xb4,
    FX_TRAIL_B = 0xb5,
    FX_TRAIL_C = 0xb6
};

typedef void (daObjKey_c::*state_func)();

struct ObjKeyStateTable {
    state_func slots[8];

    u8 tail_fill[0x14];

    ObjKeyStateTable()
    {
        slots[0] = &daObjKey_c::state_drop;
        slots[1] = &daObjKey_c::state_drop;
        slots[2] = &daObjKey_c::state_drop;
        slots[3] = &daObjKey_c::state_star_jump;
        slots[4] = &daObjKey_c::state_drop;
        slots[5] = &daObjKey_c::state_drop;
        slots[6] = &daObjKey_c::state_drop;
        slots[7] = &daObjKey_c::state_fly_to_center;
    }
};

extern ObjKeyStateTable s_key_states;

extern "C" {
extern dCamera_c* g_camera;
extern u32 g_next_actor_update_mask;
extern ModelFileRef* const s_key_model_files[];
extern AnimationFileRef g_power_star_wait_animation_file;
extern AnimationFileRef g_koopa_key_get_animation_file;
extern AnimationFileRef g_koopa_key_get_demo_animation_file;
extern AnimationFileRef g_koopa_key_open_animation_file;
extern AnimationFileRef g_koopa_key_w_get_animation_file;
extern ModelFileRef g_koopa_key_model_file;
extern ModelFileRef g_luigi_key_model_file;
extern ModelFileRef g_mario_key_model_file;
extern ModelFileRef g_wario_key_model_file;
extern FxVec3 s_key_star_collider_offset;
extern VecFx32 s_key_collider_offset;
extern ModelFileRef g_power_star_model_file;
extern int g_stage_resources_ready;
extern AnimationFileRef* const s_key_animation_files[];

extern int g_mirror_luigi_request;
}
extern void play_bank3_sound_at_position(unsigned int id, const FxVec3* pos);
extern void load_key_models(int idx);

daObjKey_c::~daObjKey_c()
{ }

void daObjKey_c::aim_arc_to(FxVec3* target, int height)
{
    int dy = target->y - m_pos.y;
    if (dy < 0)
        dy = -dy;
    {
        int s0 = CoreLib::sqrt(height);
        int s1 = CoreLib::sqrt(height + dy);
        int s2 = CoreLib::sqrt(height);
        dy = (s0 * KEY_JUMP_FRAMES) / (s1 + s2);
    }
    {
        int left = -(height << 1);
        int den = dy * dy;
        height = KEY_JUMP_FRAMES - dy;
        m_vert_accel = left / den;
    }
    if (target->y >= m_pos.y) {
        int a = m_vert_accel;
        if (a < 0)
            a = -a;
        m_speed.y = height * a;
    } else {
        int a = m_vert_accel;
        if (a < 0)
            a = -a;
        m_speed.y = (dy + 1) * a;
    }
    m_terminal_velocity = KEY_TERMINAL_SPEED_Y;
    m_horz_speed = vec3_horz_dist(&m_pos, target) / KEY_JUMP_FRAMES;
    m_prev_angle.y = vec3_horz_angle(&m_pos, target);
}

void unload_key_models(int kind)
{
    if (kind >= OBJ_KEY_NUM_KINDS)
        return;
    g_key_model_files[kind]->release();
    if (s_key_model_files[kind] == 0)
        return;
    s_key_model_files[kind]->release();
}

void load_key_models(int kind)
{
    ModelFileRef* extra;
    if (kind >= OBJ_KEY_NUM_KINDS)
        return;
    dExtSimpleModel_c::load_file(*g_key_model_files[kind]);
    extra = s_key_model_files[kind];
    if (extra == 0)
        return;
    dExtSimpleModel_c::load_file(*extra);
}

void daObjKey_c::set_collect_anim(int anim)
{
    if (anim == 0 || anim >= OBJ_KEY_NUM_COLLECT_ANIMS + 1) {
        m_anim_id = 0;
        return;
    }
    m_anim_id = anim;
    m_anm_model.set_anim((BCAFile*)(s_key_animation_files[anim]->file_ptr), KEY_ANIM_FLAGS, KEY_ANIM_SPEED, 0);
}

void daObjKey_c::state_fly_to_center()
{
    FxVec3 v;
    FxVec3 center1;
    FxVec3 center2;
    dCamera_c* cam = g_camera;

    switch (m_step) {
        case FLY_STEP_TAKE_CAMERA: {
            FxVec3* lookAt;
            FxVec3* pos;
            FxVec3* cam_look_at;
            m_flags |= KEY_FLAG_CAMERA_TAKEOVER;
            g_next_actor_update_mask |= KEY_FLAG_CAMERA_TAKEOVER;
            lookAt = &cam->lookAt;
            cam_look_at = &m_cam_look_at;
            m_cam_look_at.x = lookAt->x;
            m_cam_look_at.y = lookAt->y;
            m_cam_look_at.z = lookAt->z;
            pos = &cam->pos;
            m_saved_cam_look_at.x = cam_look_at->x;
            m_saved_cam_look_at.y = cam_look_at->y;
            m_saved_cam_look_at.z = cam_look_at->z;
            m_saved_cam_pos.x = pos->x;
            m_saved_cam_pos.y = pos->y;
            m_saved_cam_pos.z = pos->z;
            cam->hold_for_script();
            m_step++;
            Audio::change_music_volume(0, g_music_volume / OBJ_KEY_BGM_DUCK_DIVISOR);
            break;
        }

        case FLY_STEP_FLY: {
            m_state_timer++;
            if (m_state_timer < OBJ_KEY_STATE_FLY_TO_CENTER_STATE_TIMER_FRAMES_LIMIT)
                break;
            m_step++;
            m_state_timer = 0;
            Audio::play_bank3(SND_FLY, m_cam_space_pos);
            center1.x = 0;
            center1.y = 0;
            center1.z = 0;
            m_speed.y = KEY_FLY_SPEED_Y;
            m_horz_speed = vec3_horz_dist(&m_pos, &center1) / OBJ_KEY_FLY_FRAMES;
            m_prev_angle.y = vec3_horz_angle(&m_pos, &center1);
            m_bounce_count = 0;
            m_vert_accel = KEY_GRAVITY;
            DialogMessage::end_talk();
            break;
        }

        case FLY_STEP_BOUNCE:
            v.x = m_pos.x;
            v.y = m_pos.y;
            v.z = m_pos.z;
            v.y = v.y + KEY_LOOK_Y;
            approach_linear(m_cam_look_at, v, KEY_CAMERA_STEP);
            cam->set_look_at(m_cam_look_at);
            center2.x = 0;
            center2.y = 0;
            center2.z = 0;
            vec3_approach_horz(&m_pos, &center2, m_horz_speed);
            if (m_bounce_count == 0) {
                if (m_speed.y < 0) {
                    int floor = m_home_pos.y;
                    if (m_pos.y < floor) {
                        m_pos.y = floor;
                        m_speed.y = KEY_BOUNCE_SPEED_Y;
                        m_horz_speed = 0;
                        m_bounce_count++;
                        Audio::play_bank3(SND_BOUNCE, m_cam_space_pos);
                    }
                }
            } else {
                if (m_speed.y < 0) {
                    int hover = m_home_pos.y + KEY_HOVER_Y;
                    if (m_pos.y < hover) {
                        m_pos.y = hover;
                        m_speed.y = 0;
                        m_vert_accel = 0;
                        m_step++;
                        m_state_timer = 0;
                        md_cc_ac_pos_c.flags &= ~KEY_HITBOX_OFF;
                        cam->m_flags &= ~CAMERA_FLAG_SCRIPT_HOLD;
                        m_flags &= ~KEY_FLAG_CAMERA_TAKEOVER;
                        g_next_actor_update_mask &= ~KEY_FLAG_CAMERA_TAKEOVER;
                    }
                }
            }
            break;

        case FLY_STEP_WAIT_TOUCH: {
            u32 id = md_cc_ac_pos_c.other_owner;
            dActor_c* found;
            if (id == 0)
                break;
            found = dActor_c::find_with_id(id);
            if (found == 0)
                break;
            if ((md_cc_ac_pos_c.hit_flags & KEY_HIT_PLAYER) == 0)
                break;
            collect_last_key((daPly_c&)*found);
            return;
        }
    }

    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x, m_pos.y, m_pos.z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_prev_angle.y);
    MTX_Concat43(m_anm_model.data.transforms, &g_scratch_mtx, &g_scratch_mtx);
    v.x = g_scratch_mtx.t.x;
    v.y = g_scratch_mtx.t.y;
    v.z = g_scratch_mtx.t.z;
    VEC_Subtract(&v, &m_pos, &v);
    vec3_lsl_in_place(&v, OBJ_KEY_TRAIL_OFFSET_SHIFT);
    VEC_Add(&v, &m_pos, &v);
    v.y = m_scale.x * OBJ_KEY_TRAIL_LIFT + v.y;
    mParticleID[0] = ParticleFx::EffectSystem::New(mParticleID[0], FX_TRAIL_A, v.x, v.y, v.z, 0, 0);
    mParticleID[1] = ParticleFx::EffectSystem::New(mParticleID[1], FX_TRAIL_B, v.x, v.y, v.z, 0, 0);
    mParticleID[2] = ParticleFx::EffectSystem::New(mParticleID[2], FX_TRAIL_C, v.x, v.y, v.z, 0, 0);
}

void daObjKey_c::state_star_jump()
{
    FxVec3 v;
    FxVec3 target;
    dCamera_c* cam = g_camera;

    if (m_step < JUMP_STEP_RETURN_CAMERA) {
        v.x = m_pos.x;
        v.y = m_pos.y;
        v.z = m_pos.z;
        v.y = v.y + KEY_SPARK_Y;
        mParticleID[0] = ParticleFx::EffectSystem::New(mParticleID[0], FX_FALL, v.x, v.y, v.z, 0, 0);
    }
    if (m_step >= JUMP_STEP_LAND)
        d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);

    switch (m_step) {
        case JUMP_STEP_TAKE_CAMERA: {
            FxVec3* lookAt;
            FxVec3* pos;
            daPly_c* player;
            s32* player_pos;
            m_flags |= KEY_FLAG_CAMERA_TAKEOVER;
            g_next_actor_update_mask |= KEY_FLAG_CAMERA_TAKEOVER;
            lookAt = &cam->lookAt;
            m_saved_cam_look_at.x = lookAt->x;
            pos = &cam->pos;
            m_saved_cam_look_at.y = lookAt->y;
            m_saved_cam_look_at.z = lookAt->z;
            m_saved_cam_pos.x = pos->x;
            m_saved_cam_pos.y = pos->y;
            m_saved_cam_pos.z = pos->z;
            cam->hold_for_script();
            v.x = m_pos.x;
            v.y = m_pos.y;
            v.z = m_pos.z;
            v.y = v.y + KEY_LOOK_Y;
            cam->set_look_at(v);
            player = closest_player();
            player_pos = &player->m_pos.x;
            v.x = player_pos[0];
            v.y = player_pos[1];
            v.z = player_pos[2];
            v.y = v.y + KEY_CAMERA_Y;
            cam->set_pos(v);
            m_jump_target.x = v.x;
            m_jump_target.z = -v.z;
            m_jump_target.y = KEY_JUMP_TARGET_Y;
            if (v.x >= -FX32_CONST(500))
                m_jump_target.x = v.x - FX32_CONST(300);
            else
                m_jump_target.x = v.x;
            {
                int az = v.z < 0 ? -v.z : v.z;
                if (az < FX32_CONST(200)) {
                    m_jump_target.z = -v.z;
                    if (v.z >= 0)
                        m_jump_target.z -= FX32_CONST(200);
                    else
                        m_jump_target.z += FX32_CONST(200);
                } else {
                    m_jump_target.z = -v.z;
                }
            }
            target.x = m_jump_target.x;
            target.y = m_jump_target.y;
            target.z = m_jump_target.z;
            aim_arc_to(&target, KEY_JUMP_HEIGHT);
            m_step++;
            return;
        }

        case JUMP_STEP_JUMP:
            cam->set_look_at(v);
            if (vec3_horz_dist(&m_pos, &m_jump_target) >= m_horz_speed)
                return;
            m_pos.x = m_jump_target.x;
            m_pos.y = m_jump_target.y;
            m_pos.z = m_jump_target.z;
            m_pos.y += KEY_LAND_Y;
            m_speed.y = KEY_POP_SPEED_Y;
            m_vert_accel = KEY_GRAVITY;
            m_horz_speed = 0;
            m_step++;
            return;

        case JUMP_STEP_LAND:
            cam->set_look_at(v);
            if (m_with_mesh_clsn.just_hit_ground()) {
                m_speed.y = -m_speed.y >> 1;
                play_bank3_sound_at_position(SND_LAND, &m_cam_space_pos);
                return;
            }
            if (m_with_mesh_clsn.is_on_ground() == 0)
                return;
            m_step++;
            md_cc_ac_pos_c.flags &= ~KEY_HITBOX_OFF;
            mParticleID[0] = 0;
            m_state_timer = 0;
            g_mirror_luigi_request = 1;
            return;

        case JUMP_STEP_RETURN_CAMERA: {
            m_state_timer++;
            if (m_state_timer < OBJ_KEY_STATE_STAR_JUMP_STATE_TIMER_FRAMES_LIMIT)
                return;
            cam->set_look_at(m_saved_cam_look_at);
            cam->set_pos(m_saved_cam_pos);
            cam->m_flags &= ~CAMERA_FLAG_SCRIPT_HOLD;
            m_flags &= ~KEY_FLAG_CAMERA_TAKEOVER;
            g_next_actor_update_mask &= ~KEY_FLAG_CAMERA_TAKEOVER;
            m_step++;
            return;
        }

        case JUMP_STEP_WAIT_TOUCH: {
            u32 id = md_cc_ac_pos_c.other_owner;
            dActor_c* found;
            if (id == 0)
                return;
            found = dActor_c::find_with_id(id);
            if (found == 0)
                return;
            if ((md_cc_ac_pos_c.hit_flags & KEY_HIT_PLAYER) == 0)
                return;
            start_collect((daPly_c&)*found);
            m_step++;
            return;
        }

        case JUMP_STEP_COLLECTED: {
            s32* pos = &m_player->m_pos.x;
            m_pos.x = pos[0];
            m_pos.y = pos[1];
            m_pos.z = pos[2];
            m_angle.y = m_player->m_angle.y;
            m_anm_model.advance();
            if (m_anm_model.finished())
                m_step++;
            return;
        }
    }
}

void daObjKey_c::state_drop()
{
    dCamera_c* cam = g_camera;
    FxVec3 v;

    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);

    switch (m_step) {
        case DROP_STEP_TAKE_CAMERA: {
            FxVec3* lookAt = &cam->lookAt;
            FxVec3* pos = &cam->pos;
            m_flags |= KEY_FLAG_CAMERA_TAKEOVER;
            g_next_actor_update_mask |= KEY_FLAG_CAMERA_TAKEOVER;
            m_saved_cam_look_at.x = lookAt->x;
            m_saved_cam_look_at.y = lookAt->y;
            m_saved_cam_look_at.z = lookAt->z;
            m_saved_cam_pos.x = pos->x;
            m_saved_cam_pos.y = pos->y;
            m_saved_cam_pos.z = pos->z;
            cam->hold_for_script();
            v.x = m_pos.x;
            v.y = m_pos.y;
            v.z = m_pos.z;
            v.y = v.y + KEY_LOOK_Y;
            cam->set_look_at(v);
            m_step++;
            return;
        }

        case DROP_STEP_FALL:
            v.x = m_pos.x;
            v.y = m_pos.y;
            v.z = m_pos.z;
            v.y = v.y + KEY_LOOK_Y;
            cam->set_look_at(v);
            v.x = m_pos.x;
            v.y = m_pos.y;
            v.z = m_pos.z;
            v.y = v.y + KEY_SPARK_Y;
            mParticleID[0] = ParticleFx::EffectSystem::New(mParticleID[0], FX_FALL, v.x, v.y, v.z, 0, 0);
            if (m_with_mesh_clsn.just_hit_ground()) {
                m_speed.y = -m_speed.y >> 1;
                play_bank3_sound_at_position(SND_LAND, &m_cam_space_pos);
                return;
            }
            if (m_with_mesh_clsn.is_on_ground() == 0)
                return;
            cam->set_look_at(m_saved_cam_look_at);
            cam->set_pos(m_saved_cam_pos);
            cam->m_flags &= ~CAMERA_FLAG_SCRIPT_HOLD;
            m_flags &= ~KEY_FLAG_CAMERA_TAKEOVER;
            g_next_actor_update_mask &= ~KEY_FLAG_CAMERA_TAKEOVER;
            m_step++;
            md_cc_ac_pos_c.flags &= ~KEY_HITBOX_OFF;
            mParticleID[0] = 0;
            return;

        case DROP_STEP_WAIT_TOUCH: {
            u32 id = md_cc_ac_pos_c.other_owner;
            dActor_c* found;
            if (id == 0)
                return;
            found = dActor_c::find_with_id(id);
            if (found == 0)
                return;
            if ((md_cc_ac_pos_c.hit_flags & KEY_HIT_PLAYER) == 0)
                return;
            start_collect((daPly_c&)*found);
            m_step++;
            return;
        }
    }
}

void daObjKey_c::collect_last_key(daPly_c& player)
{
    (&player)->start_ending_fly();
    Event::set_bit(KEY_EVENT);
    mark_for_destruction();
}

void daObjKey_c::start_collect(daPly_c& p)
{
    daPly_c* player = &p;

    if (g_save_block.file.file_flags & (OBJ_KEY_SAVE_FLAG_BIT_BASE << m_state))
        g_new_star_collected = 0;
    else
        g_new_star_collected = 1;
    g_save_block.file.file_flags |= (OBJ_KEY_SAVE_FLAG_BIT_BASE << m_state);

    if (m_state <= 1) {
        player->set_no_control_state(PLAYER_NOCTRL_KEY_EXIT, -1, 0);
        Audio::load_and_set_music_layer3(KEY_MUSIC);
    } else if (m_state != KEY_KIND_POWER_STAR) {
        player->set_no_control_state(PLAYER_NOCTRL_KEY_EXIT, -1, 0);
        Audio::load_and_set_music_layer3(KEY_MUSIC);
    }

    set_collect_anim(KEY_ANIM_CARRY);
    m_player = player;
    {
        s32* pos = &m_player->m_pos.x;
        m_pos.x = pos[0];
        m_pos.y = pos[1];
        m_pos.z = pos[2];
        m_angle.y = m_player->m_angle.y;
        m_flags &= ~KEY_FLAG_HIDDEN;
        Event::set_bit(KEY_EVENT);
    }
}

void daObjKey_c::on_turn_into_egg(daPly_c& player)
{
    unsigned is_key = (actor_id_value == ACTOR_OBJ_KEY);
    if (is_key)
        return start_collect(player);
    return collect_last_key(player);
}

s32 daObjKey_c::on_yoshi_try_eat()
{
    return YOSHI_EAT_SWALLOW;
}

void daObjKey_c::update_model_transform()
{
    matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = m_pos.y >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;
    if (s_key_model_files[m_state] != 0 && m_anim_id == 0) {
        matrix4_x3_from_rotation_y(&m_model.mat4x3, m_angle.y);
        m_model.mat4x3.t.x = m_pos.x >> 3;
        m_model.mat4x3.t.y = (m_pos.y + KEY_LOOK_Y) >> 3;
        m_model.mat4x3.t.z = m_pos.z >> 3;
    }
    m_shadow_matrix = g_identity_matrix4x3;
    m_shadow_matrix.t.x = m_pos.x >> 3;
    m_shadow_matrix.t.y = m_pos.y >> 3;
    m_shadow_matrix.t.z = m_pos.z >> 3;
    if (m_anm_model.file == g_power_star_wait_animation_file.file_ptr)
        drop_shadow_rad_height(m_shadow_model, m_shadow_matrix, KEY_SHADOW_RADIUS, KEY_SHADOW_DEPTH, KEY_SHADOW_OPACITY);
}

int daObjKey_c::cleanup_resources()
{
    unload_key_models(m_state);
    (&g_power_star_wait_animation_file)->release();
    if (m_state != KEY_KIND_POWER_STAR) {
        (&g_koopa_key_get_animation_file)->release();
        (&g_koopa_key_get_demo_animation_file)->release();
        (&g_koopa_key_open_animation_file)->release();
        (&g_koopa_key_w_get_animation_file)->release();
    }
    Event::clear_bit(KEY_EVENT);
    return 1;
}

int daObjKey_c::render()
{
    int hidden = (m_flags & KEY_FLAG_HIDDEN) != 0;
    if (hidden)
        return 1;
    if (m_anim_id != 0) {
        m_anm_model.render(0);
    } else {
        m_anm_model.render(&m_scale);
        if (s_key_model_files[m_state] != 0 && m_anim_id == 0)
            m_model.render(0);
    }
    return 1;
}

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

int daObjKey_c::behavior()
{
    FxVec3 vec;
    FxVec3 star_clsn_offset;
    FxVec3 offset;
    int animID = m_anim_id;

    if (animID != 0) {
        if (animID == KEY_ANIM_CARRY) {
            daPly_c* player = m_player;
            if (player != 0) {
                s32* pos = &player->m_pos.x;
                m_pos.x = pos[0];
                m_pos.y = pos[1];
                m_pos.z = pos[2];
                m_angle.y = m_player->m_angle.y;
            }
            if (m_anm_model.finished() == 0) {
                matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x, m_pos.y, m_pos.z);
                matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle.y);
                MTX_Concat43(m_anm_model.data.transforms, &g_scratch_mtx, &g_scratch_mtx);
                vec.x = g_scratch_mtx.t.x;
                vec.y = g_scratch_mtx.t.y;
                vec.z = g_scratch_mtx.t.z;
                VEC_Subtract(&vec, &m_pos, &vec);
                vec3_lsl_in_place(&vec, OBJ_KEY_TRAIL_OFFSET_SHIFT);
                VEC_Add(&vec, &m_pos, &vec);
                vec.y = m_anm_model.data.bones->scale_x * KEY_BONE_Y_FACTOR + vec.y;
                vec.y = vec.y - KEY_BONE_Y;
                mParticleID[0] = ParticleFx::EffectSystem::New(mParticleID[0], FX_BURST_A, vec.x, vec.y, vec.z, 0, 0);
                mParticleID[1] = ParticleFx::EffectSystem::New(mParticleID[1], FX_BURST_B, vec.x, vec.y, vec.z, 0, 0);
            }
        }

        m_anm_model.advance();
        update_model_transform();
        if (m_anm_model.finished()) {
            if (is_actor_id(this, ACTOR_OBJ_KEY)) {
                if (m_anm_model.file != g_koopa_key_get_demo_animation_file.file_ptr)
                    mark_for_destruction();
            }
        }
        return 1;
    }

    if (update_yoshi_eat(m_with_mesh_clsn)) {
        update_model_transform();
        md_cc_ac_pos_c.clear();
        return 1;
    }
    m_eating_player = 0;
    if (m_spin_speed > SPIN_FAST)
        m_spin_speed -= SPIN_STEP;
    else if (m_spin_speed == 0)
        m_spin_speed = SPIN_FAST;
    m_angle.y += m_spin_speed;
    update_pos(0);
    (this->*s_key_states.slots[m_state])();
    update_model_transform();
    md_cc_ac_pos_c.clear();
    if (m_state == KEY_KIND_POWER_STAR) {
        star_clsn_offset.x = s_key_star_collider_offset.x;
        star_clsn_offset.y = s_key_star_collider_offset.y;
        star_clsn_offset.z = s_key_star_collider_offset.z;
        md_cc_ac_pos_c.set_pos_relative_to_actor(star_clsn_offset);
    } else {
        offset.x = s_key_collider_offset.x;
        offset.y = s_key_collider_offset.y;
        offset.z = s_key_collider_offset.z;
        md_cc_ac_pos_c.set_pos_relative_to_actor(offset);
    }
    md_cc_ac_pos_c.refresh_frame();
    return 1;
}

int daObjKey_c::init_resources()
{
    FxVec3 star_clsn_offset;
    FxVec3 offset;
    int kind = create_param & OBJ_KEY_KIND_PARAM_MASK;
    m_state = kind;
    load_key_models(m_state);
    dExtFrameCtrl_c::load_file(*&g_power_star_wait_animation_file);

    if (m_state == KEY_KIND_POWER_STAR) {
        if (m_anm_model.set_file((BMDFile*)g_power_star_model_file.file_ptr, 1, 1) == 0)
            return 0;
        m_anm_model.set_anim((BCAFile*)g_power_star_wait_animation_file.file_ptr, KEY_ANIM_FLAGS, KEY_ANIM_SPEED, 0);
        m_scale.x = KEY_SCALE_STAR;
        m_scale.y = KEY_SCALE_STAR;
        m_scale.z = KEY_SCALE_STAR;
        star_clsn_offset.x = s_key_star_collider_offset.x;
        star_clsn_offset.y = s_key_star_collider_offset.y;
        star_clsn_offset.z = s_key_star_collider_offset.z;
        md_cc_ac_pos_c.init(
                this,
                star_clsn_offset,
                KEY_HITBOX_RADIUS,
                KEY_STAR_HITBOX_HEIGHT,
                KEY_HITBOX_FLAGS,
                KEY_HITBOX_VULNERABLE
        );
        m_with_mesh_clsn.init(this, KEY_STAR_COLLISION_RADIUS, 0, 0, 0);
        m_spin_speed = SPIN_FAST;
        m_vert_accel = 0;
        Audio::play_bank3(SND_APPEAR, m_cam_space_pos);
    } else {
        dExtFrameCtrl_c::load_file(*&g_koopa_key_get_animation_file);
        dExtFrameCtrl_c::load_file(*&g_koopa_key_get_demo_animation_file);
        dExtFrameCtrl_c::load_file(*&g_koopa_key_open_animation_file);
        dExtFrameCtrl_c::load_file(*&g_koopa_key_w_get_animation_file);
        if (m_anm_model.set_file((BMDFile*)g_key_model_files[m_state]->file_ptr, 1, 1) == 0)
            return 0;
        {
            ModelFileRef* extra = s_key_model_files[m_state];
            if (extra != 0) {
                if (m_model.set_file((BMDFile*)extra->file_ptr, 1, -1) == 0)
                    return 0;
            }
        }
        m_anm_model.set_anim((BCAFile*)g_power_star_wait_animation_file.file_ptr, KEY_ANIM_FLAGS, KEY_ANIM_SPEED, 0);
        m_scale.x = KEY_SCALE_KEY;
        m_scale.y = KEY_SCALE_KEY;
        m_scale.z = KEY_SCALE_KEY;
        m_speed.y = KEY_POP_SPEED_Y;
        offset.x = s_key_collider_offset.x;
        offset.y = s_key_collider_offset.y;
        offset.z = s_key_collider_offset.z;
        md_cc_ac_pos_c.init(this, offset, KEY_HITBOX_RADIUS, KEY_HITBOX_HEIGHT, KEY_HITBOX_FLAGS, KEY_HITBOX_VULNERABLE);
        m_with_mesh_clsn.init(this, KEY_COLLISION_RADIUS, 0, 0, 0);
        m_vert_accel = KEY_GRAVITY;
        m_spin_speed = 0;
    }

    if (m_shadow_model.init_cylinder() == 0)
        return 0;
    m_with_mesh_clsn.set_lim_mov_flag();
    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_state_timer = 0;
    m_step = 0;
    m_bounce_count = 0;
    m_terminal_velocity = KEY_TERMINAL_SPEED_Y;
    m_anim_id = 0;
    m_player = 0;
    mParticleID[0] = mParticleID[1] = mParticleID[2] = 0;
    if (g_stage_resources_ready == 0)
        Event::clear_bit(KEY_EVENT);
    return 1;
}

daObjKey_c* da_obj_key_c_class_init_last_star()
{
    return new daObjKey_c();
}

daObjKey_c* da_obj_key_c_class_init_obj_key()
{
    return new daObjKey_c();
}

ModelFileRef g_koopa_key_model_file(ASSET_KOOPA_KEY_BMD);
ModelFileRef g_luigi_key_model_file(ASSET_LUIGI_KEY_BMD);
ModelFileRef g_mario_key_model_file(ASSET_MARIO_KEY_BMD);
ModelFileRef g_wario_key_model_file(ASSET_WARIO_KEY_BMD);
AnimationFileRef g_koopa_key_get_animation_file(ASSET_KOOPA_KEY_GET_BCA);
AnimationFileRef g_koopa_key_get_demo_animation_file(ASSET_KOOPA_KEY_GET_DEMO_BCA);
AnimationFileRef g_koopa_key_open_animation_file(ASSET_KOOPA_KEY_OPEN_BCA);
AnimationFileRef g_koopa_key_w_get_animation_file(ASSET_KOOPA_KEY_W_GET_BCA);

VecFx32 s_key_collider_offset;

ObjKeyStateTable s_key_states;

extern "C" ModelFileRef g_mario_cap_model_file;
extern "C" ModelFileRef g_luigi_cap_model_file;
extern "C" ModelFileRef g_wario_cap_model_file;
extern "C" ModelFileRef g_mip_key_model_file;
extern AnimationFileRef* const s_key_animation_files[5] = {
    0,
    &g_koopa_key_get_animation_file,
    &g_koopa_key_open_animation_file,
    &g_koopa_key_get_demo_animation_file,
    &g_koopa_key_w_get_animation_file,
};
ModelFileRef* g_key_model_files[8] = {
    &g_koopa_key_model_file, &g_koopa_key_model_file, &g_mario_key_model_file, &g_luigi_key_model_file,
    &g_wario_key_model_file, &g_mip_key_model_file,   &g_mip_key_model_file,   &g_power_star_model_file,
};
extern ModelFileRef* const s_key_model_files[8] = {
    0, 0, &g_mario_cap_model_file, &g_luigi_cap_model_file, &g_wario_cap_model_file, 0, 0, 0,
};
