enum DAObjClockHurikoAssetId { ASSET_C2_HURIKO_BMD = 0x05b3 };

#include "game/actors/object/clock_painting_pendulum.h"
#include "engine/file/shared_file_ref.h"
#include "game/actor/spawn_params.h"
#include "audio/sound_player.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define OBJ_CLOCK_HURIKO_ACCEL 8
#define OBJ_CLOCK_HURIKO_TICK_SPEED 0x10

extern signed char g_next_sublevel;
extern ModelFile g_c2_huriko_model_file;

daObjClockHuriko_c *da_obj_clock_huriko_c_class_init() {
    return new daObjClockHuriko_c();
}

s32 daObjClockHuriko_c::init_resources() {
    BMDFile *f = dExtSimpleModel_c::load_file(g_c2_huriko_model_file);
    m_model.set_file(f, 1, -1);
    update_model_transform();
    m_ang_speed = DEG(1.40625);
    return 1;
}

s32 daObjClockHuriko_c::Behavior() {
    if (g_next_sublevel <= 0) {
        if (m_angle.z > 0) {
            m_ang_speed -= OBJ_CLOCK_HURIKO_ACCEL;
        } else {
            m_ang_speed += OBJ_CLOCK_HURIKO_ACCEL;
        }
        m_angle.z += m_ang_speed;
        s16 speed = m_ang_speed;
        if (speed == OBJ_CLOCK_HURIKO_TICK_SPEED || speed == -OBJ_CLOCK_HURIKO_TICK_SPEED) {
            Sound::play_bank3(NCS_SE_SCT_FURIKO_S, m_cam_space_pos);
        }
    }
    update_model_transform();

    return 1;
}

s32 daObjClockHuriko_c::Render() {
    m_model.Render(0);
    return 1;
}

void daObjClockHuriko_c::update_model_transform() {
    matrix4_x3_from_rotation_zxy_ext(&m_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

s32 daObjClockHuriko_c::cleanup_resources() {
    g_c2_huriko_model_file.Release();
    return 1;
}

ModelFile g_c2_huriko_model_file(ASSET_C2_HURIKO_BMD);

extern "C" SpawnInfo<daObjClockHuriko_c> g_profile_clock_huriko = {da_obj_clock_huriko_c_class_init,
                                                                   294,
                                                                   164,
                                                                   0x00000006,
                                                                   0x00064000,
                                                                   0x000fa000,
                                                                   0x00c80000,
                                                                   0x00640000};
