enum DaObjDlPyramidCAssetId {
    ASSET_DL_PYRAMID_BMD = 0x05dd,
    ASSET_DL_PYRAMID_KCL = 0x05de
};

#include "engine/collision/surface_params.h"
#include "game/actors/object/pyramid_top.h"
#include "game/actors/object/pyramid_top_tag.h"
#include "game/game_common.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "menu/hud/minimap.h"
#include "game/stage/stage_events.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define OBJ_DL_PYRAMID_DESCEND_STATE_TIMER_FRAMES_LIMIT 60

#define OBJ_DL_PYRAMID_CLSN_SCALE 0x199
#define OBJ_DL_PYRAMID_EVENT_SUNK 0xe
#define OBJ_DL_PYRAMID_SWAY_AMP 0x28
#define OBJ_DL_PYRAMID_BOB_AMP 0xa

#define STATE_WAIT_TAGS 0
#define STATE_DESCEND 1
#define STATE_SETTLE 2

#define PYRAMID_TAG_COUNT 4

#define PYRAMID_DESCEND_FRAMES 150

enum DaObjDlPyramidCActorId {
    ACTOR_DL_PYRAMID = 85,
};

struct BMDFile;
struct KCLFile;

extern CLPSBlock s_obj_dl_pyramid_clps;

extern ModelFileRef g_dl_pyramid_model_file;
extern CollisionFileRef g_dl_pyramid_collision_file;

#pragma defer_codegen off

daObjDlPyramid_c::~daObjDlPyramid_c()
{ }

daObjDlPyramidDummy_c::~daObjDlPyramidDummy_c()
{ }

void daObjDlPyramid_c::finish_descent()
{
    FxVec3 v;
    v.x = m_pos.x;
    v.y = m_pos.y;
    v.z = m_pos.z;
    v.y += FX32_CONST(250);
    ParticleFx::EffectSystem::new_simple(PTCL_PYRAMID_TOP_SUNK_A, v.x, v.y, v.z);
    ParticleFx::EffectSystem::new_simple(PTCL_PYRAMID_TOP_SUNK_B, v.x, v.y, v.z);
    ParticleFx::EffectSystem::new_simple(PTCL_PYRAMID_TOP_SUNK_C, v.x, v.y, v.z);
    ParticleFx::EffectSystem::new_simple(PTCL_PYRAMID_TOP_SUNK_D, v.x, v.y, v.z);
    mark_for_destruction();
    Event::set_bit(OBJ_DL_PYRAMID_EVENT_SUNK);
    dMap_c::update_level_specific();
}

void daObjDlPyramid_c::descend()
{
    m_pos.x = FX_SinIdx((u16)(s16)(m_state_timer << 14) >> 4) * OBJ_DL_PYRAMID_SWAY_AMP + m_home_pos.x;
    if (m_state_timer < OBJ_DL_PYRAMID_DESCEND_STATE_TIMER_FRAMES_LIMIT) {
        int bob = FX_SinIdx((u16)(s16)(m_state_timer << 13) >> 4) * OBJ_DL_PYRAMID_BOB_AMP;
        if (bob < 0)
            bob = -bob;
        m_pos.y = m_home_pos.y + bob;
    } else {
        m_ang_vel_y += DEG(1.40625);
        if (m_ang_vel_y > FX32_CONST(1.5)) {
            m_ang_vel_y = DEG(33.75);
            m_speed.y = FX32_CONST(5);
        }
        m_angle.y += m_ang_vel_y;
        m_pos.y += m_speed.y;
    }
    m_spin_particle_id = ParticleFx::EffectSystem::New(
            m_spin_particle_id, PTCL_PYRAMID_TOP_SINKING, m_pos.x, m_pos.y, m_pos.z, 0, 0
    );
    if (m_state_timer == PYRAMID_DESCEND_FRAMES)
        m_state = STATE_SETTLE;
}

void daObjDlPyramid_c::update_clsn_matrix()
{
    matrix4_x3_from_rotation_y(&m_clsn_mat2, m_angle.y);
    m_clsn_mat2.t.x = m_pos.x;
    m_clsn_mat2.t.y = m_pos.y;
    m_clsn_mat2.t.z = m_pos.z;
    m_mesh_collider.transform(m_clsn_mat2, m_angle.y);
}

