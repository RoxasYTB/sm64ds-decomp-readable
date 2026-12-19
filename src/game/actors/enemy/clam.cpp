enum DaObjShellCAssetId {
    ASSET_OBJ_SHELL_BMD = 0x048c,
    ASSET_OBJ_SHELL_CLOSE_BCA = 0x048d,
    ASSET_OBJ_SHELL_OPEN_BCA = 0x048e
};

#include "game/actors/enemy/clam.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/hitbox.h"
#include "audio/sound_player.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define OBJ_SHELL_HURT_DAMAGE 2

#define OBJ_SHELL_BEHAVIOR_SHUT_TIMER_FRAMES 10
#define OBJ_SHELL_CLOSE_SNAP_FRAME 0x19
#define OBJ_SHELL_OPEN_FRAME_SKIP 8
#define OBJ_SHELL_OPEN_FRAME_CLSN_OFF 0xf
#define OBJ_SHELL_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT 150

enum {
    ACTOR_PLAYER = 191
};

enum {
    STATE_SHUT = 0,
    STATE_LUNGE = 1
};

extern AnimationFileRef g_obj_shell_close_animation_file;
extern ModelFileRef g_obj_shell_model_file;
extern AnimationFileRef g_obj_shell_open_animation_file;

daObjShell_c* da_obj_shell_c_class_init()
{
    return new daObjShell_c();
}

int daObjShell_c::init_resources()
{
    dExtFrameCtrl_c::load_file(g_obj_shell_open_animation_file);
    dExtFrameCtrl_c::load_file(g_obj_shell_close_animation_file);
    BMDFile* model_file = dExtSimpleModel_c::load_file(g_obj_shell_model_file);
    m_anm_model.set_file(model_file, 1, -1);
    m_anm_model.set_anim((BCAFile*)g_obj_shell_close_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    md_cc_ac_c.init(this, FX32_CONST(100), FX32_CONST(100), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
    update_model_transform();
    m_state = STATE_SHUT;
    return 1;
}

int daObjShell_c::behavior()
{
    switch (m_state) {
        case STATE_SHUT:
            if (m_anm_model.will_hit_frame(OBJ_SHELL_CLOSE_SNAP_FRAME)) {
                play_bank3_sound_at(NCS_SE_SCT_SHELL_CLOSE, &m_cam_space_pos);
                FxVec3 shut_puff = m_pos;
                shut_puff.y += FX32_CONST(50);
                ParticleFx::EffectSystem::new_simple(PTCL_CLAM_SHUT, shut_puff.x, shut_puff.y, shut_puff.z);
                m_shut_timer = OBJ_SHELL_BEHAVIOR_SHUT_TIMER_FRAMES;
                m_state_timer = 0;
                md_cc_ac_c.flags &= ~DCC_DISABLED;
            } else {
                if (m_state_timer > OBJ_SHELL_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT
                    && dist_to_c_player() < FX32_CONST(500)) {
                    play_bank3_sound_at(NCS_SE_SCT_SHELL_OPEN, &m_cam_space_pos);
                    FxVec3 lunge_puff = m_pos;
                    lunge_puff.y += FX32_CONST(50);
                    ParticleFx::EffectSystem::new_simple(PTCL_CLAM_LUNGE, lunge_puff.x, lunge_puff.y, lunge_puff.z);
                    m_state_timer = 0;
                    m_state = STATE_LUNGE;
                    m_anm_model.set_anim(
                            (BCAFile*)g_obj_shell_open_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
                    );
                } else {
                    if (m_shut_timer != 0)
                        m_shut_timer--;
                }
            }
            break;
        case STATE_LUNGE:
            if (m_state_timer > OBJ_SHELL_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT) {
                m_state = STATE_SHUT;
                m_anm_model.set_anim(
                        (BCAFile*)g_obj_shell_close_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
                );
                m_state_timer = 0;
            } else {
                if (!m_anm_model.will_hit_frame(OBJ_SHELL_OPEN_FRAME_SKIP)) {
                    if (m_anm_model.will_hit_frame(OBJ_SHELL_OPEN_FRAME_CLSN_OFF))
                        md_cc_ac_c.flags |= DCC_DISABLED;
                }
            }
            break;
    }

    m_state_timer++;

    if (md_cc_ac_c.other_owner != 0) {
        daPly_c* touched = static_cast<daPly_c*>(dActor_c::find_with_id(md_cc_ac_c.other_owner));
        if (touched != 0) {
            int isPlayer = touched->actor_id_value == ACTOR_PLAYER;
            if (isPlayer != 0) {
                FxVec3 hurt_from = m_pos;
                touched->hurt(hurt_from, OBJ_SHELL_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
            }
        }
    }

    m_anm_model.advance();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daObjShell_c::render()
{
    m_anm_model.render(0);
    return 1;
}

int daObjShell_c::cleanup_resources()
{
    g_obj_shell_model_file.release();
    g_obj_shell_open_animation_file.release();
    g_obj_shell_close_animation_file.release();
    return 1;
}

void daObjShell_c::update_model_transform()
{
    matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = m_pos.y >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;
}

ModelFileRef g_obj_shell_model_file(ASSET_OBJ_SHELL_BMD);
AnimationFileRef g_obj_shell_open_animation_file(ASSET_OBJ_SHELL_OPEN_BCA);
AnimationFileRef g_obj_shell_close_animation_file(ASSET_OBJ_SHELL_CLOSE_BCA);
