enum DAObjKb1BillboardAssetId {
    ASSET_KB1_BALL_BMD = 0x0622
};

#include "game/actors/object/orange_ball_billboard.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/matrix_stack.h"

ModelFileRef g_kb1_ball_model_file(ASSET_KB1_BALL_BMD);

daObjKb1Billboard_c* da_obj_kb1_billboard_c_class_init()
{
    return new daObjKb1Billboard_c();
}

extern "C" SpawnInfo<daObjKb1Billboard_c> g_profile_kb1_billboard
        = { da_obj_kb1_billboard_c_class_init, 0x012d, 0x00be, 0, 0, 0x00010000, 0, 0 };

int daObjKb1Billboard_c::init_resources()
{
    BMDFile* file = dExtSimpleModel_c::load_file(g_kb1_ball_model_file);
    m_model.set_file(file, 1, -1);
    update_model_transform();
    return 1;
}

int daObjKb1Billboard_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjKb1Billboard_c::cleanup_resources()
{
    g_kb1_ball_model_file.release();
    return 1;
}

void daObjKb1Billboard_c::update_model_transform()
{
    matrix4_x3_from_rotation_y(&m_model.mat4x3, m_angle.y);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}