void daObjDlPyramid_c::update_model_matrix()
{
    matrix4_x3_from_rotation_y(&m_top_model.mat4x3, m_angle.y);
    m_top_model.mat4x3.t.x = m_pos.x >> 3;
    m_top_model.mat4x3.t.y = m_pos.y >> 3;
    m_top_model.mat4x3.t.z = m_pos.z >> 3;
}

int daObjDlPyramid_c::cleanup_resources()
{
    m_mesh_collider.disable();
    g_dl_pyramid_model_file.release();
    g_dl_pyramid_collision_file.release();
    return 1;
}

int daObjDlPyramid_c::render()
{
    m_top_model.render(0);
    return 1;
}

int daObjDlPyramid_c::behavior()
{
    u8 state = m_state;
    switch (state) {
        case STATE_WAIT_TAGS:
            if (m_num_tags_triggered == PYRAMID_TAG_COUNT)
                m_state++;
            break;
        case STATE_DESCEND:
            Audio::play_secret_sound(this, &m_sound_timer);
            if (m_state_timer == 0)
                Audio::play_bank3(NCS_SE_SCT_PYRAMID_SHAKE, m_cam_space_pos);
            descend();
            break;
        case STATE_SETTLE:
            if (Audio::play_secret_sound(this, &m_sound_timer)) {
                Audio::play_bank3(NCS_SE_SCT_PYRAMID_EXPLODE, m_cam_space_pos);
                finish_descent();
            } else {
                descend();
            }
            break;
    }
    m_state_timer++;
    if (state != m_state)
        m_state_timer = 0;
    update_model_matrix();
    update_clsn_matrix();
    return 1;
}

s32 daObjDlPyramidDummy_c::behavior()
{
    if (m_cylinder.other_owner != 0) {
        if (m_pyramid_top_id == 0) {
            mark_for_destruction();
            return 1;
        }

        daObjDlPyramid_c* top = (daObjDlPyramid_c*)dActor_c::find_with_id(m_pyramid_top_id);
        if (top != 0)
            ++top->m_num_tags_triggered;

        mark_for_destruction();
        return 1;
    }

    m_cylinder.clear();
    m_cylinder.refresh_frame();
    return 1;
}

int daObjDlPyramid_c::init_resources()
{
    BMDFile* bmd = dExtSimpleModel_c::load_file(g_dl_pyramid_model_file);
    m_top_model.set_file(bmd, 1, -1);
    update_model_matrix();
    update_clsn_matrix();
    KCLFile* kcl = dBgW_Kc::load_file(g_dl_pyramid_collision_file);
    m_mesh_collider.set_file(kcl, m_clsn_mat2, OBJ_DL_PYRAMID_CLSN_SCALE, m_angle.y, s_obj_dl_pyramid_clps);
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_and_angs);
    m_mesh_collider.enable_for(this);
    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_ang_vel_y = 0;
    m_num_tags_triggered = 0;
    m_state = STATE_WAIT_TAGS;
    m_spin_particle_id = 0;
    m_sound_timer = 0;
    Event::clear_bit(OBJ_DL_PYRAMID_EVENT_SUNK);
    return 1;
}

s32 daObjDlPyramidDummy_c::init_resources()
{
    dActor_c* top = dActor_c::find_with_actor_id(ACTOR_DL_PYRAMID, 0);
    if (top == 0) {
        mark_for_destruction();
        return 1;
    }

    m_pyramid_top_id = top->unique_id;
    m_cylinder.init(this, FX32_CONST(125), FX32_CONST(40), DCC_CHAR_MOVEMENT, DCC_PLAYER);
    return 1;
}

daObjDlPyramidDummy_c* da_obj_dl_pyramid_dummy_c_class_init()
{
    return new daObjDlPyramidDummy_c;
}

daObjDlPyramid_c* da_obj_dl_pyramid_c_class_init()
{
    return new daObjDlPyramid_c;
}

ModelFileRef g_dl_pyramid_model_file(ASSET_DL_PYRAMID_BMD);
CollisionFileRef g_dl_pyramid_collision_file(ASSET_DL_PYRAMID_KCL);
