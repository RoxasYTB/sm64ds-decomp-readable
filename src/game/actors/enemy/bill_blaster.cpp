#include "engine/collision/surface_params.h"
#include "game/stage/area_ids.h"
#include "game/game_decls.h"
#include "game/actors/enemy/bill_blaster.h"
#include "game/actors/enemy/bullet_bill.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "game/player/player_actor.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/save/save_section.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define OBJ_BK_KILLERDAI_CLSN_SCALE 0x199
#define OBJ_BK_KILLERDAI_SPAWN_HEIGHT FX32_CONST(150)
#define OBJ_BK_KILLERDAI_DORMANT_FLAGS 0x204

enum DaObjBkKillerdaiCActorId {
    ACTOR_KILLER = 222,
};

enum DaObjBkKillerdaiCAssetId {
    ASSET_KILLER_BODY_BMD = 0x0352,
    ASSET_KILLER_FACE_BMD = 0x0353,
    ASSET_BK_KILLER_DAI_BMD = 0x0597,
    ASSET_BK_KILLER_DAI_KCL = 0x0598
};

ModelFileRef g_killer_face_model_file(ASSET_KILLER_FACE_BMD);
ModelFileRef g_killer_body_model_file(ASSET_KILLER_BODY_BMD);
ModelFileRef g_bk_killer_dai_model_file(ASSET_BK_KILLER_DAI_BMD);
CollisionFileRef g_bk_killer_dai_collision_file(ASSET_BK_KILLER_DAI_KCL);

CLPSBlock s_bk_killer_dai_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    { { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY,
      CLPS_UNUSED_ENTRY },
};

struct BkKillerFiles {
    SharedFileRef* model;
    SharedFileRef* collision;
    CLPSBlock* clps;
};
BkKillerFiles s_bk_killer_dai_files = {
    &g_bk_killer_dai_model_file,
    &g_bk_killer_dai_collision_file,
    &s_bk_killer_dai_clps_block,
};

extern s8 g_current_sublevel;
extern u8 g_current_star_id;

extern int is_star_collected_in_cur_level(int star_id);

#pragma defer_codegen off

daObjBkKillerdai_c::~daObjBkKillerdai_c()
{ }

void daObjBkKillerdai_c::kill()
{
    FxVec3 pos;
    FxVec3 dust_pos;
    fx32 x = m_pos.x;
    fx32 y = m_pos.y + FX32_CONST(150);
    fx32 z = m_pos.z;
    pos.x = x;
    pos.y = y;
    pos.z = z;
    ParticleFx::EffectSystem::new_simple(PTCL_KILLER_DAI_BREAK, pos.x, pos.y, pos.z);
    dust_pos.x = pos.x;
    dust_pos.y = pos.y;
    dust_pos.z = pos.z;
    poof_dust_at(dust_pos);
    Audio::play_bank3(NCS_SE_SCT_WALLCRASH, m_cam_space_pos);
    mark_for_destruction();
}

void daObjBkKillerdai_c::on_hit_by_mega_char(daPly_c& player)
{
    player.inc_mega_kill_count();
    kill_by_mega_char(player);
    m_angle.y = m_prev_angle.y;
}

s32 daObjBkKillerdai_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    s_bk_killer_dai_files.model->release();
    s_bk_killer_dai_files.collision->release();
    g_killer_body_model_file.release();
    g_killer_face_model_file.release();
    return 1;
}

s32 daObjBkKillerdai_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daObjBkKillerdai_c::behavior()
{
    if (update_kill_by_mega_char(DEG(45), 0, 0, FX32_CONST(200)))
        return 1;
    if (!dActor_c::find_with_id(m_spawned_unique_id)) {
        daPly_c* player = closest_player();
        int dist = vec3_horz_dist(&m_pos, &player->m_pos);
        s16 ang = vec3_horz_angle(&m_pos, &player->m_pos);
        if (angle_delta(ang, m_angle.y) < DEG(45) && dist > FX32_CONST(800.0) && dist < FX32_CONST(1500)) {
            long long yll = m_pos.y;
            int z = m_pos.z;
            int x = m_pos.x;
            int y = (int)yll + OBJ_BK_KILLERDAI_SPAWN_HEIGHT;
            FxVec3 pos;
            pos.x = x;
            pos.z = z;
            pos.y = y;
            dActor_c* spawned = dActor_c::spawn(ACTOR_KILLER, 0, pos, &m_angle, m_area_id, -1);
            m_spawned_unique_id = spawned->unique_id;
            static_cast<daKlr_c*>(spawned)->m_launcher = this;
        }
    }
    is_clsn_in_range(0, 0);
    return 1;
}

s32 daObjBkKillerdai_c::init_resources()
{
    void* file;
    s8 course;

    dExtSimpleModel_c::load_file(g_killer_body_model_file);
    dExtSimpleModel_c::load_file(g_killer_face_model_file);
    file = dExtSimpleModel_c::load_file(*s_bk_killer_dai_files.model);
    m_model.set_file((BMDFile*)file, 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    file = dBgW_Kc::load_file(*s_bk_killer_dai_files.collision);
    m_mesh_collider.set_file(
            (KCLFile*)(file), m_clsn_mat, OBJ_BK_KILLERDAI_CLSN_SCALE, m_angle.y, *s_bk_killer_dai_files.clps
    );

    m_spawned_unique_id = 0;

    course = g_current_sublevel;
    if (course == SUBLEVEL_WATER_LAND) {
        if (g_save_block.file.file_flags & OBJ_BK_KILLERDAI_DORMANT_FLAGS)
            return 0;
    }
    if (course == SUBLEVEL_BATTAN_KING_MAP) {
        if (g_current_star_id == 1 || is_star_collected_in_cur_level(1) == 0) {
            if (m_pos.y >= FX32_CONST(3500))
                return 0;
        }
    }
    return 1;
}

daObjBkKillerdai_c* da_obj_bk_killerdai_c_class_init()
{
    return new daObjBkKillerdai_c();
}
