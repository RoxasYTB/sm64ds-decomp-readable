enum DaObjBkKabeCAssetId {
    ASSET_BK_KABE00_BMD = 0x0593,
    ASSET_BK_KABE00_KCL = 0x0594,
    ASSET_BK_KABE01_BMD = 0x0595,
    ASSET_BK_KABE01_KCL = 0x0596
};

#include "game/actors/object/fortress_wall.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "engine/particle/particle_engine.h"

struct KabeFiles {
    SharedFileRef* model;
    SharedFileRef* kcl;
    CLPSBlock* clps;
};

extern ModelFileRef g_bk_kabe00_model_file;
extern CollisionFileRef g_bk_kabe00_collision_file;
extern ModelFileRef g_bk_kabe01_model_file;
extern CollisionFileRef g_bk_kabe01_collision_file;
extern char s_bk_kabe00_clps_block;
extern char s_bk_kabe01_clps_block;
KabeFiles s_bk_kabe_files[2] = {
    { &g_bk_kabe00_model_file, &g_bk_kabe00_collision_file, (CLPSBlock*)&s_bk_kabe00_clps_block },
    { &g_bk_kabe01_model_file, &g_bk_kabe01_collision_file, (CLPSBlock*)&s_bk_kabe01_clps_block },
};

enum {
    BREAKABLE_ACTOR = 0x30,
    STAR_ACTOR = 0xb2,
    STAR_SPAWN_FLAGS = 0x40,
    STAR_POP_Y = 0xc8000,
    BREAK_PARTICLE = 0x121,
    BREAK_SOUND = 0xf,
    CLSN_RANGE = 0x240000,
    MESH_SCALE = 0x199
};

#pragma defer_codegen off

daObjBk_Kabe_c::~daObjBk_Kabe_c()
{ }

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

void daObjBk_Kabe_c::kill()
{
    Audio::play_bank3(BREAK_SOUND, m_cam_space_pos);
    ParticleFx::EffectSystem::new_simple(BREAK_PARTICLE, m_pos.x, m_pos.y, m_pos.z);
    if (is_actor_id(this, BREAKABLE_ACTOR)) {
        m_broken = 1;
        return;
    }
    mark_for_destruction();
}

void daObjBk_Kabe_c::on_hit_by_cannon_blasted_char(dActor_c& other)
{
    kill();
}

int daObjBk_Kabe_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    s_bk_kabe_files[m_variant].model->release();
    s_bk_kabe_files[m_variant].kcl->release();
    return 1;
}

int daObjBk_Kabe_c::render()
{
    if (m_broken)
        return 1;
    m_model.render(0);
    return 1;
}

int daObjBk_Kabe_c::behavior()
{
    if (is_actor_id(this, BREAKABLE_ACTOR) && m_broken) {
        if (m_mesh_collider.is_enabled())
            m_mesh_collider.disable();
        if (Audio::play_secret_sound(this, &m_break_sound_state)) {
            FxVec3 pos;
            pos.x = m_pos.x;
            pos.y = m_pos.y;
            pos.z = m_pos.z;
            pos.y += STAR_POP_Y;
            dActor_c::spawn(STAR_ACTOR, mStarId | STAR_SPAWN_FLAGS, pos, 0, m_area_id, -1);
            mark_for_destruction();
        }
        return 1;
    }
    m_mesh_collider.set_clip_radius(CLSN_RANGE);
    is_clsn_in_range(CLSN_RANGE, 0);
    return 1;
}

int daObjBk_Kabe_c::init_resources()
{
    int is_breakable = actor_id_value == BREAKABLE_ACTOR;
    if (is_breakable) {
        m_variant = 0;
        mStarId = create_param;
        if (mStarId == STAR_ID_NONE)
            mStarId = 0;
    } else {
        m_variant = 1;
    }
    int idx = m_variant;
    BMDFile* mdl = dExtSimpleModel_c::load_file(*s_bk_kabe_files[idx].model);
    m_model.set_file(mdl, 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    int idx2 = m_variant;
    KCLFile* kcl = dBgW_Kc::load_file(*s_bk_kabe_files[idx2].kcl);
    m_mesh_collider.set_file(kcl, m_clsn_mat, MESH_SCALE, m_angle.y, *(s_bk_kabe_files[idx2].clps));
    return 1;
}

daObjBk_Kabe_c* da_obj_bk_kabe_c_class_init_bk_kabe01()
{
    return new daObjBk_Kabe_c();
}

daObjBk_Kabe_c* da_obj_bk_kabe_c_class_init_bk_kabe00()
{
    return new daObjBk_Kabe_c();
}

ModelFileRef g_bk_kabe00_model_file(ASSET_BK_KABE00_BMD);
CollisionFileRef g_bk_kabe00_collision_file(ASSET_BK_KABE00_KCL);
ModelFileRef g_bk_kabe01_model_file(ASSET_BK_KABE01_BMD);
CollisionFileRef g_bk_kabe01_collision_file(ASSET_BK_KABE01_KCL);

u8 s_bk_kabe_bss_tail[0x10];
