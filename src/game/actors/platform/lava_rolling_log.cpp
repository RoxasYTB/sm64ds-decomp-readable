#include "game/actor/spawn_params.h"
#include "game/actor/actor_decls.h"
#include "game/actor/actor_base_decls.h"
#include "game/actor/platform_decls.h"
#include "engine/collision/hitbox_actor_decls.h"
#include "game/game_decls.h"

#include "game/actors/platform/lava_rolling_log.h"
#include "engine/file/shared_file_ref.h"
#include "engine/file/resource_spec.h"

extern CLPSBlock s_fl_maruta_clps_block;
extern "C" const int s_fl_maruta_max_roll_distance[];
extern "C" const ResourceDescriptor s_fl_maruta_resources;

#pragma defer_codegen off

daObjFlMaruta_c::~daObjFlMaruta_c()
{
}

int daObjFlMaruta_c::cleanup_resources()
{
    return this->cleanup_resources_from((ResourceDescriptor *)&s_fl_maruta_resources);
}

int daObjFlMaruta_c::Behavior()
{
    m_mesh_collider.set_clip_radius(FX32_CONST(1280));
    return this->update_rolling(s_fl_maruta_max_roll_distance) & 0xff;
}

int daObjFlMaruta_c::init_resources()
{
    return this->init_resources_from((ResourceDescriptor *)&s_fl_maruta_resources);
}

daObjFlMaruta_c *da_obj_fl_maruta_c_class_init(void) {
    return new daObjFlMaruta_c;
}

enum DaObjFlMarutaCAssetId {
    ASSET_FL_LOG_BMD = 0x05fb,
    ASSET_FL_LOG_KCL = 0x05fc
};

ModelFile g_fl_log_model_file(ASSET_FL_LOG_BMD);
ClsnFile g_fl_log_collision_file(ASSET_FL_LOG_KCL);
extern "C" {
extern const int s_fl_maruta_max_roll_distance[1] = {0x7d0000};
extern const ResourceDescriptor s_fl_maruta_resources = {&g_fl_log_model_file, &g_fl_log_collision_file,
                                                       &s_fl_maruta_clps_block};
}

extern "C" SpawnInfo<daObjFlMaruta_c> g_profile_fl_maruta = {
    da_obj_fl_maruta_c_class_init, 70, 278, 0x00000002, 0x00000000, 0x00500000, 0x02000000, 0x00000000};
