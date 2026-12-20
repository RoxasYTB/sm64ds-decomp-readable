enum DaObjPushblockCAssetId {
    ASSET_OBJ_PUSHBLOCK_BMD = 0x0486,
    ASSET_OBJ_PUSHBLOCK_KCL = 0x0487
};

#include "game/actors/object/push_block.h"
#include "game/actor/spawn_params.h"
#include "audio/sound_player.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "game/game_decls.h"
#include "game/actors/trigger/secret_spot.h"
#include "game/actor/platform_decls.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define OBJ_PUSHBLOCK_MEGA_KILL_ANGLE 0x1800
enum DaObjPushblockCActorId {
    ACTOR_SECRET_COIN = 329,
};

extern ModelFileRef g_obj_pushblock_model_file;
extern CollisionFileRef g_obj_pushblock_collision_file;

daObjPushblock_c* da_obj_pushblock_c_class_init()
{
    return new daObjPushblock_c();
}

extern "C" SpawnInfo<daObjPushblock_c> g_profile_pushblock = {
    da_obj_pushblock_c_class_init, 0x00c0, 0x001f, 0x00000002, 0x00096000, 0x0012c000, 0x01000000, 0,
};

int daObjPushblock_c::init_resources()
{
    FxVec3 v;
    BMDFile* bmd;
    KCLFile* kcl;

    bmd = dExtSimpleModel_c::load_file(g_obj_pushblock_model_file);
    m_model.set_file(bmd, 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    kcl = dBgW_Kc::load_file(g_obj_pushblock_collision_file);
    m_mesh_collider.set_file(kcl, m_clsn_mat, FX32_CONST(1.0), m_angle.y, g_pushblock_clps);

    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_with_mesh_clsn.init(this, FX32_CONST(150), FX32_CONST(150), 0, 0);

    v.x = m_pos.x;
    v.y = m_pos.y;
    v.z = m_pos.z;
    v.y = v.y + FX32_CONST(20);
    dBgCh_Gnd ground;
    ground.set_obj_and_pos(v, 0);
    m_ground_y = v.y;
    if (ground.detect_clsn())
        m_ground_y = ground.clsn_y;
    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    return 1;
}

int daObjPushblock_c::behavior()
{
    FxVec3 v;
    FxVec3 dst;
    FxVec3 pos;
    dActor_c* q;

    if (update_kill_by_mega_char(OBJ_PUSHBLOCK_MEGA_KILL_ANGLE, 0, 0, FX32_CONST(150)) != 0) {
        return 1;
    }

    if (m_horz_speed != 0) {
        v.x = 0;
        dst.x = 0;
        dst.y = 0;
        dst.z = 0;
        v.y = FX32_CONST(150);
        v.z = FX32_CONST(150);
        matrix4_x3_from_rotation_y(&g_scratch_mtx, m_prev_angle.y);
        MTX_MultVec43(&v, &g_scratch_mtx, &dst);
        VEC_Add(&dst, &m_pos, &dst);
        dBgCh_Gnd ray;
        ray.set_obj_and_pos(dst, 0);
        if (ray.detect_clsn()) {
            if (m_ground_y != ray.clsn_y) {
                m_horz_speed = 0;
            }
        } else {
            m_horz_speed = 0;
        }
        update_pos(0);
        d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
        update_model_pos_and_rot_y();
        update_clsn_pos_and_rot();
    }

    m_mesh_collider.set_clip_radius(FX32_CONST(300));
    m_mesh_collider.set_clip_offset_y(FX32_CONST(150));
    is_clsn_in_range_on_screen(FX32_CONST(1000), FX32_CONST(150));

    if (m_horz_speed != 0 && vec3_dist(&m_pos, &m_prev_pos) != 0) {
        m_slide_sound = Audio::play_long(
                m_slide_sound, NCS_SEQARC_SCENE, NCS_SE_SCL_CUBE_SLIDE, m_cam_space_pos, 0
        );
    }

    if (vec3_horz_dist(&m_home_pos, &m_pos) >= FX32_CONST(300)) {
        if (m_linked_actor != 0) {
            if (m_linked_actor->actor_id_value == ACTOR_SECRET_COIN) {
                const int home_x = m_home_pos.x;
                pos.x = home_x;
                const int home_y = m_home_pos.y;
                pos.y = home_y;
                const int home_z = m_home_pos.z;
                pos.z = home_z;
                pos.y = home_y + FX32_CONST(150);
                q = m_linked_actor;
                q->m_pos.x = home_x;
                q->m_pos.y = pos.y;
                q->m_pos.z = pos.z;
                ((daSCoin_c*)m_linked_actor)->collect();
            }
            m_linked_actor = 0;
        }
    }

    m_horz_speed = 0;
    return 1;
}

int daObjPushblock_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjPushblock_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    g_obj_pushblock_model_file.release();
    g_obj_pushblock_collision_file.release();
    return 1;
}

void daObjPushblock_c::on_pushed(dActor_c& other)
{
    dActor_c* pusher = &other;
    if (pusher != 0) {
        m_prev_angle.y = pusher->m_angle.y;
        if (pusher->create_param == PLAYER_CHAR_WARIO)
            m_horz_speed = FX32_CONST(8);
        else
            m_horz_speed = FX32_CONST(4);
    }
}

void daObjPushblock_c::on_hit_by_mega_char(daPly_c& player)
{
    player.inc_mega_kill_count();
    kill();
}

void daObjPushblock_c::kill()
{
    FxVec3 vec;
    FxVec3 vec2;
    vec.x = m_pos.x;
    vec.y = m_pos.y;
    vec.z = m_pos.z;
    vec.y += FX32_CONST(150);
    ParticleFx::EffectSystem::new_simple(PTCL_STONE_BLOCK_BREAK, vec.x, vec.y, vec.z);
    vec2.x = vec.x;
    vec2.y = vec.y;
    vec2.z = vec.z;
    poof_dust_at(vec2);
    Audio::play_bank3(NCS_SE_SCT_BLOCK_BURST, m_cam_space_pos);
    mark_for_destruction();
}

ModelFileRef g_obj_pushblock_model_file(ASSET_OBJ_PUSHBLOCK_BMD);
CollisionFileRef g_obj_pushblock_collision_file(ASSET_OBJ_PUSHBLOCK_KCL);
