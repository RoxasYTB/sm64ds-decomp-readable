enum DaObjCtKaitendaiCAssetId {
    ASSET_CT_MECHA_OBJ06_BMD = 0x05c4,
    ASSET_CT_MECHA_OBJ06_KCL = 0x05c5,
    ASSET_CT_MECHA_OBJ07_BMD = 0x05c6,
    ASSET_CT_MECHA_OBJ07_KCL = 0x05c7
};

#include "game/game_common.h"
#include "game/actors/platform/clockwork_turntable.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"

#define OBJ_CT_KAITENDAI_SHADOW_ALPHA 15
#define OBJ_CT_KAITENDAI_CLSN_SCALE 0x199
#define OBJ_CT_KAITENDAI_TURN_STEP 0x32
#define OBJ_CT_KAITENDAI_RAND_STEPS 7
#define OBJ_CT_KAITENDAI_RAND_STEP_SIZE 0xc8
#define OBJ_CT_KAITENDAI_SHADOW_Y FX32_CONST(50)

#define CLOCK_SETTING_SLOW 0
#define CLOCK_SETTING_FAST 1
#define CLOCK_SETTING_RANDOM 2
#define CLOCK_SETTING_STOPPED 3

enum DaObjCtKaitendaiCActorId {
    ACTOR_CT_MECHA06 = 114,
    ACTOR_CT_MECHA07 = 115,
};

struct CLPSBlock;

struct KaitendaiResources {
    SharedFileRef* model;
    SharedFileRef* collision;
    CLPSBlock* clps;
};

typedef char KaitendaiResourcesSizeMustBe0x0c[sizeof(KaitendaiResources) == 0x0c ? 1 : -1];

extern u8 g_level_entry_band;
s16 s_ttc_cog_normal_speeds[2] = {
    200,
    400,
};
extern KaitendaiResources s_ct_kaitendai_resources[];

daObjCtKaitendai_c* da_obj_ct_kaitendai_c_class_init_ct_mecha06()
{
    return new daObjCtKaitendai_c();
}

daObjCtKaitendai_c* da_obj_ct_kaitendai_c_class_init_ct_mecha07()
{
    return new daObjCtKaitendai_c();
}

int daObjCtKaitendai_c::init_resources()
{
    FxVec3 pos;

    if (actor_id_value != ACTOR_CT_MECHA06) {
        if (actor_id_value == ACTOR_CT_MECHA07)
            m_variant = 1;
    } else {
        m_variant = 0;
    }

    m_model.set_file(dExtSimpleModel_c::load_file(*s_ct_kaitendai_resources[m_variant].model), 1, -1);

    m_shadow_model.init_cylinder();
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    m_mesh_collider.set_file(
            dBgW_Kc::load_file(*s_ct_kaitendai_resources[m_variant].collision),
            m_clsn_mat,
            OBJ_CT_KAITENDAI_CLSN_SCALE,
            m_angle.y,
            *s_ct_kaitendai_resources[m_variant].clps
    );

    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_and_angs);

    pos.x = m_pos.x;
    pos.y = m_pos.y;
    pos.z = m_pos.z;
    pos.y = pos.y - FX32_CONST(10);

    {
        dBgCh_Gnd ground;

        ground.set_obj_and_pos(pos, 0);
        m_ground_y = pos.y;
        if (ground.detect_clsn() != 0)
            m_ground_y = ground.clsn_y;
    }

    return 1;
}

int daObjCtKaitendai_c::behavior()
{
    switch (g_level_entry_band) {
        case CLOCK_SETTING_SLOW:
        case CLOCK_SETTING_FAST:
            m_prev_angle.z = s_ttc_cog_normal_speeds[g_level_entry_band];
            break;

        case CLOCK_SETTING_RANDOM:
            if (approach_linear(m_prev_angle.z, m_prev_angle.x, OBJ_CT_KAITENDAI_TURN_STEP) != 0) {
                u16 roll = ((u32)random_int_internal(&g_actor_rng.value) >> 16);

                m_prev_angle.x = ((roll % OBJ_CT_KAITENDAI_RAND_STEPS) * OBJ_CT_KAITENDAI_RAND_STEP_SIZE);
                if (roll >= DEG(179.995)) {
                    m_prev_angle.x *= -1;
                }
            }
            break;

        case CLOCK_SETTING_STOPPED:
            m_prev_angle.z = 0;
            break;
    }

    m_prev_angle.y += m_prev_angle.z;
    m_angle.y = m_prev_angle.y;

    update_model_pos_and_rot_y();
    update_shadow();

    if (is_clsn_in_range(0, 0) != 0)
        update_clsn_pos_and_rot();

    return 1;
}

int daObjCtKaitendai_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjCtKaitendai_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    s_ct_kaitendai_resources[m_variant].model->release();
    s_ct_kaitendai_resources[m_variant].collision->release();
    return 1;
}

void daObjCtKaitendai_c::update_shadow()
{
    m_shadow_mat = m_model.mat4x3;
    m_shadow_mat.t.y = (m_ground_y + OBJ_CT_KAITENDAI_SHADOW_Y) >> 3;
    drop_shadow_rad_height(
            m_shadow_model, m_shadow_mat, FX32_CONST(600), FX32_CONST(200), OBJ_CT_KAITENDAI_SHADOW_ALPHA
    );
}

ModelFileRef g_ct_mecha_obj06_model_file(ASSET_CT_MECHA_OBJ06_BMD);
ModelFileRef g_ct_mecha_obj07_model_file(ASSET_CT_MECHA_OBJ07_BMD);
CollisionFileRef g_ct_mecha_obj06_collision_file(ASSET_CT_MECHA_OBJ06_KCL);
CollisionFileRef g_ct_mecha_obj07_collision_file(ASSET_CT_MECHA_OBJ07_KCL);
