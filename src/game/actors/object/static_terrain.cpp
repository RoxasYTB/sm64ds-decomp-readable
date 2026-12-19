enum DaObjSimpleBgCAssetId {
    ASSET_OBJ_DOKAN_BMD = 0x0461,
    ASSET_OBJ_DOKAN_KCL = 0x0462,
    ASSET_BK_TOWER_BMD = 0x059d,
    ASSET_BK_TOWER_KCL = 0x059e,
    ASSET_KI_HASIRA_DAI_BMD = 0x063f,
    ASSET_KI_HASIRA_DAI_KCL = 0x0640,
    ASSET_KI_IWA_BMD = 0x0643,
    ASSET_KI_IWA_KCL = 0x0644,
    ASSET_MC_DODAI_BMD = 0x068b,
    ASSET_MC_DODAI_KCL = 0x068c,
    ASSET_MC_HAZAD_BMD = 0x068f,
    ASSET_MC_HAZAD_KCL = 0x0690
};

#include "game/game_decls.h"
#include "game/actors/object/static_terrain.h"
#include "engine/file/shared_file_ref.h"
#include "game/stage/area_ids.h"

#define OBJ_SIMPLE_BG_CLSN_SCALE 0x199
#define OBJ_SIMPLE_BG_VARIANT_KI_IWA 0
#define OBJ_SIMPLE_BG_VARIANT_KI_HASIRA_DAI 1
#define OBJ_SIMPLE_BG_VARIANT_BK_TOWER 2
#define OBJ_SIMPLE_BG_VARIANT_DOKAN 3
#define OBJ_SIMPLE_BG_VARIANT_MC_DODAI 4
#define OBJ_SIMPLE_BG_VARIANT_MC_HAZAD 5

enum DaObjSimpleBgCActorId {
    ACTOR_BK_TOWER = 49,
    ACTOR_KI_HASIRA_DAI = 59,
    ACTOR_KI_IWA = 61,
    ACTOR_DOKAN = 298,
    ACTOR_MC_DODAI = 340,
    ACTOR_MC_HAZAD = 341,
};

struct SimpleBgAssets {
    SharedFileRef* model_file;
    SharedFileRef* clsn_file;
    CLPSBlock* clps;
};
typedef char SimpleBgAssetsSizeMustBe0xc[sizeof(SimpleBgAssets) == 0xc ? 1 : -1];

extern SimpleBgAssets s_simple_bg_assets[6];

extern "C" {
extern struct CLPSBlock s_ki_iwa_clps_block;
extern struct CLPSBlock s_ki_hasira_dai_clps_block;
extern struct CLPSBlock s_bk_tower_clps_block;
extern struct CLPSBlock g_obj_dokan_clps;
extern struct CLPSBlock s_mc_dodai_clps_block;
extern struct CLPSBlock s_mc_hazad_clps_block;
}
extern s8 g_current_sublevel;
extern u8 g_current_star_id;
extern u8 g_game_mode;

int is_star_collected_in_cur_level(int star_id);

static inline int is_bk_tower(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_BK_TOWER;
}

static inline int is_game_mode(int mode)
{
    return g_game_mode == mode;
}

#pragma defer_codegen off

daObjSimpleBg_c::~daObjSimpleBg_c()
{ }

int daObjSimpleBg_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    s_simple_bg_assets[m_variant].model_file->release();
    s_simple_bg_assets[m_variant].clsn_file->release();
    return 1;
}

int daObjSimpleBg_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjSimpleBg_c::behavior()
{
    int range = 0;
    switch (actor_id_value) {
        case ACTOR_BK_TOWER:
            range = FX32_CONST(2304);
            break;
        case ACTOR_KI_HASIRA_DAI:
            range = FX32_CONST(1536);
            break;
        case ACTOR_KI_IWA:
            range = FX32_CONST(1536);
            break;
        case ACTOR_DOKAN:
            range = FX32_CONST(1536);
            break;
        case ACTOR_MC_DODAI:
            range = FX32_CONST(768);
            break;
        case ACTOR_MC_HAZAD:
            range = FX32_CONST(768);
            break;
    }
    if (is_game_mode(1)) {
        if (!m_mesh_collider.is_enabled())
            m_mesh_collider.enable_for(this);
    } else {
        is_clsn_in_range_on_screen(range, 0);
    }
    return 1;
}

