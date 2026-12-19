enum DAObjWcObj06AssetId {
    ASSET_WC_OBJ06_BMD = 0x06d5,
    ASSET_WC_OBJ06_KCL = 0x06d6
};

#include "game/actors/platform/wet_dry_long_raft.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/file/shared_file_ref.h"

extern ModelFileRef g_wc_obj06_model_file;
extern CollisionFileRef g_wc_obj06_collision_file;

extern CLPSBlock s_obj_wc_obj06_clps;

DaObjFloatBoardCResources s_wc_obj06_resources = {
    &g_wc_obj06_model_file,
    &g_wc_obj06_collision_file,
    &s_obj_wc_obj06_clps,
};

enum {
    RAY_START_ABOVE = 0x14000
};

daObjWcObj06_c* da_obj_wc_obj06_c_class_init()
{
    return new daObjWcObj06_c();
}

int daObjWcObj06_c::init_resources()
{
    FxVec3 start, end;
    int water_y;
    int x, y, z;

    if (init_resources_from(&s_wc_obj06_resources) != 0) {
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

ModelFileRef g_wc_obj06_model_file(ASSET_WC_OBJ06_BMD);
CollisionFileRef g_wc_obj06_collision_file(ASSET_WC_OBJ06_KCL);
