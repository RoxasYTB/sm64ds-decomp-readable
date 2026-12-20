enum DaObjWlKoopaShutterCAssetId {
    ASSET_WL_KUPA_SHUTTER_BMD = 0x06d9,
    ASSET_WL_KUPA_SHUTTER_KCL = 0x06da
};

#include "engine/collision/surface_params.h"
#include "game/actor/spawn_params.h"
#include "game/actors/object/docks_bowser_shutter.h"
#include "engine/file/shared_file_ref.h"
#include "engine/save/save_section.h"

#define OBJ_WL_KOOPA_SHUTTER_CLSN_SCALE 0x199
#define OBJ_WL_KOOPA_SHUTTER_SAVE_FLAGS 0x204

extern ModelFileRef bowser_shutter_model_file;
extern CollisionFileRef bowser_shutter_clsn_file;

extern CLPSBlock s_obj_wl_koopa_shutter_clps;

#pragma defer_codegen off

daObjWlKoopaShutter_c::~daObjWlKoopaShutter_c()
{ }

s32 daObjWlKoopaShutter_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    bowser_shutter_model_file.release();
    bowser_shutter_clsn_file.release();
    return 1;
}

s32 daObjWlKoopaShutter_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daObjWlKoopaShutter_c::behavior()
{
    return 1;
}

s32 daObjWlKoopaShutter_c::init_resources()
{
    BMDFile* m = dExtSimpleModel_c::load_file(bowser_shutter_model_file);
    m_model.set_file(m, 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    {
        KCLFile* k = dBgW_Kc::load_file(bowser_shutter_clsn_file);
        m_mesh_collider.set_file(
                k, m_clsn_mat, OBJ_WL_KOOPA_SHUTTER_CLSN_SCALE, m_angle.y, s_obj_wl_koopa_shutter_clps
        );
    }
    if (g_save_block.file.file_flags & OBJ_WL_KOOPA_SHUTTER_SAVE_FLAGS)
        return 0;
    m_mesh_collider.enable_for(this);
    return 1;
}

daObjWlKoopaShutter_c* da_obj_wl_koopa_shutter_c_class_init()
{
    return new daObjWlKoopaShutter_c();
}

ModelFileRef bowser_shutter_model_file(ASSET_WL_KUPA_SHUTTER_BMD);
CollisionFileRef bowser_shutter_clsn_file(ASSET_WL_KUPA_SHUTTER_KCL);

extern "C" SpawnInfo<daObjWlKoopaShutter_c> g_profile_wl_koopa_shutter = {
    da_obj_wl_koopa_shutter_c_class_init, 91, 252, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000
};
