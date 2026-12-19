enum DaObjRcTikuwaCAssetId { ASSET_RC_TIKUWA_BMD = 0x06af, ASSET_RC_TIKUWA_KCL = 0x06b0 };

#pragma defer_codegen off

#include "game/actor/spawn_params.h"
#include "game/game_decls.h"
#include "game/actors/platform/donut_block.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"

#define OBJ_RC_TIKUWA_BEHAVIOR_CLSN_TIMER_FRAMES_LIMIT 15

enum DaObjRcTikuwaCActorId {
    ACTOR_PLAYER = 191,
};

extern ModelFile g_rc_tikuwa_model_file;
extern ClsnFile g_rc_tikuwa_collision_file;

extern CLPSBlock s_obj_rc_tikuwa_clps;

daObjRc_Tikuwa_c::~daObjRc_Tikuwa_c() {}

s32 daObjRc_Tikuwa_c::cleanup_resources() {
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    g_rc_tikuwa_model_file.Release();
    g_rc_tikuwa_collision_file.Release();
    return 1;
}

void daObjRc_Tikuwa_c::on_pending_destroy() {}

#define TIKUWA_STATE_WAIT 0
#define TIKUWA_STATE_FALL 1
#define TIKUWA_STATE_GONE 2

#define TIKUWA_GRAVITY (-0x199)
s32 daObjRc_Tikuwa_c::Render() {
    if (m_state != TIKUWA_STATE_GONE)
        m_model.Render(0);
    return 1;
}

s32 daObjRc_Tikuwa_c::Behavior() {
    switch (m_state) {
    case TIKUWA_STATE_WAIT:
        if (m_had_clsn == 0)
            m_clsn_timer = 0;
        else {
            m_clsn_timer += 1;
            m_had_clsn = 0;
        }
        if (m_clsn_timer >= OBJ_RC_TIKUWA_BEHAVIOR_CLSN_TIMER_FRAMES_LIMIT)
            m_state = TIKUWA_STATE_FALL;
        break;
    case TIKUWA_STATE_FALL:
        update_pos(0);
        d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
        if (m_with_mesh_clsn.is_on_ground() == 0) {
            if (dist_to_c_player() <= FX32_CONST(2500))
                break;
        }
        triple_poof_dust();
        if (m_mesh_collider.is_enabled() != 0)
            m_mesh_collider.disable();
        m_pos.x = m_home_pos.x;
        m_pos.y = m_home_pos.y;
        m_pos.z = m_home_pos.z;
        m_state = TIKUWA_STATE_GONE;
        break;
    case TIKUWA_STATE_GONE: {
        s32 dist = dist_to_c_player();
        if (dist <= FX32_CONST(1000))
            break;
        if (dist < FX32_CONST(2000)) {
            m_speed.y = 0;
            m_clsn_timer = 0;
            m_had_clsn = 0;
            m_state = TIKUWA_STATE_WAIT;
        }
        break;
    }
    }
    update_model_pos_and_rot_y();
    if (m_state != TIKUWA_STATE_GONE) {
        if (is_clsn_in_range(FX32_CONST(1500), 0) != 0)
            update_clsn_pos_and_rot();
    }
    return 1;
}

s32 daObjRc_Tikuwa_c::init_resources() {
    m_model.set_file(dExtSimpleModel_c::load_file(g_rc_tikuwa_model_file), 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    KCLFile *kcl = dBgW_Kc::load_file(g_rc_tikuwa_collision_file);
    m_mesh_collider.set_file(kcl, m_clsn_mat, FX32_CONST(1.0), m_angle.y, s_obj_rc_tikuwa_clps);
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_velocity);
    m_mesh_collider.set_stood_on_callback((::StoodOnCallback)&StoodOnCallback);
    m_with_mesh_clsn.Init(this, FX32_CONST(50), FX32_CONST(100), 0, 0);
    m_terminal_velocity = -FX32_CONST(30);
    m_vert_accel = TIKUWA_GRAVITY;
    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    return 1;
}

void daObjRc_Tikuwa_c::on_stood_on(dActor_c *other) {
    unsigned char isPlayer = other->actorID == ACTOR_PLAYER;
    if (isPlayer)
        m_had_clsn = 1;
}

void daObjRc_Tikuwa_c::StoodOnCallback(void *collider, daObjRc_Tikuwa_c *self, dActor_c *other) {
    self->on_stood_on(other);
}

daObjRc_Tikuwa_c *da_obj_rc_tikuwa_c_class_init() {
    return new daObjRc_Tikuwa_c;
}

ModelFile g_rc_tikuwa_model_file(ASSET_RC_TIKUWA_BMD);
ClsnFile g_rc_tikuwa_collision_file(ASSET_RC_TIKUWA_KCL);

extern "C" SpawnInfo<daObjRc_Tikuwa_c> g_profile_rc_tikuwa = {da_obj_rc_tikuwa_c_class_init,
                                                              126,
                                                              256,
                                                              0x02000006,
                                                              0x0004b000,
                                                              0x001f4000,
                                                              0x01f40000,
                                                              0x00320000};