int daObjSimpleBg_c::init_resources()
{
    u16 id = actor_id_value;
    u8 idx;

    switch (id) {
        case ACTOR_BK_TOWER:
            m_variant = OBJ_SIMPLE_BG_VARIANT_BK_TOWER;
            break;
        case ACTOR_KI_HASIRA_DAI:
            m_variant = OBJ_SIMPLE_BG_VARIANT_KI_HASIRA_DAI;
            break;
        case ACTOR_KI_IWA:
            m_variant = OBJ_SIMPLE_BG_VARIANT_KI_IWA;
            break;
        case ACTOR_DOKAN:
            m_variant = OBJ_SIMPLE_BG_VARIANT_DOKAN;
            break;
        case ACTOR_MC_DODAI:
            m_variant = OBJ_SIMPLE_BG_VARIANT_MC_DODAI;
            break;
        case ACTOR_MC_HAZAD:
            m_variant = OBJ_SIMPLE_BG_VARIANT_MC_HAZAD;
            break;
    }

    idx = m_variant;
    m_model.set_file(dExtSimpleModel_c::load_file(*s_simple_bg_assets[idx].model_file), 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    idx = m_variant;
    if (idx == OBJ_SIMPLE_BG_VARIANT_KI_IWA || idx == OBJ_SIMPLE_BG_VARIANT_BK_TOWER) {
        KCLFile* kcl = dBgW_Kc::load_file(*s_simple_bg_assets[idx].clsn_file);
        m_mesh_collider.set_file(kcl, m_clsn_mat, FX32_CONST(1.0), m_angle.y, *s_simple_bg_assets[idx].clps);
    } else {
        KCLFile* kcl = dBgW_Kc::load_file(*s_simple_bg_assets[idx].clsn_file);
        m_mesh_collider.set_file(
                kcl, m_clsn_mat, OBJ_SIMPLE_BG_CLSN_SCALE, m_angle.y, *s_simple_bg_assets[idx].clps
        );
    }

    if (is_bk_tower(this) && g_current_sublevel == SUBLEVEL_BATTAN_KING_MAP) {
        if (g_current_star_id == 1 || is_star_collected_in_cur_level(1) == 0) {
            if (m_pos.y >= FX32_CONST(3500))
                return 0;
        }
    }
    return 1;
}

daObjSimpleBg_c* da_obj_simple_bg_c_class_init_mc_hazad()
{
    return new daObjSimpleBg_c();
}

daObjSimpleBg_c* da_obj_simple_bg_c_class_init_mc_dodai()
{
    return new daObjSimpleBg_c();
}

daObjSimpleBg_c* da_obj_simple_bg_c_class_init_dokan()
{
    return new daObjSimpleBg_c();
}

daObjSimpleBg_c* da_obj_simple_bg_c_class_init_bk_tower()
{
    return new daObjSimpleBg_c();
}

daObjSimpleBg_c* da_obj_simple_bg_c_class_init_ki_hasira_dai()
{
    return new daObjSimpleBg_c();
}

daObjSimpleBg_c* da_obj_simple_bg_c_class_init_ki_iwa()
{
    return new daObjSimpleBg_c();
}

ModelFileRef g_ki_iwa_model_file(ASSET_KI_IWA_BMD);
ModelFileRef g_ki_hasira_dai_model_file(ASSET_KI_HASIRA_DAI_BMD);
ModelFileRef g_bk_tower_model_file(ASSET_BK_TOWER_BMD);
ModelFileRef gda_obj_simple_bg_obj_dokan_model_file(ASSET_OBJ_DOKAN_BMD);
ModelFileRef g_mc_dodai_model_file(ASSET_MC_DODAI_BMD);
ModelFileRef g_mc_hazad_model_file(ASSET_MC_HAZAD_BMD);
CollisionFileRef g_ki_iwa_collision_file(ASSET_KI_IWA_KCL);
CollisionFileRef g_ki_hasira_dai_collision_file(ASSET_KI_HASIRA_DAI_KCL);
CollisionFileRef g_bk_tower_collision_file(ASSET_BK_TOWER_KCL);
CollisionFileRef g_obj_dokan_collision_file(ASSET_OBJ_DOKAN_KCL);
CollisionFileRef g_mc_dodai_collision_file(ASSET_MC_DODAI_KCL);
CollisionFileRef g_mc_hazad_collision_file(ASSET_MC_HAZAD_KCL);

SimpleBgAssets s_simple_bg_assets[6] = {
    { &g_ki_iwa_model_file, &g_ki_iwa_collision_file, &s_ki_iwa_clps_block },
    { &g_ki_hasira_dai_model_file, &g_ki_hasira_dai_collision_file, &s_ki_hasira_dai_clps_block },
    { &g_bk_tower_model_file, &g_bk_tower_collision_file, &s_bk_tower_clps_block },
    { &gda_obj_simple_bg_obj_dokan_model_file, &g_obj_dokan_collision_file, &g_obj_dokan_clps },
    { &g_mc_dodai_model_file, &g_mc_dodai_collision_file, &s_mc_dodai_clps_block },
    { &g_mc_hazad_model_file, &g_mc_hazad_collision_file, &s_mc_hazad_clps_block },
};
