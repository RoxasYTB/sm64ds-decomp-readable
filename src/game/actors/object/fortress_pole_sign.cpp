enum DAObjBkBillboardAssetId {
    ASSET_BK_BILLBORD_BMD = 0x0588
};

#include "game/actors/object/fortress_pole_sign.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/matrix_stack.h"

extern ModelFileRef g_bk_billbord_model_file;

daObjBkBillboard_c* da_obj_bk_billboard_c_class_init()
{
    return new daObjBkBillboard_c();
}

s32 daObjBkBillboard_c::init_resources()
{
    BMDFile* file = dExtSimpleModel_c::load_file(g_bk_billbord_model_file);
    m_model.set_file(file, 1, -1);
    update_model_matrix();
    return 1;
}

s32 daObjBkBillboard_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daObjBkBillboard_c::cleanup_resources()
{
    g_bk_billbord_model_file.release();
    return 1;
}

void daObjBkBillboard_c::update_model_matrix()
{
    matrix4_x3_from_rotation_y(&m_model.mat4x3, m_angle.y);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

ModelFileRef g_bk_billbord_model_file(ASSET_BK_BILLBORD_BMD);
