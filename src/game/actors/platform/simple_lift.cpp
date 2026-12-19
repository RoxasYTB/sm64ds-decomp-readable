enum DaObjSimpleLiftCAssetId {
    ASSET_BK_TRANSBAR_BMD = 0x059f,
    ASSET_BK_TRANSBAR_KCL = 0x05a0,
    ASSET_KM1_DERU_BMD = 0x0647,
    ASSET_KM1_DERU_KCL = 0x0648,
    ASSET_KM2_RIFT01_BMD = 0x0665,
    ASSET_KM2_RIFT01_KCL = 0x0666,
    ASSET_KM2_RIFT02_BMD = 0x0667,
    ASSET_KM2_RIFT02_KCL = 0x0668,
    ASSET_KM3_DERU01_BMD = 0x0679,
    ASSET_KM3_DERU01_KCL = 0x067a,
    ASSET_KM3_DERU02_BMD = 0x067b,
    ASSET_KM3_DERU02_KCL = 0x067c,
    ASSET_RC_RIFT01_BMD = 0x06a9,
    ASSET_RC_RIFT01_KCL = 0x06aa
};

#include "game/actors/platform/simple_lift.h"
#include "game/game_decls.h"

#define OBJ_SIMPLE_LIFT_BEHAVIOR_PAUSE_TIMER_FRAMES 15

#define OBJ_SIMPLE_LIFT_CLSN_SCALE 0x199
#define OBJ_SIMPLE_LIFT_VARIANT_KM1_DERU 0
#define OBJ_SIMPLE_LIFT_VARIANT_KM3_DERU01 1
#define OBJ_SIMPLE_LIFT_VARIANT_KM3_DERU02 2
#define OBJ_SIMPLE_LIFT_VARIANT_RC_RIFT01 3
#define OBJ_SIMPLE_LIFT_VARIANT_KM2_RIFUT01 4
#define OBJ_SIMPLE_LIFT_VARIANT_KM2_RIFUT02 5
#define OBJ_SIMPLE_LIFT_VARIANT_BK_TRANSBAR 6
extern const u16 s_simple_lift_move_timers[8] = {
    69, 80, 78, 80, 60, 150, 50, 0,
};
extern const u16 s_simple_lift_angle_offsets[8] = {
    0x4000, 0x4000, 0x4000, 0x4000, 0x0, 0xc000, 0xc000, 0x0,
};
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/math/calc.h"

enum DaObjSimpleLiftCActorId {
    ACTOR_BK_TRANSBAR = 55,
    ACTOR_RC_RIFT01 = 124,
    ACTOR_KM1_DERU = 138,
    ACTOR_KM2_RIFUT02 = 146,
    ACTOR_KM2_RIFUT01 = 147,
    ACTOR_KM3_DERU01 = 154,
    ACTOR_KM3_DERU02 = 155,
};

struct SimpleLiftAssets {
    SharedFileRef* model_file;
    SharedFileRef* clsn_file;
    CLPSBlock* clps;
};

extern SimpleLiftAssets s_simple_lift_assets[7];

extern ModelFileRef g_km1_deru_model_file;
extern CollisionFileRef g_km1_deru_collision_file;
extern ModelFileRef g_km3_deru01_model_file;
extern CollisionFileRef g_km3_deru01_collision_file;
extern ModelFileRef g_km3_deru02_model_file;
extern CollisionFileRef g_km3_deru02_collision_file;
extern ModelFileRef g_rc_rift01_model_file;
extern CollisionFileRef g_rc_rift01_collision_file;
extern ModelFileRef g_km2_rift01_model_file;
extern CollisionFileRef g_km2_rift01_collision_file;
extern ModelFileRef g_km2_rift02_model_file;
extern CollisionFileRef g_km2_rift02_collision_file;
extern ModelFileRef g_bk_transbar_model_file;
extern CollisionFileRef g_bk_transbar_collision_file;

extern CLPSBlock s_km1_deru_clps_block;
extern CLPSBlock s_km3_deru01_clps_block;
extern CLPSBlock s_km3_deru02_clps_block;
extern CLPSBlock s_rc_rift01_clps_block;
extern CLPSBlock s_km2_rift01_clps_block;
extern CLPSBlock s_km2_rift02_clps_block;
extern CLPSBlock s_bk_transbar_clps_block;

SimpleLiftAssets s_simple_lift_assets[7] = {
    { &g_km1_deru_model_file, &g_km1_deru_collision_file, &s_km1_deru_clps_block },
    { &g_km3_deru01_model_file, &g_km3_deru01_collision_file, &s_km3_deru01_clps_block },
    { &g_km3_deru02_model_file, &g_km3_deru02_collision_file, &s_km3_deru02_clps_block },
    { &g_rc_rift01_model_file, &g_rc_rift01_collision_file, &s_rc_rift01_clps_block },
    { &g_km2_rift01_model_file, &g_km2_rift01_collision_file, &s_km2_rift01_clps_block },
    { &g_km2_rift02_model_file, &g_km2_rift02_collision_file, &s_km2_rift02_clps_block },
    { &g_bk_transbar_model_file, &g_bk_transbar_collision_file, &s_bk_transbar_clps_block },
};

#pragma defer_codegen off

daObjSimpleLift_c::~daObjSimpleLift_c()
{ }

int daObjSimpleLift_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    s_simple_lift_assets[m_variant].model_file->release();
    s_simple_lift_assets[m_variant].clsn_file->release();
    return 1;
}

