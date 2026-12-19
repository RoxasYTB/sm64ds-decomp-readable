enum DaObjHeartCAssetId {
    ASSET_OBJ_HEART_BMD = 0x0470,
    ASSET_OBJ_HEART_WAIT_BCA = 0x0471
};

#pragma defer_codegen off

#include "game/game_common.h"
#include "game/actor/spawn_params.h"
#include "game/actors/item/healing_heart.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define OBJ_HEART_BEHAVIOR_HEAL_TIMER_FRAMES 90
#define OBJ_HEART_BEHAVIOR_HEAL_TIMER_FRAMES_LIMIT 45
#define OBJ_HEART_SPIN_NORMAL FX32_CONST(1)
#define OBJ_HEART_SPIN_FAST FX32_CONST(8)
#define OBJ_HEART_HEAL_BASE 0x100
#define OBJ_HEART_FAST_SPEED 8
#define OBJ_HEART_SPEED_PER_STEP 4

enum DaObjHeartCActorId {
    ACTOR_PLAYER = 191,
};

extern ModelFileRef g_obj_heart_model_file;
extern AnimationFileRef g_obj_heart_wait_animation_file;

extern "C" int approach_asymptotic_min_step(int* ptr, int target, int rate, int limit, int step);

daObjHeart_c::~daObjHeart_c()
{ }

void daObjHeart_c::update_model_matrix()
{
    matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = m_pos.y >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;
}

s32 daObjHeart_c::cleanup_resources()
{
    g_obj_heart_model_file.release();
    g_obj_heart_wait_animation_file.release();
    return 1;
}

s32 daObjHeart_c::render()
{
    m_anm_model.render(0);
    return 1;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

s32 daObjHeart_c::behavior()
{
    s32 spin = OBJ_HEART_SPIN_NORMAL;
    dec_if_above0_byte(&m_heal_timer);

    if (md_cc_ac_c.other_owner != 0) {
        if (m_was_touched == 0) {
            m_was_touched = 1;
            m_heal_timer = 0;
        }
        if (m_heal_timer == 0) {
            dActor_c* other = dActor_c::find_with_id(md_cc_ac_c.other_owner);
            if (other != 0) {
                if (is_player_actor(other)) {
                    s32 scaled = other->m_horz_speed / 0x1000;
                    s32 amount = OBJ_HEART_HEAL_BASE;
                    if (scaled >= OBJ_HEART_FAST_SPEED) {
                        scaled -= OBJ_HEART_FAST_SPEED;
                        amount = (scaled / OBJ_HEART_SPEED_PER_STEP + 1) << 8;
                    }
                    ((daPly_c*)other)->heal(amount);
                    Audio::play_bank3(NCS_SE_SCT_HEART_TOUCH, m_cam_space_pos);
                }
            }
            m_heal_timer = OBJ_HEART_BEHAVIOR_HEAL_TIMER_FRAMES;
        }
    } else {
        m_was_touched = 0;
    }

    if (m_heal_timer > OBJ_HEART_BEHAVIOR_HEAL_TIMER_FRAMES_LIMIT)
        spin = OBJ_HEART_SPIN_FAST;
    approach_asymptotic_min_step(&m_anim_speed, spin, FX32_CONST(0.25), FX32_CONST(2), FX32_CONST(0.03125));
    m_anm_model.speed = m_anim_speed;
    m_anm_model.advance();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

s32 daObjHeart_c::init_resources()
{
    m_anm_model.set_file(dExtSimpleModel_c::load_file(g_obj_heart_model_file), 1, -1);
    m_anm_model.set_anim(dExtFrameCtrl_c::load_file(g_obj_heart_wait_animation_file), ANIM_LOOP, FX32_ONE, 0);
    md_cc_ac_c.init(
            this, FX32_CONST(60), FX32_CONST(120), DCC_CHAR_MOVEMENT | DCC_COLLECTABLE, DCC_YOSHI_TONGUE
    );
    m_anim_speed = FX32_CONST(1.0);
    update_model_matrix();
    return 1;
}

daObjHeart_c* da_obj_heart_c_class_init(void)
{
    return new daObjHeart_c();
}

extern "C" SpawnInfo<daObjHeart_c> g_profile_heart = {
    da_obj_heart_c_class_init, 0x0129, 0x00aa, 0x00000003, 0x00060000, 0x00060000, 0x01000000, 0x01000000,
};

ModelFileRef g_obj_heart_model_file(ASSET_OBJ_HEART_BMD);
AnimationFileRef g_obj_heart_wait_animation_file(ASSET_OBJ_HEART_WAIT_BCA);
