enum DaObjFlUkiyukaCAssetId {
    ASSET_FL_SHISO_BMD = 0x0610,
    ASSET_FL_SHISO_KCL = 0x0611,
    ASSET_FL_UKI_YUKA_BMD = 0x0614,
    ASSET_FL_UKI_YUKA_KCL = 0x0615
};

#include "game/actor/spawn_params.h"
#include "game/actors/platform/lava_floating_floor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"

enum DaObjFlUkiyukaCActorId {
    ACTOR_FL_UKIYUKA = 75,
    ACTOR_FL_UKIYUKA_L = 76,
};

extern "C" daObjUkiyuka_c::ResourceSet s_fl_ukiyuka_resources[];
extern CLPSBlock s_fl_uki_yuka_clps_block;
extern CLPSBlock s_fl_shiso_clps_block;

#pragma defer_codegen off

daObjFl_Ukiyuka_c::~daObjFl_Ukiyuka_c()
{ }

int daObjFl_Ukiyuka_c::cleanup_resources()
{
    return cleanup_resources_from(&s_fl_ukiyuka_resources[m_variant]);
}

enum {
    BOB_AMPLITUDE = 0x1051
};

int daObjFl_Ukiyuka_c::init_resources()
{
    switch (actor_id_value) {
        case ACTOR_FL_UKIYUKA:
            m_variant = 0;
            m_mesh_collider.set_clip_radius(FX32_CONST(1616));
            break;
        case ACTOR_FL_UKIYUKA_L:
            m_variant = 1;
            m_mesh_collider.set_clip_radius(FX32_CONST(4096));
            break;
    }
    return init_resources_from(&s_fl_ukiyuka_resources[m_variant], BOB_AMPLITUDE);
}

ModelFileRef g_fl_uki_yuka_model_file(ASSET_FL_UKI_YUKA_BMD);
CollisionFileRef g_fl_uki_yuka_collision_file(ASSET_FL_UKI_YUKA_KCL);
ModelFileRef gda_obj_fl_ukiyuka_fl_shiso_model_file(ASSET_FL_SHISO_BMD);
CollisionFileRef gda_obj_fl_ukiyuka_fl_shiso_collision_file(ASSET_FL_SHISO_KCL);

daObjUkiyuka_c::ResourceSet s_fl_ukiyuka_resources[2] = {
    { &g_fl_uki_yuka_model_file, &g_fl_uki_yuka_collision_file, &s_fl_uki_yuka_clps_block },
    { &gda_obj_fl_ukiyuka_fl_shiso_model_file,
      &gda_obj_fl_ukiyuka_fl_shiso_collision_file,
      &s_fl_shiso_clps_block },
};

daObjFl_Ukiyuka_c* da_obj_fl_ukiyuka_c_class_init_fl_ukiyuka_l(void)
{
    return new daObjFl_Ukiyuka_c;
}

daObjFl_Ukiyuka_c* da_obj_fl_ukiyuka_c_class_init_fl_ukiyuka(void)
{
    return new daObjFl_Ukiyuka_c;
}

extern "C" SpawnInfo<daObjFl_Ukiyuka_c> g_profile_fl_ukiyuka = { da_obj_fl_ukiyuka_c_class_init_fl_ukiyuka,
                                                                 75,
                                                                 283,
                                                                 0x00000002,
                                                                 0x00000000,
                                                                 0x00650000,
                                                                 0x02000000,
                                                                 0x00000000 };

extern "C" SpawnInfo<daObjFl_Ukiyuka_c> g_profile_fl_ukiyuka_l
        = { da_obj_fl_ukiyuka_c_class_init_fl_ukiyuka_l,
            76,
            284,
            0x00000002,
            0x00000000,
            0x01000000,
            0x02000000,
            0x00000000 };
