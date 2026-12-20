enum DAObjRcKaitendaiAssetId {
    ASSET_RC_KAITEN_BMD = 0x06a7,
    ASSET_RC_KAITEN_KCL = 0x06a8
};

#include "game/actors/platform/rainbow_rotating_platform.h"
#include "engine/file/shared_file_ref.h"

#include "engine/file/resource_spec.h"

#define OBJ_RC_KAITENDAI_VARIANT_MASK 0xff
extern CLPSBlock s_obj_rc_kaitendai_clps;

s16 s_rc_kaitendai_spin_step[2] = { 0x138 };
s16 s_rc_kaitendai_reverse_spin_step[2] = { -0x270 };

extern ResourceSpec s_rc_kaitendai_resources;

daObjRc_Kaitendai_c* da_obj_rc_kaitendai_c_class_init()
{
    return new daObjRc_Kaitendai_c();
}

s32 daObjRc_Kaitendai_c::init_resources()
{
    s16 angle = s_rc_kaitendai_spin_step[0];
    if ((create_param & OBJ_RC_KAITENDAI_VARIANT_MASK) == 1)
        angle = s_rc_kaitendai_reverse_spin_step[0];
    return init_resources_from(&s_rc_kaitendai_resources, angle);
}

s32 daObjRc_Kaitendai_c::cleanup_resources()
{
    return cleanup_resources_from(&s_rc_kaitendai_resources);
}

ModelFileRef g_rc_kaiten_model_file(ASSET_RC_KAITEN_BMD);
CollisionFileRef g_rc_kaiten_collision_file(ASSET_RC_KAITEN_KCL);

ResourceSpec s_rc_kaitendai_resources = {
    &g_rc_kaiten_model_file,
    &g_rc_kaiten_collision_file,
    &s_obj_rc_kaitendai_clps,
};
