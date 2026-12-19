enum DaObjCtRotateBlockCAssetId {
    ASSET_CT_MECHA_OBJ01_BMD = 0x05b6,
    ASSET_CT_MECHA_OBJ01_KCL = 0x05b7,
    ASSET_CT_MECHA_OBJ01A_BMD = 0x05b8,
    ASSET_CT_MECHA_OBJ02_BMD = 0x05b9,
    ASSET_CT_MECHA_OBJ02_KCL = 0x05ba,
    ASSET_CT_MECHA_OBJ02A_BMD = 0x05bb
};

#include "game/game_decls.h"

#define OBJ_CT_ROTATE_BLOCK_BEHAVIOR_WAIT_TIMER_FRAMES 6

#define OBJ_CT_ROTATE_BLOCK_CLSN_SCALE 0x199
u8 s_ttc_rotating_solid_initial_delays[4] = {
    120,
    40,
    0,
    0,
};
s16 s_ct_rotate_block_turn_steps[2] = {
    0x4000,
    0x5555,
};
#include "game/actors/platform/clockwork_rotating_block.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "audio/sound_player.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define OBJ_CT_ROTATE_BLOCK_SHADOW_ALPHA 15

#define CLOCK_SETTING_SLOW 0
#define CLOCK_SETTING_FAST 1
#define CLOCK_SETTING_RANDOM 2
#define CLOCK_SETTING_STOPPED 3
#define OBJ_CT_ROTATE_BLOCK_ACTOR_A 0x6c
#define OBJ_CT_ROTATE_BLOCK_ACTOR_B 0x6d
#define OBJ_CT_ROTATE_BLOCK_STATE_WAIT_DROP 0
#define OBJ_CT_ROTATE_BLOCK_STATE_FALL 1
#define OBJ_CT_ROTATE_BLOCK_STATE_TURN 2
#define OBJ_CT_ROTATE_BLOCK_MAX_FLOOR_DIST 0x9c4000
#define OBJ_CT_ROTATE_BLOCK_SHADOW_RADIUS FX32_CONST(50)
#define OBJ_CT_ROTATE_BLOCK_SHADOW_RADIUS_UNEVEN 0x17c000
#define OBJ_CT_ROTATE_BLOCK_SHADOW_Y FX32_CONST(1)
#define OBJ_CT_ROTATE_BLOCK_TURN_STEP 0x4b0
#define OBJ_CT_ROTATE_BLOCK_WAIT_STEPS 7
#define OBJ_CT_ROTATE_BLOCK_WAIT_STEP_FRAMES 20
#define OBJ_CT_ROTATE_BLOCK_WAIT_MIN_FRAMES 5

#define MFLAG_OFF_SCREEN 0x8

struct CtRotateBlockFiles {
    ModelFileRef* model;
    CollisionFileRef* collision;
    CLPSBlock* clps;
};
extern CtRotateBlockFiles s_ct_rotate_block_files[2];

extern u8 g_level_entry_band;

#pragma defer_codegen off

daObjCtRotateBlock_c::~daObjCtRotateBlock_c()
{ }

void daObjCtRotateBlock_c::update_shadow()
{
    int d, b;
    int bval = m_floor_y;
    int aval = m_pos.y;
    int diff = aval - bval;
    if (diff < 0)
        diff = -diff;
    if (diff > OBJ_CT_ROTATE_BLOCK_MAX_FLOOR_DIST)
        return;
    b = OBJ_CT_ROTATE_BLOCK_SHADOW_RADIUS;
    d = FX32_CONST(400);
    if (m_uneven_ground) {
        b = OBJ_CT_ROTATE_BLOCK_SHADOW_RADIUS_UNEVEN;
        d = b;
    }
    matrix4_x3_from_rotation_y(&m_shadow_mat, m_angle.y);
    m_shadow_mat.t.x = m_pos.x >> 3;
    m_shadow_mat.t.y = (m_floor_y + OBJ_CT_ROTATE_BLOCK_SHADOW_Y) >> 3;
    m_shadow_mat.t.z = m_pos.z >> 3;
    {
        int s = FX_SinIdx((u16)(s16)(m_angle.z << 1) >> 4);
        int sa = s < 0 ? -s : s;
        int depth_add = FX_MUL(sa, FX32_CONST(100));
        drop_shadow_scale_xyz(
                m_shadow_model, m_shadow_mat, d + depth_add, b, d, OBJ_CT_ROTATE_BLOCK_SHADOW_ALPHA
        );
    }
}

