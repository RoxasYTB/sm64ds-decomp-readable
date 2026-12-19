enum DAObjWcObj01AssetId {
    ASSET_WC_OBJ01_BMD = 0x06cc,
    ASSET_WC_OBJ01_KCL = 0x06cd
};

#include "game/actors/platform/wet_dry_square_raft.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/file/shared_file_ref.h"
#include "game/actor/spawn_params.h"

extern CLPSBlock s_obj_wc_obj01_clps;

extern ModelFileRef g_wc_obj01_model_file;
extern CollisionFileRef g_wc_obj01_collision_file;

DaObjFloatBoardCResources s_wc_obj01_resources = {
    &g_wc_obj01_model_file,
    &g_wc_obj01_collision_file,
    &s_obj_wc_obj01_clps,
};

daObjWcObj01_c* da_obj_wc_obj01_c_class_init();

extern "C" SpawnInfo<daObjWcObj01_c> g_profile_wc_obj01 = {
    da_obj_wc_obj01_c_class_init, 95, 271, 0x00000002, 0x00060000, 0x00300000, 0x02000000, 0x00000000
};

enum {
    RAY_START_ABOVE = 0x14000
};

daObjWcObj01_c* da_obj_wc_obj01_c_class_init()
{
    return new daObjWcObj01_c();
}

int daObjWcObj01_c::init_resources()
{
    FxVec3 start, end;
    int water_y;
    int x, y, z;

    if (init_resources_from(&s_wc_obj01_resources) != 0) {
        water_y = get_water_height_wdw();
        if (m_pos.y > water_y) {
            dBgCh_Lin line;
            x = m_pos.x;
            end.x = x;
            y = m_pos.y;
            end.y = y;
            z = m_pos.z;
            start.y = y;
            end.z = z;
            start.x = x;
            start.z = z;
            start.y = y + RAY_START_ABOVE;
            end.y = water_y;
            line.set_obj_and_line(start, end, this);
            if (line.detect_clsn() == 0) {
                m_pos.y = water_y;
            } else {
                FxVec3 hit = line.get_clsn_pos();
                m_pos.y = hit.y;
            }
        }
        m_rest_pos_x = m_pos.x;
        m_water_y = m_pos.y;
        m_rest_pos_z = m_pos.z;
        return 1;
    }
    return 0;
}

ModelFileRef g_wc_obj01_model_file(ASSET_WC_OBJ01_BMD);
CollisionFileRef g_wc_obj01_collision_file(ASSET_WC_OBJ01_KCL);
