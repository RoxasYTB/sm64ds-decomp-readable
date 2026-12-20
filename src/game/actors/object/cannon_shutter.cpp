enum DAObjCannonShutterAssetId {
    ASSET_CANNON_SHUTTER_BMD = 0x045f,
    ASSET_CANNON_SHUTTER_KCL = 0x0460
};

#include "game/actors/object/cannon_shutter.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "game/game_decls.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define OBJ_CANNON_SHUTTER_CLSN_SCALE 0x199

enum DAObjCannonShutterActorId {
    ACTOR_CANNON_SHUTTER = 14,
};

extern signed char g_current_sublevel;
extern unsigned char g_current_star_id;

extern CLPSBlock g_cannon_shutter_clps;

extern ModelFileRef g_cannon_shutter_model_file;
extern CollisionFileRef g_cannon_shutter_collision_file;

daObjCannonShutter_c* da_obj_cannon_shutter_c_class_init()
{
    return new daObjCannonShutter_c();
}

extern "C" SpawnInfo<daObjCannonShutter_c> g_profile_cannon_shutter = { da_obj_cannon_shutter_c_class_init,
                                                                        0x000e,
                                                                        0x009e,
                                                                        0x00800002,
                                                                        0x00000000,
                                                                        0x00100000,
                                                                        0x01000000,
                                                                        0x00000000 };

int daObjCannonShutter_c::init_resources()
{
    m_model.set_file(dExtSimpleModel_c::load_file(g_cannon_shutter_model_file), 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    {
        KCLFile* kcl = dBgW_Kc::load_file(g_cannon_shutter_collision_file);
        m_mesh_collider.set_file(
                kcl, m_clsn_mat, OBJ_CANNON_SHUTTER_CLSN_SCALE, m_angle.y, g_cannon_shutter_clps
        );
    }
    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    if (is_cannon_open_in_cur_level() != 0) {
        m_cannon_open = 1;
    }
    return 1;
}

int daObjCannonShutter_c::behavior()
{
    if (m_cannon_open != 0) {
        if (closest_player()->m_is_mega != 0) {
            m_pos.x = m_home_pos.x;
            m_pos.y = m_home_pos.y;
            m_pos.z = m_home_pos.z;
            if (is_clsn_in_range_on_screen(0, 0)) {
                update_model_pos_and_rot_y();
                update_clsn_pos_and_rot();
            }
        } else {
            if (m_mesh_collider.is_enabled()) {
                m_mesh_collider.disable();
            }
        }
        return 1;
    }
    if (m_opening != 0) {
        FxVec3 slide_vec;
        FxVec3 turned;
        slide_vec.x = 0;
        slide_vec.y = 0;
        slide_vec.z = 0;
        turned.x = 0;
        turned.y = 0;
        turned.z = 0;
        if (m_open_phase != 0) {
            if (m_open_phase == 1)
                slide_vec.z = FX32_CONST(2);
        } else {
            slide_vec.y = -FX32_ONE;
        }
        matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
        MTX_MultVec43(&slide_vec, &g_scratch_mtx, &turned);
        VEC_Add(&m_pos, &turned, &m_pos);
        if (vec3_dist(&m_home_pos, &m_pos) > FX32_CONST(10)) {
            m_open_phase = 1;
        }
        if (vec3_horz_dist(&m_home_pos, &m_pos) > FX32_CONST(200)) {
            daObjCannonShutter_c* other
                    = (daObjCannonShutter_c*)dActor_c::find_with_actor_id(ACTOR_CANNON_SHUTTER, 0);
            while (other != 0) {
                other->m_cannon_open = 1;
                other = (daObjCannonShutter_c*)dActor_c::find_with_actor_id(ACTOR_CANNON_SHUTTER, other);
            }
        }
        update_model_pos_and_rot_y();
    }
    if (is_clsn_in_range_on_screen(0, 0)) {
        update_clsn_pos_and_rot();
    }
    return 1;
}

int daObjCannonShutter_c::render()
{
    if (g_current_sublevel == SUBLEVEL_BOMBHEI_MAP && g_current_star_id == 1 && (create_param & 0xff) == 1)
        return 1;
    if (m_cannon_open != 0)
        return 1;
    m_model.render(0);
    return 1;
}

int daObjCannonShutter_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    g_cannon_shutter_model_file.release();
    g_cannon_shutter_collision_file.release();
    return 1;
}

void daObjCannonShutter_c::start_opening()
{
    sound_play_bank3_2_d(NCS_SE_SCT_TAIHOUCAP_OPEN);
    m_opening = 1;
}

ModelFileRef g_cannon_shutter_model_file(ASSET_CANNON_SHUTTER_BMD);
CollisionFileRef g_cannon_shutter_collision_file(ASSET_CANNON_SHUTTER_KCL);