void daObjCtRotateBlock_c::update_clsn()
{
    m_clsn_mat = m_model.mat4x3;
    m_clsn_mat.t.x = m_pos.x;
    m_clsn_mat.t.y = m_pos.y + m_offset_y;
    m_clsn_mat.t.z = m_pos.z;
    m_mesh_collider.transform(m_clsn_mat, m_angle.y);
}

void daObjCtRotateBlock_c::update_model()
{
    matrix4_x3_from_rotation_zxy_ext(&m_model.mat4x3, 0, m_angle.y, m_angle.z);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = (m_pos.y + m_offset_y) >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
    matrix4_x3_from_rotation_y(&m_rotating_model.mat4x3, m_angle.y);
    m_rotating_model.mat4x3.t.x = m_model.mat4x3.t.x;
    m_rotating_model.mat4x3.t.y = m_pos.y >> 3;
    m_rotating_model.mat4x3.t.z = m_model.mat4x3.t.z;
}

int daObjCtRotateBlock_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    s_ct_rotate_block_model_files[m_variant]->release();
    s_ct_rotate_block_files[m_variant].model->release();
    s_ct_rotate_block_files[m_variant].collision->release();
    return 1;
}

int daObjCtRotateBlock_c::render()
{
    int flags;
    int b;
    flags = m_flags;
    b = flags & MFLAG_OFF_SCREEN;
    b = (b != 0);
    if (!b) {
        m_model.render(0);
        m_rotating_model.render(0);
    }
    return 1;
}

int daObjCtRotateBlock_c::behavior()
{
    if (g_level_entry_band != CLOCK_SETTING_STOPPED) {
        switch (m_state) {
            case OBJ_CT_ROTATE_BLOCK_STATE_WAIT_DROP:
                if (dec_if_above0_short(&m_wait_timer) != 0)
                    break;
                Audio::play_bank3(NCS_SE_SCT_CHAIR_DOWN, m_cam_space_pos);
                m_state++;
                m_speed.y = -FX32_CONST(5);
                break;
            case OBJ_CT_ROTATE_BLOCK_STATE_FALL:
                m_speed.y += FX32_CONST(0.5);
                m_offset_y += m_speed.y;
                if (m_offset_y < 0)
                    break;
                m_offset_y = 0;
                m_wait_timer = OBJ_CT_ROTATE_BLOCK_BEHAVIOR_WAIT_TIMER_FRAMES;
                m_state++;
                break;
            case OBJ_CT_ROTATE_BLOCK_STATE_TURN:
                if (dec_if_above0_short(&m_wait_timer) != 0)
                    break;
                if (approach_linear(m_angle.z, m_target_angle_z, OBJ_CT_ROTATE_BLOCK_TURN_STEP) == 0)
                    break;
                Audio::play_bank3(NCS_SE_SCT_METALBALL_BOUND, m_cam_space_pos);
                m_state = 0;
                m_wait_timer = s_ttc_rotating_solid_initial_delays[g_level_entry_band];
                if (g_level_entry_band == CLOCK_SETTING_RANDOM)
                    m_wait_timer = (unsigned int)random_int_internal(&g_actor_rng.value)
                                    % OBJ_CT_ROTATE_BLOCK_WAIT_STEPS * OBJ_CT_ROTATE_BLOCK_WAIT_STEP_FRAMES
                            + OBJ_CT_ROTATE_BLOCK_WAIT_MIN_FRAMES;
                m_target_angle_z += s_ct_rotate_block_turn_steps[m_variant];
                break;
        }
    }
    update_model();
    update_shadow();
    if (is_clsn_in_range(0, 0))
        update_clsn();
    return 1;
}

