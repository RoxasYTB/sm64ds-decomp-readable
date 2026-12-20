#include "game/game_common.h"
#include "game/actors/boss/bowser_sky_arena.h"
#include "game/actor/spawn_params.h"
#include "game/actors/boss/bowser.h"
#include "engine/file/shared_file_ref.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define KPA3_BG_VARIANT_PARAM_MASK 15

#define KPA3_BG_KOOPA_STATE_PLAY_ANIM_0F 3
#define KPA3_BG_KOOPA_STATE_JUMP 0xd
#define KPA3_BG_KOOPA_COND_RECOVERING 0x10000
#define KPA3_BG_STAGGER_FRAMES 20
#define KPA3_BG_POS_SHIFT 3
#define KPA3_BG_CRUMBLE_PHASE_B 22
#define KPA3_BG_DUST_LAST_PHASE 14
#define KPA3_BG_DUST_RINGS 6
#define KPA3_BG_DUST_RING_STEP 290
#define KPA3_BG_SOUND_RADIUS 870
#define KPA3_BG_DESTROY_PHASE 300

#define STATE_START 0
#define STATE_CHECK 1
#define STATE_FALL 2

#define ACTOR_KOOPA 279

struct BMDFile;
struct KCLFile;
struct CLPSBlock;

void play_bank3_sound_at_position(unsigned int, const FxVec3*);
extern "C" int copy_tex_pal_from_level_model(void*);

typedef struct Kpa3BgPieceSpot {
    int x;
    int z;
    s16 angle;
} Kpa3BgPieceSpot;

extern const Kpa3BgPieceSpot s_fall_piece_rows[10];
extern Mat4x3 g_view_mtx;

extern SharedFileRef* const s_kpa3_bg_model_files[];
extern SharedFileRef* const s_kpa3_bg_collision_files[];
extern CLPSBlock* s_kpa3_bg_clps_blocks[];
extern CLPSBlock s_kb3_a_clps_block;
extern CLPSBlock s_kb3_b_clps_block;
extern CLPSBlock s_kb3_c_clps_block;
extern CLPSBlock s_kb3_d_clps_block;
extern CLPSBlock s_kb3_e_clps_block;
extern CLPSBlock s_kb3_f_clps_block;
extern CLPSBlock s_kb3_g_clps_block;
extern CLPSBlock s_kb3_h_clps_block;
extern CLPSBlock s_kb3_i_clps_block;
extern CLPSBlock s_kb3_j_clps_block;
extern int g_load_textures_on_register;

typedef void (daKpa3Bg_c::*Handler)();
struct HandlerEntry {
    Handler pmf;
};
extern HandlerEntry s_kpa3_bg_states[];

#pragma defer_codegen off
daKpa3Bg_c::~daKpa3Bg_c()
{ }
#pragma defer_codegen on

daKpa3Bg_c* da_kpa3_bg_c_class_init(void)
{
    return new daKpa3Bg_c;
}

extern "C" SpawnInfo<daKpa3Bg_c> g_profile_koopa3_bg
        = { da_kpa3_bg_c_class_init, 0x00a7, 0x0092, 0, 0x00190000, 0x00190000, 0x01000000, 0x01900000 };

void daKpa3Bg_c::on_stood_upon(dBgW* collider, dActor_c* owner, dActor_c* other)
{
    static_cast<daKpa3Bg_c*>(owner)->on_stood_on(other);
}

void daKpa3Bg_c::on_stood_on(dActor_c* other)
{
    int is_koopa = other->actor_id_value == ACTOR_KOOPA;
    if (is_koopa != 0)
        m_touched_koopa = 1;
}

s32 daKpa3Bg_c::init_resources()
{
    m_variant = (create_param & KPA3_BG_VARIANT_PARAM_MASK);
    g_load_textures_on_register = 0;
    m_model.set_file(dExtSimpleModel_c::load_file(*s_kpa3_bg_model_files[m_variant]), 1, -1);
    copy_tex_pal_from_level_model(&m_model.data);
    g_load_textures_on_register = 1;
    update_clsn_pos_and_rot();
    m_mesh_collider.set_file(
            dBgW_Kc::load_file(*s_kpa3_bg_collision_files[m_variant]),
            m_clsn_mat,
            FX32_ONE,
            m_angle.y,
            *s_kpa3_bg_clps_blocks[m_variant]
    );
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    m_mesh_collider.set_stood_on_callback(&on_stood_upon);
    m_mesh_collider.enable_for(this);
    m_koopa_unique_id = 0;
    m_touched_koopa = 0;
    m_state = STATE_START;
    m_active = 0;
    m_phase = 0;
    m_timer = m_phase;
    m_vert_accel = 0;
    m_terminal_velocity = -FX32_CONST(30);
    return 1;
}

