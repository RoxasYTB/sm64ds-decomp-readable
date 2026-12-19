enum DaObjCtMecha11CAssetId {
    ASSET_CT_MECHA_OBJ11_BMD = 0x05d0,
    ASSET_CT_MECHA_OBJ11_KCL = 0x05d1
};

#pragma defer_codegen off

#include "game/game_common.h"
#include "game/actors/platform/clockwork_spinning_platform.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_query_ground.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_trigonometry.h"

#define OBJ_CT_MECHA11_SHADOW_ALPHA 15
#define CLOCK_SETTING_RANDOM 2
#define OBJ_CT_MECHA11_CLIP_MAX_DIST FX32_CONST(2000)
#define OBJ_CT_MECHA11_CLIP_BASE FX32_CONST(848)
#define OBJ_CT_MECHA11_RAND_HALF 0x7fff
#define OBJ_CT_MECHA11_PHASE_FRAME_STEP 30
#define OBJ_CT_MECHA11_STOP_FRAMES 5

extern CollisionFileRef rotating_clock_hand_clsn_file;
extern ModelFileRef rotating_clock_hand_model_file;
extern unsigned char g_level_entry_band;
extern CLPSBlock s_obj_ct_mecha11_clps;

short s_ttc_spinner_speeds[4] = {
    200,
    600,
    200,
    0,
};

daObjCtMecha11_c::~daObjCtMecha11_c()
{ }

void daObjCtMecha11_c::update_shadow()
{
    int d1 = m_pos.y - m_floor_pos_y;
    int ad = d1 < 0 ? -d1 : d1;
    if (ad > OBJ_CT_MECHA11_CLIP_MAX_DIST)
        return;
    int clip_d = ad + OBJ_CT_MECHA11_CLIP_BASE;
    int half = ad / 2;
    if (clip_d < OBJ_CT_MECHA11_CLIP_BASE)
        clip_d = OBJ_CT_MECHA11_CLIP_BASE;
    m_clip_offset_y = -half;
    m_clip_radius = (int)(clip_d + ((unsigned)clip_d >> 31)) >> 4;
    matrix4_x3_from_rotation_y(&m_shadow_mat, m_angle.y);
    m_shadow_mat.t.x = m_pos.x >> 3;
    m_shadow_mat.t.y = m_floor_pos_y >> 3;
    m_shadow_mat.t.z = m_pos.z >> 3;
    int s = FX_CosIdx((u16)m_angle.x >> 4);
    int sa = s < 0 ? -s : s;
    int scaled = FX_MUL(sa, FX32_CONST(620));
    drop_shadow_scale_xyz(
            m_shadow_model,
            m_shadow_mat,
            FX32_CONST(300),
            FX32_CONST(50),
            scaled + FX32_CONST(80.0),
            OBJ_CT_MECHA11_SHADOW_ALPHA
    );
}

void daObjCtMecha11_c::update_model()
{
    matrix4_x3_from_rotation_xyz_ext(&m_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

int daObjCtMecha11_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    rotating_clock_hand_model_file.release();
    rotating_clock_hand_clsn_file.release();
    return 1;
}

int daObjCtMecha11_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjCtMecha11_c::behavior()
{
    unsigned char idx = g_level_entry_band;
    m_prev_angle.x = s_ttc_spinner_speeds[idx];
    if (idx == CLOCK_SETTING_RANDOM) {
        if (dec_if_above0_short(&m_rand_timer) == 0) {
            int r = (unsigned short)((unsigned)random_int_internal(&g_actor_rng.value) >> 16);
            if ((unsigned)r >= OBJ_CT_MECHA11_RAND_HALF)
                m_rand_direction = 1;
            else
                m_rand_direction = -1;
            m_rand_timer = ((r % 4 + 1) * OBJ_CT_MECHA11_PHASE_FRAME_STEP);
            m_rand_frames = m_rand_timer;
        } else {
            if (m_rand_timer < m_rand_frames - OBJ_CT_MECHA11_STOP_FRAMES) {
                m_prev_angle.x *= m_rand_direction;
            } else {
                m_prev_angle.x = 0;
            }
        }
    }
    m_mesh_collider.set_clip_radius(FX32_CONST(384));
    m_mesh_collider.set_clip_offset_y(FX32_ONE);
    m_angle.x += m_prev_angle.x;
    update_model();
    update_shadow();
    if (is_clsn_in_range(FX32_CONST(384), FX32_ONE))
        update_clsn_pos_and_rot();
    return 1;
}

int daObjCtMecha11_c::init_resources()
{
    BMDFile* mf = dExtSimpleModel_c::load_file(rotating_clock_hand_model_file);
    m_model.set_file(mf, 1, -1);
    m_shadow_model.init_cuboid();
    update_model();
    update_clsn_pos_and_rot();
    KCLFile* kf = dBgW_Kc::load_file(rotating_clock_hand_clsn_file);
    m_mesh_collider.set_file(kf, m_clsn_mat, FX32_CONST(1.0), m_angle.y, s_obj_ct_mecha11_clps);
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    m_mesh_collider.set_edge_tolerance_shift(0);
    FxVec3 v;
    v.x = m_pos.x;
    v.y = m_pos.y;
    v.z = m_pos.z;
    v.y = v.y - FX32_CONST(10);
    dBgCh_Gnd rg;
    rg.set_obj_and_pos(v, 0);
    m_floor_pos_y = v.y;
    if (rg.detect_clsn() != 0)
        m_floor_pos_y = rg.clsn_y;
    return 1;
}

daObjCtMecha11_c* da_obj_ct_mecha11_c_class_init()
{
    return new daObjCtMecha11_c();
}

ModelFileRef rotating_clock_hand_model_file(ASSET_CT_MECHA_OBJ11_BMD);
CollisionFileRef rotating_clock_hand_clsn_file(ASSET_CT_MECHA_OBJ11_KCL);