int daObjCtRotateBlock_c::init_resources()
{
    u16 id = actor_id_value;

    if (id != OBJ_CT_ROTATE_BLOCK_ACTOR_A) {
        if (id == OBJ_CT_ROTATE_BLOCK_ACTOR_B) {
            m_variant = 1;
        }
    } else {
        m_variant = 0;
    }

    u8 idx = m_variant;
    {
        BMDFile* bmd = dExtSimpleModel_c::load_file(*s_ct_rotate_block_files[idx].model);
        m_model.set_file(bmd, 1, -1);
    }

    {
        BMDFile* bmd = dExtSimpleModel_c::load_file(*s_ct_rotate_block_model_files[m_variant]);
        m_rotating_model.set_file(bmd, 1, -1);
    }

    m_shadow_model.init_cuboid();

    m_target_angle_z = s_ct_rotate_block_turn_steps[m_variant];

    update_model();
    update_clsn();

    idx = m_variant;
    if (idx == 0) {
        KCLFile* kcl = dBgW_Kc::load_file(*s_ct_rotate_block_files[idx].collision);
        m_mesh_collider.set_file(
                kcl, m_clsn_mat, FX32_CONST(1.0), m_angle.y, *s_ct_rotate_block_files[idx].clps
        );
    } else {
        KCLFile* kcl = dBgW_Kc::load_file(*s_ct_rotate_block_files[idx].collision);
        m_mesh_collider.set_file(
                kcl, m_clsn_mat, OBJ_CT_ROTATE_BLOCK_CLSN_SCALE, m_angle.y, *s_ct_rotate_block_files[idx].clps
        );
    }

    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);

    {
        FxVec3 vec_a;
        FxVec3 vec_b;
        m_wait_timer = s_ttc_rotating_solid_initial_delays[g_level_entry_band];
        vec_a.x = 0;
        vec_a.z = 0;
        vec_b.x = 0;
        vec_b.y = 0;
        vec_b.z = 0;
        vec_a.y = 0;
        vec_a.x = FX32_CONST(100);
        vec_a.z = FX32_CONST(100);

        matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
        MTX_MultVec43(&vec_a, &g_scratch_mtx, &vec_b);
        VEC_Add(&vec_b, &m_pos, &vec_b);
        vec_b.y -= FX32_CONST(210);

        dBgCh_Gnd ground;
        ground.set_obj_and_pos(vec_b, 0);
        m_floor_y = vec_b.y;
        if (ground.detect_clsn() != 0) {
            m_floor_y = ground.clsn_y;
        }

        vec_b.x = m_pos.x;
        vec_b.y = m_pos.y;
        vec_b.z = m_pos.z;
        vec_b.y -= FX32_CONST(210);

        ground.set_obj_and_pos(vec_b, 0);
        s32 probeFloor = vec_b.y;
        if (ground.detect_clsn() != 0) {
            probeFloor = ground.clsn_y;
        }
        if (probeFloor != m_floor_y) {
            m_uneven_ground = 1;
        }
    }

    return 1;
}

daObjCtRotateBlock_c* da_obj_ct_rotate_block_c_class_init_ct_mecha02()
{
    return new daObjCtRotateBlock_c();
}

daObjCtRotateBlock_c* da_obj_ct_rotate_block_c_class_init_ct_mecha01()
{
    return new daObjCtRotateBlock_c();
}

ModelFileRef g_ct_mecha_obj01_model_file(ASSET_CT_MECHA_OBJ01_BMD);
ModelFileRef g_ct_mecha_obj02_model_file(ASSET_CT_MECHA_OBJ02_BMD);
ModelFileRef g_ct_mecha_obj01_a_model_file(ASSET_CT_MECHA_OBJ01A_BMD);
ModelFileRef g_ct_mecha_obj02_a_model_file(ASSET_CT_MECHA_OBJ02A_BMD);
CollisionFileRef g_ct_mecha_obj01_collision_file(ASSET_CT_MECHA_OBJ01_KCL);
CollisionFileRef g_ct_mecha_obj02_collision_file(ASSET_CT_MECHA_OBJ02_KCL);
extern ModelFileRef* const s_ct_rotate_block_model_files[2] = {
    &g_ct_mecha_obj01_a_model_file,
    &g_ct_mecha_obj02_a_model_file,
};
