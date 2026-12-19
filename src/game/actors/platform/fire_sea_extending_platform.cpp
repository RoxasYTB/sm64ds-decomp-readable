enum DaObjKm2NobiruCAssetId {
    ASSET_KM2_NOBIRU_BMD = 0x0663,
    ASSET_KM2_NOBIRU_KCL = 0x0664
};

#include "game/game_decls.h"
#include "game/actors/platform/fire_sea_extending_platform.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/matrix_stack.h"

#define OBJ_KM2_NOBIRU_SCALE_STEP 8
#define OBJ_KM2_NOBIRU_EDGE_TOLERANCE_SHIFT 4
#pragma defer_codegen off

extern CollisionFileRef pole_lift_clsn_file;
extern ModelFileRef pole_lift_model_file;
extern CLPSBlock s_obj_km2_nobiru_clps;

daObjKm2_Nobiru_c::~daObjKm2_Nobiru_c()
{ }

void daObjKm2_Nobiru_c::update_collider_transform()
{
    matrix4_x3_from_rotation_y(&m_collider_transform, m_angle.y);
    m_collider_transform.t.x = m_pos.x;
    m_collider_transform.t.y = m_pos.y;
    m_collider_transform.t.z = m_pos.z;
}

void daObjKm2_Nobiru_c::update_model_transform()
{
    matrix4_x3_from_rotation_y(&m_model.mat4x3, m_angle.y);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

int daObjKm2_Nobiru_c::cleanup_resources()
{
    m_collider.disable();
    pole_lift_model_file.release();
    pole_lift_clsn_file.release();
    return 1;
}

void daObjKm2_Nobiru_c::on_pending_destroy()
{ }

int daObjKm2_Nobiru_c::render()
{
    FxVec3 scale;
    scale.x = FX32_ONE;

    scale.y = m_collider.get_scale_y();
    scale.z = FX32_ONE;
    m_model.render(&scale);
    return 1;
}

int daObjKm2_Nobiru_c::behavior()
{
    s32 scale_y = m_collider.get_scale_y();
    if (m_growing) {
        m_collider.set_scale_y(scale_y + OBJ_KM2_NOBIRU_SCALE_STEP);
        if (m_collider.get_scale_y() > FX32_CONST(1.0))
            m_growing = 0;
    } else {
        m_collider.set_scale_y(scale_y - OBJ_KM2_NOBIRU_SCALE_STEP);
        if (m_collider.get_scale_y() < FX32_CONST(0.5))
            m_growing = 1;
    }
    return 1;
}

int daObjKm2_Nobiru_c::init_resources()
{
    m_model.set_file(dExtSimpleModel_c::load_file(pole_lift_model_file), 1, -1);
    update_model_transform();
    update_collider_transform();

    m_collider.set_file(
            dBgW_Kc::load_file(pole_lift_clsn_file),
            m_collider_transform,
            FX32_CONST(1.0),
            m_angle.y,
            s_obj_km2_nobiru_clps
    );
    m_collider.set_edge_tolerance_shift(OBJ_KM2_NOBIRU_EDGE_TOLERANCE_SHIFT);
    m_collider.tolerant_wall_edges = true;
    m_collider.enable_for(this);
    m_growing = 1;
    return 1;
}

daObjKm2_Nobiru_c* da_obj_km2_nobiru_c_class_init()
{
    return new daObjKm2_Nobiru_c();
}

ModelFileRef pole_lift_model_file(ASSET_KM2_NOBIRU_BMD);
CollisionFileRef pole_lift_clsn_file(ASSET_KM2_NOBIRU_KCL);
