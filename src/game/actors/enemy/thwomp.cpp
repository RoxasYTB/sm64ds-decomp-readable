enum DaDsnCAssetId {
    ASSET_DOSUNE_BMD = 0x02f4,
    ASSET_DOSUNE_BTP = 0x02f5,
    ASSET_DOSUNE_KCL = 0x02f6
};

#include "engine/collision/surface_params.h"
#include "audio/sound_ids.h"
#include "game/actors/enemy/thwomp.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/actors/enemy/thwomp_states.h"

#define DSN_HOLD_RISE 10
#define DSN_HOLD_SLAM 5
#define DSN_TRIGGER_WAIT 0x5a

extern ModelFileRef g_dosune_model_file;
extern CollisionFileRef g_dosune_collision_file;
extern TexPatternFileRef g_dosune_texture_sequence_file;

CLPSBlock s_dosune_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    { { CLPS_W0(0, 1, 4, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY },
};
ThwompFileTable s_dosune_file_table = {
    &g_dosune_model_file,
    &g_dosune_collision_file,
    &s_dosune_clps_block,
    &g_dosune_texture_sequence_file,
    0x140000,
    0xe6000,
};

void play_bank3_sound_at_position(unsigned int id, const FxVec3* pos);

daDsn_c* da_dsn_c_class_init()
{
    return new daDsn_c();
}

int daDsn_c::init_resources()
{
    m_file_table = &s_dosune_file_table;
    int result = init();
    m_state = DSN_STATE_RISE;
    m_hold_timer = 0;
    m_triggered = 0;
    return result;
}

int daDsn_c::behavior()
{
    if (m_state < DSN_STATE_SLAM) {
        if (m_triggered != 0)
            m_state = DSN_STATE_SLAM;
    }
    switch (m_state) {
        case DSN_STATE_RISE: {
            unsigned short frame = (unsigned short)(m_texture_sequence.curr_frame >> 12);
            if (frame != 0) {
                m_texture_sequence.curr_frame = (((unsigned)frame - 1) << 16) >> 4;
                frame = (unsigned short)(m_texture_sequence.curr_frame >> 12);
                if (frame == 0)
                    m_hold_timer = DSN_HOLD_RISE;
            } else {
                if (m_hold_timer != 0)
                    m_hold_timer--;
                else
                    state_rise();
            }
            break;
        }
        case DSN_STATE_HOVER:
            state_hover();
            break;
        case DSN_STATE_SLAM:
            if (m_triggered != 0) {
                m_texture_sequence.curr_frame = 0;
                state_slam();
            } else {
                m_texture_sequence.advance();
                if (m_texture_sequence.finished() != 0) {
                    if (m_hold_timer != 0)
                        m_hold_timer--;
                    else
                        state_slam();
                } else {
                    m_hold_timer = DSN_HOLD_SLAM;
                }
            }
            break;
        case DSN_STATE_REST:
            state_rest();
            if (m_state == DSN_STATE_RECOVER) {
                if (m_triggered != 0) {
                    m_timer = DSN_TRIGGER_WAIT;
                    m_triggered = 0;
                }
            }
            break;
        case DSN_STATE_RECOVER:
            if (m_triggered != 0) {
                m_triggered = 0;
                m_timer = DSN_TRIGGER_WAIT;
            }
            state_recover();
            break;
    }
    update_model_pos_and_rot_y();
    update_drop_shadow();
    if (is_clsn_in_range(0, 0) != 0 || wake_near_yoshi_egg() != 0)
        update_clsn_pos_and_rot();
    return 1;
}

void daDsn_c::on_hit_by_mega_char(daPly_c& player)
{
    player.inc_mega_kill_count();
    FxVec3 poof_pos;
    poof_pos.x = m_pos.x;
    poof_pos.y = m_pos.y;
    poof_pos.z = m_pos.z;
    poof_pos.y += on_aimed_at_with_egg();
    ParticleFx::EffectSystem::new_simple(PTCL_STONE_BLOCK_BREAK, poof_pos.x, poof_pos.y, poof_pos.z);
    FxVec3 poof_pos_copy;
    poof_pos_copy.x = poof_pos.x;
    poof_pos_copy.y = poof_pos.y;
    poof_pos_copy.z = poof_pos.z;
    poof_dust_at(poof_pos_copy);
    mark_for_destruction();
    play_bank3_sound_at_position(NCS_SE_SCT_HIT_LARGE, &m_cam_space_pos);
}

int daDsn_c::on_aimed_at_with_egg()
{
    return FX32_CONST(206);
}

ModelFileRef g_dosune_model_file(ASSET_DOSUNE_BMD);
CollisionFileRef g_dosune_collision_file(ASSET_DOSUNE_KCL);
TexPatternFileRef g_dosune_texture_sequence_file(ASSET_DOSUNE_BTP);