s32 daKpa3Bg_c::behavior()
{
    (this->*(s_kpa3_bg_states[m_state].pmf))();
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    m_touched_koopa = 0;
    return 1;
}

s32 daKpa3Bg_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daKpa3Bg_c::cleanup_resources()
{
    m_mesh_collider.disable();
    s_kpa3_bg_model_files[m_variant]->release();
    s_kpa3_bg_collision_files[m_variant]->release();
    return 1;
}

void daKpa3Bg_c::state_start()
{
    dActor_c* koopa = dActor_c::find_with_actor_id(ACTOR_KOOPA, 0);
    if (koopa) {
        m_koopa_unique_id = koopa->unique_id;
        m_state = STATE_CHECK;
    }
}

void daKpa3Bg_c::state_check()
{
    daKpa_c* koopa = (daKpa_c*)dActor_c::find_with_id(m_koopa_unique_id);
    if (koopa == 0) {
        mark_for_destruction();
        return;
    }
    if (m_touched_koopa != 0 && koopa->m_state == KPA3_BG_KOOPA_STATE_JUMP) {
        if ((koopa->m_cond_flags & KPA3_BG_KOOPA_COND_RECOVERING) != 0)
            m_state = STATE_FALL;
    }
    if (koopa->m_health == 1) {
        if (koopa->m_state == KPA3_BG_KOOPA_STATE_PLAY_ANIM_0F || koopa->m_hold_state != 0)
            m_active = 1;
    }
    if (m_active == 0) {
        m_timer = 0;
        return;
    }
    if (m_variant * KPA3_BG_STAGGER_FRAMES < m_timer)
        m_state = STATE_FALL;
    m_timer++;
}

void daKpa3Bg_c::state_fall()
{
    u16 phase = m_phase;
    if (phase == 0 || phase == KPA3_BG_CRUMBLE_PHASE_B) {
        FxVec3 saved = m_cam_space_pos;
        FxVec3 pos = m_pos;
        int row = m_variant;
        u16 ang = s_fall_piece_rows[row].angle;
        pos.x = FX_SinIdx(ang >> 4) * KPA3_BG_SOUND_RADIUS + (s_fall_piece_rows[row].x << 12);
        pos.y = FX32_CONST(300);
        pos.z = FX_CosIdx(ang >> 4) * KPA3_BG_SOUND_RADIUS + (s_fall_piece_rows[m_variant].z << 12);
        vec3_asr_in_place(&pos, KPA3_BG_POS_SHIFT);
        MTX_MultVec43(&pos, &g_view_mtx, &m_cam_space_pos);
        play_bank3_sound_at_position(NCS_SE_SCT_STAGE_CRUMBLE, &m_cam_space_pos);
        m_cam_space_pos = saved;
    }

    if (m_phase >= KPA3_BG_CRUMBLE_PHASE_B) {
        m_vert_accel = -FX32_CONST(4);
    } else {
        earthquake(FxVec3(m_pos), FX32_CONST(2000));
        m_speed.y = FX32_CONST(8);
        m_vert_accel = 0;
    }

    phase = m_phase;
    if (phase % 2 == 0 && phase < KPA3_BG_DUST_LAST_PHASE) {
        int row = m_variant;
        s16 ang = s_fall_piece_rows[row].angle;
        int dist = (KPA3_BG_DUST_RINGS - (phase >> 1)) * KPA3_BG_DUST_RING_STEP;
        int base_x = s_fall_piece_rows[row].x << 12;
        int base_z = s_fall_piece_rows[row].z << 12;
        FxVec3 dust_pos;

        dust_pos.x = dist * FX_SinIdx((u16)(s16)(ang + DEG(29.09)) >> 4) + base_x;
        dust_pos.y = FX32_CONST(307);
        dust_pos.z = dist * FX_CosIdx((u16)(s16)(ang + DEG(29.09)) >> 4) + base_z;
        poof_dust_at(FxVec3(dust_pos));

        dust_pos.x = dist * FX_SinIdx((u16)(s16)(ang - DEG(29.09)) >> 4) + base_x;
        dust_pos.y = FX32_CONST(307);
        dust_pos.z = dist * FX_CosIdx((u16)(s16)(ang - DEG(29.09)) >> 4) + base_z;
        poof_dust_at(FxVec3(dust_pos));
    }

    m_speed.y += m_vert_accel;
    if (m_speed.y <= m_terminal_velocity)
        m_speed.y = m_terminal_velocity;
    m_pos.y += m_speed.y;
    if (m_phase > KPA3_BG_DESTROY_PHASE)
        mark_for_destruction();
    m_phase++;
}

