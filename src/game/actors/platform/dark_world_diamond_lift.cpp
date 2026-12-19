enum DAObjKm1UkishimaAssetId {
    ASSET_KM1_UKISHIMA_BMD = 0x0659,
    ASSET_KM1_UKISHIMA_KCL = 0x065a
};

#include "game/actors/platform/dark_world_diamond_lift.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/math/calc.h"
#include "game/actor/spawn_params.h"

#define OBJ_KM1_UKISHIMA_INIT_RESOURCES_TURN_TIMER_FRAMES 60
#define OBJ_KM1_UKISHIMA_BEHAVIOR_TURN_TIMER_FRAMES 60

#define OBJ_KM1_UKISHIMA_CLSN_SCALE 0x199

struct KCLFile;
struct CLPSBlock;

extern ClsnFile g_km1_ukishima_collision_file;
extern ModelFile g_km1_ukishima_model_file;

extern CLPSBlock s_obj_km1_ukishima_clps;

daObjKm1_Ukishima_c *da_obj_km1_ukishima_c_class_init() {
    return new daObjKm1_Ukishima_c();
}

s32 daObjKm1_Ukishima_c::init_resources() {
    m_model.set_file(dExtSimpleModel_c::load_file(g_km1_ukishima_model_file), 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    KCLFile *kcl = dBgW_Kc::load_file(g_km1_ukishima_collision_file);
    m_mesh_collider.set_file(kcl, m_clsn_mat, OBJ_KM1_UKISHIMA_CLSN_SCALE, m_angle.y, s_obj_km1_ukishima_clps);

    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_velocity);

    m_prev_angle.y = m_angle.y;
    m_horz_speed = FX32_CONST(10);
    m_turn_timer = OBJ_KM1_UKISHIMA_INIT_RESOURCES_TURN_TIMER_FRAMES;
    return 1;
}

s32 daObjKm1_Ukishima_c::Behavior() {
    if (!dec_if_above0_byte(&m_turn_timer)) {
        m_turn_timer = OBJ_KM1_UKISHIMA_BEHAVIOR_TURN_TIMER_FRAMES;

        m_prev_angle.y += DEG(90);
    }

    update_pos(0);
    update_model_pos_and_rot_y();
    if (is_clsn_in_range(0, 0))
        update_clsn_pos_and_rot();

    return 1;
}

s32 daObjKm1_Ukishima_c::Render() {
    m_model.Render(0);
    return 1;
}

s32 daObjKm1_Ukishima_c::cleanup_resources() {
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();

    g_km1_ukishima_model_file.Release();
    g_km1_ukishima_collision_file.Release();
    return 1;
}

ModelFile g_km1_ukishima_model_file(ASSET_KM1_UKISHIMA_BMD);
ClsnFile g_km1_ukishima_collision_file(ASSET_KM1_UKISHIMA_KCL);

extern "C" SpawnInfo<daObjKm1_Ukishima_c> g_profile_km1_ukishima = {da_obj_km1_ukishima_c_class_init,
                                                                    135,
                                                                    176,
                                                                    0x00000002,
                                                                    0x00000000,
                                                                    0x00300000,
                                                                    0x01000000,
                                                                    0x00000000};
