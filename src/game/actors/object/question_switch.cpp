enum DAObjHatenaSwitchAssetId {
    ASSET_HATENA_SWITCH_BCA = 0x046c,
    ASSET_HATENA_SWITCH_BMD = 0x046d,
    ASSET_HATENA_SWITCH_END_KCL = 0x046e,
    ASSET_HATENA_SWITCH_START_KCL = 0x046f
};

#include "game/actors/object/question_switch.h"
#include "game/actor/spawn_params.h"
#include "menu/message/message_screen.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_types.h"
#include "engine/save/save_section.h"
#include "audio/sound_ids.h"
#include "game/player/player_dialog_ids.h"

#define OBJ_HATENA_SWITCH_INIT_RESOURCES_PRESS_TIMER_FRAMES 8
#define OBJ_HATENA_SWITCH_BEHAVIOR_SOUND_DELAY_FRAMES 75
#define OBJ_HATENA_SWITCH_BEHAVIOR_PRESS_TIMER_FRAMES 8

#define OBJ_HATENA_SWITCH_MSG_BEHAVIOR 0x183
#define OBJ_HATENA_SWITCH_BGM_RATE 0x8777
#define OBJ_HATENA_SWITCH_TALK_AFTER_HELD 1
#define OBJ_HATENA_SWITCH_TALK_CAMERA_HOLD_SCRIPT 2
#define OBJ_HATENA_SWITCH_CHOICE_SKIP 2

#define OBJ_HATENA_SWITCH_CLSN_SCALE 0x199

#define OBJ_HATENA_SWITCH_POS_SHIFT 3

#define MFLAG_OFF_SCREEN 0x8

enum DAObjHatenaSwitchActorId {
    ACTOR_PLAYER = 191,
    ACTOR_BLOCK_S = 194,
};

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

static inline int is_crate_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_BLOCK_S;
}

static inline int is_off_screen(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_OFF_SCREEN) != 0;
}

extern ModelFileRef g_hatena_switch_model_file;
extern AnimationFileRef g_hatena_switch_animation_file;
extern CollisionFileRef g_hatena_switch_start_collision_file;
extern CollisionFileRef g_hatena_switch_end_collision_file;
extern CLPSBlock g_hatena_switch_static_clps;
extern CLPSBlock g_hatena_switch_moving_clps;
extern u8 g_msg_choice_result;
extern u8 g_msg_box_open;

daObjHatenaSwitch_c* da_obj_hatena_switch_c_class_init()
{
    return new daObjHatenaSwitch_c();
}

extern "C" SpawnInfo<daObjHatenaSwitch_c> g_profile_hatena_switch = {
    da_obj_hatena_switch_c_class_init, 0x001a, 0x0126, 0x00000002, 0x00100000, 0x00200000, 0x01000000, 0,
};

void daObjHatenaSwitch_c::after_clsn_callback(dBgW* collider, dActor_c* owner, dActor_c* other)
{
    ((daObjHatenaSwitch_c*)owner)->handle_clsn(*other);
}

void daObjHatenaSwitch_c::handle_clsn(dActor_c& other)
{
    if (!is_player_actor(&other) && !is_crate_actor(&other))
        return;

    if (other.m_pos.y > m_pos.y + FX32_CONST(100))
        m_pressed_this_frame = 1;
}

