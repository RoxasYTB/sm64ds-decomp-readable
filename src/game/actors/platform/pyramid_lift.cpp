enum DaDpLiftCAssetId {
    ASSET_DP_LIFT_BMD = 0x05e1,
    ASSET_DP_LIFT_KCL = 0x05e2
};

#include "engine/collision/surface_params.h"
#include "game/actors/platform/pyramid_lift.h"
#include "engine/file/shared_file_ref.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/matrix_stack.h"

#pragma defer_codegen off

#define ACTOR_PLAYER 191

#define DPLIFT_NUM_MARKERS 10
#define DPLIFT_SHAKE_AMPLITUDE 10
#define DPLIFT_SHAKE_FRAMES 8
#define DPLIFT_KCL_SCALE 0x199

extern ModelFileRef g_dp_lift_model_file;
extern ModelFileRef g_kokuten_model_file;
extern CollisionFileRef g_dp_lift_collision_file;

extern CLPSBlock s_dp_lift_clps;

daDpLift_c::~daDpLift_c()
{ }

s32 daDpLift_c::cleanup_resources()
{
    g_kokuten_model_file.release();
    g_dp_lift_model_file.release();
    g_dp_lift_collision_file.release();
    return 1;
}

s32 daDpLift_c::render()
{
    m_model.render(0);
    for (int i = m_next_marker; i < DPLIFT_NUM_MARKERS; i++) {
        matrix4_x3_from_translation(
                &m_model2.mat4x3,
                m_marker_positions[i].x >> 3,
                m_marker_positions[i].y >> 3,
                m_marker_positions[i].z >> 3
        );
        m_model2.render(0);
    }
    return 1;
}

enum {
    STATE_IDLE,
    STATE_SHAKE,
    STATE_SINK,
    STATE_SETTLE
};

s32 daDpLift_c::behavior()
{
    switch (m_state) {
        case STATE_IDLE:
            if (m_had_clsn) {
                m_state = STATE_SHAKE;
                m_shake_timer = 0;
            }
            break;
        case STATE_SHAKE: {
            s16 ang = m_shake_timer << 12;
            s32 wave = FX_MUL(FX_SinIdx((u16)ang >> 4), DPLIFT_SHAKE_AMPLITUDE);
            m_pos.y = m_base_pos.y + wave;
            if (m_shake_timer == DPLIFT_SHAKE_FRAMES) {
                m_state = STATE_SINK;
                m_speed.y = -FX32_CONST(10);
            }
            m_shake_timer++;
            break;
        }
        case STATE_SINK: {
            if (m_pos.y <= m_marker_positions[m_next_marker].y + FX32_CONST(20))
                m_next_marker++;
            m_pos.y += m_speed.y;
            if (m_pos.y < FX32_CONST(128)) {
                m_pos.y = FX32_CONST(128);
                m_state = STATE_SETTLE;
                m_shake_timer = 0;
            }
            break;
        }
        case STATE_SETTLE: {
            s16 ang = m_shake_timer << 12;
            s32 wave = FX_MUL(FX_SinIdx((u16)ang >> 4), DPLIFT_SHAKE_AMPLITUDE);
            m_pos.y = wave + FX32_CONST(128);
            if (m_shake_timer >= DPLIFT_SHAKE_FRAMES) {
                m_speed.y = 0;
                m_pos.y = FX32_CONST(128);
            }
            m_shake_timer++;
            break;
        }
    }
    update_model_pos_and_rot_y();
    if (is_clsn_in_range(0, 0))
        update_clsn_pos_and_rot();
    m_had_clsn = 0;
    return 1;
}

s32 daDpLift_c::init_resources()
{
    m_model.set_file(dExtSimpleModel_c::load_file(g_dp_lift_model_file), 1, -1);
    m_model2.set_file(dExtSimpleModel_c::load_file(g_kokuten_model_file), 1, -1);
    update_clsn_pos_and_rot();

    KCLFile* kcl = dBgW_Kc::load_file(g_dp_lift_collision_file);
    m_mesh_collider.set_file(kcl, m_clsn_mat, DPLIFT_KCL_SCALE, m_angle.y, s_dp_lift_clps);
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    m_mesh_collider.set_stood_on_callback(&on_stood_upon);

    m_base_pos.x = m_pos.x;
    m_base_pos.y = m_pos.y;
    m_base_pos.z = m_pos.z;
    m_state = 0;
    m_had_clsn = 0;

    long spacing = FX32_CONST(460);
    for (int i = 0; i < DPLIFT_NUM_MARKERS; i++) {
        m_marker_positions[i] = m_pos;
        m_marker_positions[i].y -= (i + 1) * spacing;
    }
    return 1;
}

ModelFileRef g_dp_lift_model_file(ASSET_DP_LIFT_BMD);
CollisionFileRef g_dp_lift_collision_file(ASSET_DP_LIFT_KCL);

void daDpLift_c::on_stood_on(dActor_c* rider)
{
    int isPlayer = rider->actor_id_value == ACTOR_PLAYER;
    if (isPlayer)
        m_had_clsn = true;
}

void daDpLift_c::on_stood_upon(dBgW* collider, dActor_c* lift, dActor_c* rider)
{
    ((daDpLift_c*)lift)->on_stood_on(rider);
}

daDpLift_c* da_dp_lift_c_class_init(void)
{
    return new daDpLift_c;
}
