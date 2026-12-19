enum DAObjCvShutterAssetId {
    ASSET_CV_SHUTTER_BMD = 0x05d9,
    ASSET_CV_SHUTTER_KCL = 0x05da
};

#include "game/actors/object/maze_cave_shutter.h"
#include "engine/file/shared_file_ref.h"

#include "engine/file/resource_spec.h"

extern ResourceDescriptor s_cv_shutter_resources;

daObjCvShutter_c* da_obj_cv_shutter_c_class_init()
{
    return new daObjCvShutter_c();
}

s32 daObjCvShutter_c::init_resources()
{
    return init_resources_from(&s_cv_shutter_resources);
}

s32 daObjCvShutter_c::behavior()
{
    s32 r = update_shutter();
    if (is_clsn_in_range(0, 0))
        update_clsn_pos_and_rot();
    return r;
}

s32 daObjCvShutter_c::cleanup_resources()
{
    return cleanup_resources_from(&s_cv_shutter_resources);
}

ModelFile g_cv_shutter_model_file(ASSET_CV_SHUTTER_BMD);
ClsnFile g_cv_shutter_collision_file(ASSET_CV_SHUTTER_KCL);

extern struct CLPSBlock s_obj_cv_shutter_clps;

ResourceDescriptor s_cv_shutter_resources = {
    &g_cv_shutter_model_file,
    &g_cv_shutter_collision_file,
    &s_obj_cv_shutter_clps,
};

extern "C" {
u32 s_cv_shutter_bss_tail[5];
}