s32 daObjHatenaSwitch_c::init_resources()
{
    BMDFile* model = dExtSimpleModel_c::load_file(g_hatena_switch_model_file);
    m_anm_model.set_file(model, 1, -1);

    BCAFile* anim = dExtFrameCtrl_c::load_file(g_hatena_switch_animation_file);
    m_anm_model.set_anim(anim, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.set_flags(ANIM_PLAY_ONCE);
    m_anm_model.speed = FX32_ONE;
    update_model_transform();

    KCLFile* static_clsn = dBgW_Kc::load_file(g_hatena_switch_start_collision_file);
    m_static_mesh_collider.set_file(
            static_clsn, m_clsn_mat, OBJ_HATENA_SWITCH_CLSN_SCALE, m_angle.y, g_hatena_switch_static_clps
    );

    KCLFile* moving_clsn = dBgW_Kc::load_file(g_hatena_switch_end_collision_file);
    m_moving_mesh_collider.set_file(
            moving_clsn, m_clsn_mat, OBJ_HATENA_SWITCH_CLSN_SCALE, m_angle.y, g_hatena_switch_moving_clps
    );

    m_static_mesh_collider.set_stood_on_callback(&daObjHatenaSwitch_c::after_clsn_callback);

    if (g_save_block.file.file_flags & FILE_FLAG_QUESTION_SWITCH_PRESSED) {
        m_active_mesh_collider = &m_moving_mesh_collider;
        m_anm_model.curr_frame = m_anm_model.get_frame_count() << 12;
        m_anm_model.advance();
    } else {
        m_active_mesh_collider = &m_static_mesh_collider;
        m_anm_model.curr_frame = 0;
    }

    update_clsn_transform();
    m_press_timer = OBJ_HATENA_SWITCH_INIT_RESOURCES_PRESS_TIMER_FRAMES;
    m_talking_player = 0;
    return 1;
}

s32 daObjHatenaSwitch_c::behavior()
{
    if (m_sound_delay != 0) {
        if (dec_if_above0_short(&m_sound_delay) == 0)
            Audio::play_sub(NCS_BGM_NAZO, SOUND_VOLUME_MAX, 0, OBJ_HATENA_SWITCH_BGM_RATE, false);
    }

    if (m_talking != 0) {
        daPly_c* player = m_talking_player;
        if (player != 0) {
            switch (player->get_talk_state()) {
                case PLAYER_TALK_STARTING:
                    Audio::play_sub(
                            NCS_BGM_NAZO, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(107), false
                    );
                    m_sound_delay = OBJ_HATENA_SWITCH_BEHAVIOR_SOUND_DELAY_FRAMES;
                    if (m_anm_model.finished() != 0) {
                        DialogMessage::prepare_talk();
                        player->show_message(
                                *this,
                                OBJ_HATENA_SWITCH_MSG_BEHAVIOR,
                                0,
                                OBJ_HATENA_SWITCH_TALK_AFTER_HELD,
                                OBJ_HATENA_SWITCH_TALK_CAMERA_HOLD_SCRIPT
                        );
                    }
                    break;
                case PLAYER_TALK_ACTIVE:
                    break;
                default:
                    if (g_msg_choice_result == 1) {
                        DialogMessage::display_saving(MSG_SAVING);
                    } else if (g_msg_choice_result == OBJ_HATENA_SWITCH_CHOICE_SKIP) {
                        if (player->has_finished_talking() != 0) {
                            DialogMessage::end_talk();
                            m_talking_player = 0;
                            m_talking = 0;
                        }
                    } else if (g_msg_box_open == 0) {
                        if (player->has_finished_talking() != 0) {
                            DialogMessage::end_talk();
                            m_talking_player = 0;
                            m_talking = 0;
                        }
                    }
                    break;
            }
        } else {
            daPly_c* player = closest_player();
            if (player->m_is_airborne == 0) {
                if (player->start_talk(*this, true) != 0)
                    m_talking_player = player;
            }
        }
    }

    {
        u8 pressed = m_pressed_this_frame;
        if (pressed != 0) {
            if (dec_if_above0_byte(&m_press_timer) == 0) {
                if (m_active_mesh_collider->is_enabled() != 0)
                    m_active_mesh_collider->disable();
                m_active_mesh_collider = &m_moving_mesh_collider;
                g_save_block.file.file_flags |= FILE_FLAG_QUESTION_SWITCH_PRESSED;
                {
                    FxVec3 position(m_pos.x, m_pos.y + FX32_CONST(100), m_pos.z);
                    ParticleFx::EffectSystem::new_simple(
                            PTCL_HATENA_SWITCH_PRESS_A, position.x, position.y, position.z
                    );
                    ParticleFx::EffectSystem::new_simple(
                            PTCL_HATENA_SWITCH_PRESS_B, position.x, position.y, position.z
                    );
                    ParticleFx::EffectSystem::new_simple(
                            PTCL_HATENA_SWITCH_PRESS_C, position.x, position.y, position.z
                    );
                }
                ParticleFx::EffectSystem::new_simple(PTCL_HATENA_SWITCH_PRESS_D, m_pos.x, m_pos.y, m_pos.z);
                m_talking = 1;
            }
        } else if (pressed == 0) {
            m_press_timer = OBJ_HATENA_SWITCH_BEHAVIOR_PRESS_TIMER_FRAMES;
        }
    }

    if ((g_save_block.file.file_flags & FILE_FLAG_QUESTION_SWITCH_PRESSED) == 0)
        m_active_mesh_collider = &m_static_mesh_collider;

    if (update_clsn_state() == 0) {
        if (m_active_mesh_collider == &m_static_mesh_collider) {
            m_anm_model.curr_frame = 0;
        } else if (m_anm_model.finished() == 0) {
            m_anm_model.advance();
            if (m_anm_model.finished() != 0)
                Audio::play_bank3(NCS_SE_SCT_BIGSWITCH, m_cam_space_pos);
        }
        update_model_transform();
        update_clsn_transform();
    }

    m_pressed_this_frame = 0;
    return 1;
}

s32 daObjHatenaSwitch_c::render()
{
    m_anm_model.render(0);
    return 1;
}

s32 daObjHatenaSwitch_c::cleanup_resources()
{
    if (m_static_mesh_collider.is_enabled())
        m_static_mesh_collider.disable();
    if (m_moving_mesh_collider.is_enabled())
        m_moving_mesh_collider.disable();
    g_hatena_switch_model_file.release();
    g_hatena_switch_animation_file.release();
    g_hatena_switch_start_collision_file.release();
    g_hatena_switch_end_collision_file.release();
    return 1;
}

void daObjHatenaSwitch_c::update_model_transform()
{
    FxVec3 shifted;
    vec3_asr(&shifted, &m_pos, OBJ_HATENA_SWITCH_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, shifted.x, shifted.y, shifted.z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle.y);
    m_anm_model.mat4x3 = g_scratch_mtx;
    m_model.mat4x3 = m_anm_model.mat4x3;
}

void daObjHatenaSwitch_c::update_clsn_transform()
{
    m_clsn_mat = m_anm_model.mat4x3;
    m_clsn_mat.t.x = m_pos.x;
    m_clsn_mat.t.y = m_pos.y;
    m_clsn_mat.t.z = m_pos.z;
    m_active_mesh_collider->transform(m_clsn_mat, m_angle.y);
}

s32 daObjHatenaSwitch_c::update_clsn_state()
{
    if (is_off_screen(this)) {
        if (m_active_mesh_collider->is_enabled())
            m_active_mesh_collider->disable();
        return 1;
    }

    if (!m_active_mesh_collider->is_enabled())
        m_active_mesh_collider->enable_for(this);
    return 0;
}

void daObjHatenaSwitch_c::on_ground_pounded(dActor_c& other)
{
    m_press_timer = 0;
}

ModelFileRef g_hatena_switch_model_file(ASSET_HATENA_SWITCH_BMD);
AnimationFileRef g_hatena_switch_animation_file(ASSET_HATENA_SWITCH_BCA);
CollisionFileRef g_hatena_switch_start_collision_file(ASSET_HATENA_SWITCH_START_KCL);
CollisionFileRef g_hatena_switch_end_collision_file(ASSET_HATENA_SWITCH_END_KCL);