enum DaKpa3BgCAssetId {
    ASSET_KB3_A_BMD = 0x0625,
    ASSET_KB3_A_KCL = 0x0626,
    ASSET_KB3_B_BMD = 0x0627,
    ASSET_KB3_B_KCL = 0x0628,
    ASSET_KB3_C_BMD = 0x0629,
    ASSET_KB3_C_KCL = 0x062a,
    ASSET_KB3_D_BMD = 0x062b,
    ASSET_KB3_D_KCL = 0x062c,
    ASSET_KB3_E_BMD = 0x062d,
    ASSET_KB3_E_KCL = 0x062e,
    ASSET_KB3_F_BMD = 0x062f,
    ASSET_KB3_F_KCL = 0x0630,
    ASSET_KB3_G_BMD = 0x0631,
    ASSET_KB3_G_KCL = 0x0632,
    ASSET_KB3_H_BMD = 0x0633,
    ASSET_KB3_H_KCL = 0x0634,
    ASSET_KB3_I_BMD = 0x0635,
    ASSET_KB3_I_KCL = 0x0636,
    ASSET_KB3_J_BMD = 0x0637,
    ASSET_KB3_J_KCL = 0x0638
};

ModelFileRef g_kb3_a_model_file(ASSET_KB3_A_BMD);
ModelFileRef g_kb3_b_model_file(ASSET_KB3_B_BMD);
ModelFileRef g_kb3_c_model_file(ASSET_KB3_C_BMD);
ModelFileRef g_kb3_d_model_file(ASSET_KB3_D_BMD);
ModelFileRef g_kb3_e_model_file(ASSET_KB3_E_BMD);
ModelFileRef g_kb3_f_model_file(ASSET_KB3_F_BMD);
ModelFileRef g_kb3_g_model_file(ASSET_KB3_G_BMD);
ModelFileRef g_kb3_h_model_file(ASSET_KB3_H_BMD);
ModelFileRef g_kb3_i_model_file(ASSET_KB3_I_BMD);
ModelFileRef g_kb3_j_model_file(ASSET_KB3_J_BMD);
CollisionFileRef g_kb3_a_collision_file(ASSET_KB3_A_KCL);
CollisionFileRef g_kb3_b_collision_file(ASSET_KB3_B_KCL);
CollisionFileRef g_kb3_c_collision_file(ASSET_KB3_C_KCL);
CollisionFileRef g_kb3_d_collision_file(ASSET_KB3_D_KCL);
CollisionFileRef g_kb3_e_collision_file(ASSET_KB3_E_KCL);
CollisionFileRef g_kb3_f_collision_file(ASSET_KB3_F_KCL);
CollisionFileRef g_kb3_g_collision_file(ASSET_KB3_G_KCL);
CollisionFileRef g_kb3_h_collision_file(ASSET_KB3_H_KCL);
CollisionFileRef g_kb3_i_collision_file(ASSET_KB3_I_KCL);
CollisionFileRef g_kb3_j_collision_file(ASSET_KB3_J_KCL);

extern SharedFileRef* const s_kpa3_bg_model_files[]
        = { &g_kb3_a_model_file, &g_kb3_b_model_file, &g_kb3_c_model_file, &g_kb3_d_model_file,
            &g_kb3_e_model_file, &g_kb3_f_model_file, &g_kb3_g_model_file, &g_kb3_h_model_file,
            &g_kb3_i_model_file, &g_kb3_j_model_file };
extern SharedFileRef* const s_kpa3_bg_collision_files[]
        = { &g_kb3_a_collision_file, &g_kb3_b_collision_file, &g_kb3_c_collision_file,
            &g_kb3_d_collision_file, &g_kb3_e_collision_file, &g_kb3_f_collision_file,
            &g_kb3_g_collision_file, &g_kb3_h_collision_file, &g_kb3_i_collision_file,
            &g_kb3_j_collision_file };
extern const Kpa3BgPieceSpot s_fall_piece_rows[10] = {
    { -770, -1000, -0x5200 }, { -1155, 385, -0x4800 }, { -1155, 385, -0x1e00 }, { 0, 1232, -0x1800 },
    { 0, 1232, 0x1800 },      { 1155, 385, 0x1e00 },   { 1155, 385, 0x4800 },   { 770, -1000, 0x5200 },
    { 770, -1000, -0x7c00 },  { -770, -1000, 0x7c00 },
};

HandlerEntry s_kpa3_bg_states[3] = {
    { &daKpa3Bg_c::state_start },
    { &daKpa3Bg_c::state_check },
    { &daKpa3Bg_c::state_fall },
};

CLPSBlock* s_kpa3_bg_clps_blocks[10] = {
    &s_kb3_a_clps_block, &s_kb3_b_clps_block, &s_kb3_c_clps_block, &s_kb3_d_clps_block, &s_kb3_e_clps_block,
    &s_kb3_f_clps_block, &s_kb3_g_clps_block, &s_kb3_h_clps_block, &s_kb3_i_clps_block, &s_kb3_j_clps_block,
};
