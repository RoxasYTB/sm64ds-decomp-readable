enum DAObjWakameAssetId {
    ASSET_OBJ_WAKAME_BMD = 0x0495,
    ASSET_OBJ_WAKAME_WAIT_BCA = 0x0496
};

#include "game/actors/object/seaweed.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/matrix_stack.h"

extern ModelFileRef g_obj_wakame_model_file;
extern AnimationFileRef g_obj_wakame_wait_animation_file;

daObjWakame_c* da_obj_wakame_c_class_init(void)
{
    return new daObjWakame_c();
}

extern "C" SpawnInfo<daObjWakame_c> g_profile_wakame = {
    da_obj_wakame_c_class_init, 0x0128, 0x00a9, 0x00000003, 0x00060000, 0x00150000, 0x02000000, 0,
};

s32 daObjWakame_c::init_resources()
{
    BMDFile* m = dExtSimpleModel_c::load_file(g_obj_wakame_model_file);
    m_anm_model.set_file(m, 1, -1);
    BCAFile* a = dExtFrameCtrl_c::load_file(g_obj_wakame_wait_animation_file);
    m_anm_model.set_anim(a, ANIM_LOOP, FX32_ONE, 0);
    update_model_transform();
    return 1;
}

s32 daObjWakame_c::behavior()
{
    m_anm_model.advance();
    return 1;
}

s32 daObjWakame_c::render()
{
    m_anm_model.render(0);
    return 1;
}

s32 daObjWakame_c::cleanup_resources()
{
    g_obj_wakame_model_file.release();
    g_obj_wakame_wait_animation_file.release();
    return 1;
}

void daObjWakame_c::update_model_transform()
{
    matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = m_pos.y >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;
}

ModelFileRef g_obj_wakame_model_file(ASSET_OBJ_WAKAME_BMD);
AnimationFileRef g_obj_wakame_wait_animation_file(ASSET_OBJ_WAKAME_WAIT_BCA);
