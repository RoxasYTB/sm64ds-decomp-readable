enum DaObjKiHasiraCAssetId {
    ASSET_KI_HASIRA_BMD = 0x063d,
    ASSET_KI_HASIRA_KCL = 0x063e
};

#include "game/actors/object/rock_pillar.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "game/camera/camera.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/particle/particle_engine.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define OBJ_KI_HASIRA_BEHAVIOR_TURN_TIMER_FRAMES 10

#define OBJ_KI_HASIRA_CLSN_SCALE 0x199

#define OBJ_KI_HASIRA_FALL_ACCEL_STEP 4
#define OBJ_KI_HASIRA_CRASH_ANGLE 0x3900
#define OBJ_KI_HASIRA_CRASH_REACH FX32_CONST(900)
#define OBJ_KI_HASIRA_CRASH_PTCL 0x107
#define MFLAG_OFF_SCREEN 0x8

#define ACTOR_KI_HASIRA_DAI 59

#define STATE_WAIT_PLAYER 0
#define STATE_TURN 1
#define STATE_TOPPLE 2

extern ModelFileRef rock_pillar_model_file;
extern CollisionFileRef rock_pillar_clsn_file;

extern struct CLPSBlock s_obj_ki_hasira_clps;

extern "C" {
extern dCamera_c* g_camera;
}

daObjKi_Hasira_c* da_obj_ki_hasira_c_class_init()
{
    return new daObjKi_Hasira_c();
}

s32 daObjKi_Hasira_c::init_resources()
{
    BMDFile* f = dExtSimpleModel_c::load_file(rock_pillar_model_file);
    m_model.set_file(f, 1, -1);
    update_model_matrix();
    update_clsn_pos_and_rot();

    KCLFile* k = dBgW_Kc::load_file(rock_pillar_clsn_file);
    m_mesh_collider.set_file(k, m_clsn_mat, OBJ_KI_HASIRA_CLSN_SCALE, m_angle.y, s_obj_ki_hasira_clps);

    spawn(ACTOR_KI_HASIRA_DAI, 0, m_pos, 0, m_area_id, -1);
    return 1;
}

s32 daObjKi_Hasira_c::behavior()
{
    FxVec3 target_pos;
    FxVec3 crash_pos;
    FxVec3 dust_pos;

    int off_screen = (m_flags & MFLAG_OFF_SCREEN) != 0;
    if (off_screen)
        return 1;

    daPly_c* target = m_target;
    if (target != 0) {
        const FxVec3& p = target->m_pos;
        target_pos = p;
    }

    switch (m_state) {
        case STATE_WAIT_PLAYER:
            m_target = closest_player();
            if (m_target != 0) {
                if (vec3_dist(&m_pos, &target_pos) < FX32_CONST(1300)) {
                    m_state++;
                    m_turn_timer = OBJ_KI_HASIRA_BEHAVIOR_TURN_TIMER_FRAMES;
                    Audio::play_bank3(NCS_SE_SCT_PILLAR_MOVE, m_cam_space_pos);
                }
            }
            break;

        case STATE_TURN:
            if (m_target != 0) {
                s16 angle = vec3_horz_angle(&m_pos, &target_pos);
                approach_linear(m_angle.y, angle, DEG(5.625));
                if (dec_if_above0_byte(&m_turn_timer) == 0)
                    m_state++;
            }
            break;

        case STATE_TOPPLE: {
            m_fall_accel += OBJ_KI_HASIRA_FALL_ACCEL_STEP;
            m_fall_speed += m_fall_accel;
            m_angle.x += m_fall_speed;

            if (m_angle.x > OBJ_KI_HASIRA_CRASH_ANGLE) {
                crash_pos = m_pos;
                crash_pos.x += FX_MUL(FX_SinIdx((u16)m_angle.y >> 4), OBJ_KI_HASIRA_CRASH_REACH);
                crash_pos.z += FX_MUL(FX_CosIdx((u16)m_angle.y >> 4), OBJ_KI_HASIRA_CRASH_REACH);
                crash_pos.y += FX32_CONST(150);
                ParticleFx::EffectSystem::new_simple(OBJ_KI_HASIRA_CRASH_PTCL, crash_pos.x, crash_pos.y, crash_pos.z);
                dust_pos = crash_pos;
                landing_dust_at(dust_pos, true);
                g_camera->shake_from_point(&m_pos, FX32_CONST(1500));
                Audio::play_bank3(NCS_SE_SCT_BLOCK_BURST, m_cam_space_pos);
                mark_for_destruction();
            }
            break;
        }
    }

    update_model_matrix();
    if (is_clsn_in_range(0, 0) != 0)
        update_clsn_pos_and_rot();
    return 1;
}

s32 daObjKi_Hasira_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daObjKi_Hasira_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();

    rock_pillar_model_file.release();
    rock_pillar_clsn_file.release();
    return 1;
}

void daObjKi_Hasira_c::update_model_matrix()
{
    matrix4_x3_from_rotation_xyz_ext(&m_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

ModelFileRef rock_pillar_model_file(ASSET_KI_HASIRA_BMD);
CollisionFileRef rock_pillar_clsn_file(ASSET_KI_HASIRA_KCL);