int daObjSimpleLift_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjSimpleLift_c::behavior()
{
    if (dec_if_above0_byte(&m_pause_timer) == 0) {
        if (dec_if_above0_short(&m_move_timer) == 0) {
            m_move_timer = s_simple_lift_move_timers[m_variant];
            m_prev_angle.y += DEG(180);
            m_pause_timer = OBJ_SIMPLE_LIFT_BEHAVIOR_PAUSE_TIMER_FRAMES;
        } else {
            update_pos(0);
        }
    }
    update_model_pos_and_rot_y();
    if (is_clsn_in_range(0, 0) != 0)
        update_clsn_pos_and_rot();
    return 1;
}

int daObjSimpleLift_c::init_resources()
{
    switch (actor_id_value) {
        case ACTOR_BK_TRANSBAR:
            m_variant = OBJ_SIMPLE_LIFT_VARIANT_BK_TRANSBAR;
            break;
        case ACTOR_RC_RIFT01:
            m_variant = OBJ_SIMPLE_LIFT_VARIANT_RC_RIFT01;
            break;
        case ACTOR_KM2_RIFUT01:
            m_variant = OBJ_SIMPLE_LIFT_VARIANT_KM2_RIFUT01;
            break;
        case ACTOR_KM3_DERU02:
            m_variant = OBJ_SIMPLE_LIFT_VARIANT_KM3_DERU02;
            break;
        case ACTOR_KM1_DERU:
            m_variant = OBJ_SIMPLE_LIFT_VARIANT_KM1_DERU;
            break;
        case ACTOR_KM3_DERU01:
            m_variant = OBJ_SIMPLE_LIFT_VARIANT_KM3_DERU01;
            break;
        case ACTOR_KM2_RIFUT02:
            m_variant = OBJ_SIMPLE_LIFT_VARIANT_KM2_RIFUT02;
            break;
    }

    void* bmd = dExtSimpleModel_c::load_file(*s_simple_lift_assets[m_variant].model_file);
    m_model.set_file((BMDFile*)bmd, 1, -1);

    m_prev_angle.y = m_angle.y + s_simple_lift_angle_offsets[m_variant];
    if (m_angle.x != 0)
        m_prev_angle.y = m_angle.y + m_angle.x;

    m_move_timer = s_simple_lift_move_timers[m_variant];
    m_horz_speed = FX32_CONST(10);
    m_base_pos.x = m_pos.x;
    m_base_pos.y = m_pos.y;
    m_base_pos.z = m_pos.z;
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    int v = m_variant;
    if (v == OBJ_SIMPLE_LIFT_VARIANT_BK_TRANSBAR) {
        KCLFile* kcl = dBgW_Kc::load_file(*s_simple_lift_assets[v].clsn_file);
        m_mesh_collider.set_file(kcl, m_clsn_mat, FX32_CONST(1.0), m_angle.y, *s_simple_lift_assets[v].clps);
    } else {
        KCLFile* kcl = dBgW_Kc::load_file(*s_simple_lift_assets[v].clsn_file);
        m_mesh_collider.set_file(
                kcl, m_clsn_mat, OBJ_SIMPLE_LIFT_CLSN_SCALE, m_angle.y, *s_simple_lift_assets[v].clps
        );
    }
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    return 1;
}

daObjSimpleLift_c* da_obj_simple_lift_c_class_init_bk_transbar()
{
    return new daObjSimpleLift_c();
}

daObjSimpleLift_c* da_obj_simple_lift_c_class_init_km2_rifut02()
{
    return new daObjSimpleLift_c();
}

daObjSimpleLift_c* da_obj_simple_lift_c_class_init_km2_rifut01()
{
    return new daObjSimpleLift_c();
}

daObjSimpleLift_c* da_obj_simple_lift_c_class_init_rc_rift01()
{
    return new daObjSimpleLift_c();
}

daObjSimpleLift_c* da_obj_simple_lift_c_class_init_km3_deru02()
{
    return new daObjSimpleLift_c();
}

daObjSimpleLift_c* da_obj_simple_lift_c_class_init_km3_deru01()
{
    return new daObjSimpleLift_c();
}

daObjSimpleLift_c* da_obj_simple_lift_c_class_init_km1_deru()
{
    return new daObjSimpleLift_c();
}

ModelFileRef g_km1_deru_model_file(ASSET_KM1_DERU_BMD);
CollisionFileRef g_km1_deru_collision_file(ASSET_KM1_DERU_KCL);
ModelFileRef g_km3_deru01_model_file(ASSET_KM3_DERU01_BMD);
CollisionFileRef g_km3_deru01_collision_file(ASSET_KM3_DERU01_KCL);
ModelFileRef g_km3_deru02_model_file(ASSET_KM3_DERU02_BMD);
CollisionFileRef g_km3_deru02_collision_file(ASSET_KM3_DERU02_KCL);
ModelFileRef g_rc_rift01_model_file(ASSET_RC_RIFT01_BMD);
CollisionFileRef g_rc_rift01_collision_file(ASSET_RC_RIFT01_KCL);
ModelFileRef g_km2_rift01_model_file(ASSET_KM2_RIFT01_BMD);
CollisionFileRef g_km2_rift01_collision_file(ASSET_KM2_RIFT01_KCL);
ModelFileRef g_km2_rift02_model_file(ASSET_KM2_RIFT02_BMD);
CollisionFileRef g_km2_rift02_collision_file(ASSET_KM2_RIFT02_KCL);
ModelFileRef g_bk_transbar_model_file(ASSET_BK_TRANSBAR_BMD);
CollisionFileRef g_bk_transbar_collision_file(ASSET_BK_TRANSBAR_KCL);
