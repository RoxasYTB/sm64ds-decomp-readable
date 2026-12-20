#include "game/game_common.h"
#include "game/game_mode.h"
#include "engine/collision/surface_params.h"
#include "game/actors/object/castle_moat_water.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/save/save_section.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "game/actor/spawn_params.h"

#define OBJ_MC_WATER_MODEL_ARG_B 0x14
#define OBJ_MC_WATER_NUM_WATERFALLS 7
enum DaObjMcWaterCActorId {
    ACTOR_WATERFALL = 197,
};

struct BMDFile;
struct KCLFile;

extern unsigned char g_game_mode;
extern int g_water_height;

extern BTAFile s_obj_mc_water_tex_anim;
extern CLPSBlock s_obj_mc_water_clps;

enum DaObjMcWaterCAssetId {
    ASSET_MC_WATER_BMD = 0x0693,
    ASSET_MC_WATER_KCL = 0x0694
};

ModelFileRef g_mc_water_model_file(ASSET_MC_WATER_BMD);
CollisionFileRef g_mc_water_collision_file(ASSET_MC_WATER_KCL);

FxVec3 s_mc_water_waterfall_positions[7] = {
    FxVec3(-0x16b2000, -0x5a000, -0x9f6000),  FxVec3(-0x15e0000, -0x5a000, -0xad2000),
    FxVec3(-0x1540000, -0x5a000, -0xbc2000),  FxVec3(-0x14aa000, -0x5a000, -0xcbc000),
    FxVec3(-0x1450000, -0x5a000, -0xdca000),  FxVec3(-0x141e000, -0x5a000, -0xeec000),
    FxVec3(-0x141e000, -0x5a000, -0x100e000),
};

FxVec3 s_mc_water_lowered_waterfall_positions[7] = {
    FxVec3(-0x152c000, -0x320000, -0x97e000), FxVec3(-0x1450000, -0x320000, -0xa46000),
    FxVec3(-0x13a6000, -0x320000, -0xb2c000), FxVec3(-0x1324000, -0x320000, -0xc30000),
    FxVec3(-0x12ac000, -0x320000, -0xd34000), FxVec3(-0x12ac000, -0x320000, -0xda2000),
    FxVec3(-0x1298000, -0x320000, -0xe56000),
};

FxVec3 s_mc_water_vs_waterfall_positions[7] = {
    FxVec3(-0x14d2000, -0x42e000, -0x960000), FxVec3(-0x140a000, -0x42e000, -0xa32000),
    FxVec3(-0x136a000, -0x42e000, -0xb18000), FxVec3(-0x12f2000, -0x42e000, -0xc12000),
    FxVec3(-0x1284000, -0x42e000, -0xd0c000), FxVec3(-0x1266000, -0x42e000, -0xe1a000),
    FxVec3(-0x128e000, -0x42e000, -0xf32000),
};

daObjMcWater_c* da_obj_mc_water_c_class_init()
{
    return new daObjMcWater_c();
}

static inline int IsVsMode(void)
{
    return g_game_mode == GAME_MODE_VS;
}

int daObjMcWater_c::init_resources()
{
    if (!IsVsMode()) {
        if (g_save_block.file.event_flags & FILE_EVENT_BASEMENT_WATER_DRAINED) {
            m_pos.y = -FX32_CONST(700);
        }
    }
    {
        BMDFile* bmd = dExtSimpleModel_c::load_file(g_mc_water_model_file);
        m_model.set_file(bmd, 1, OBJ_MC_WATER_MODEL_ARG_B);
    }
    dExtAnmTexSRT_c::prepare(*(BMDFile*)g_mc_water_model_file.file_ptr, s_obj_mc_water_tex_anim);
    m_tex_transformer.set_file(s_obj_mc_water_tex_anim, ANIM_LOOP, FX32_ONE, 0);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    {
        KCLFile* kcl = dBgW_Kc::load_file(g_mc_water_collision_file);
        m_mesh_collider.set_file(kcl, m_clsn_mat, FX32_CONST(1.0), m_angle.y, s_obj_mc_water_clps);
    }
    m_mesh_collider.enable_for(this);
    {
        int v = m_pos.y - FX32_CONST(100);
        if (g_water_height > v)
            g_water_height = v;
    }
    spawn_waterfalls();
    return 1;
}

int daObjMcWater_c::behavior()
{
    m_tex_transformer.speed = FX32_ONE;
    m_tex_transformer.advance();
    return 1;
}

int daObjMcWater_c::render()
{
    m_tex_transformer.refresh_frame(m_model.data);
    m_model.render(0);
    return 1;
}

int daObjMcWater_c::cleanup_resources()
{
    g_mc_water_model_file.release();
    g_mc_water_collision_file.release();
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    return 1;
}

void daObjMcWater_c::spawn_waterfalls()
{
    FxVec3* vec;
    int i;
    if (IsVsMode()) {
        if (m_pos.x > 0)
            return;
        vec = s_mc_water_vs_waterfall_positions;
    } else {
        vec = (g_save_block.file.event_flags & FILE_EVENT_BASEMENT_WATER_DRAINED)
                ? s_mc_water_lowered_waterfall_positions
                : s_mc_water_waterfall_positions;
    }
    for (i = 0; i < OBJ_MC_WATER_NUM_WATERFALLS; i++) {
        dActor_c::spawn(ACTOR_WATERFALL, 0, vec[i], 0, m_area_id, -1);
    }
}

extern "C" SpawnInfo<daObjMcWater_c> g_profile_mc_water = {
    da_obj_mc_water_c_class_init, 338, 338, 0x00000000, 0x00000000, 0x00320000, 0x01f40000, 0x00050000
};
