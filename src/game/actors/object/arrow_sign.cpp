#include "game/actors/object/arrow_sign.h"
#define OBJ_YAJIRUSI_PTCL_BREAK 0xe
#include "engine/particle/particle_engine.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "game/player/player_actor.h"
#include "game/actor/actor_base_decls.h"
#include "game/actor/platform_decls.h"
#include "engine/model/model_shadow_decls.h"
#include "audio/sound_ids.h"

#define OBJ_YAJIRUSI_CLSN_SCALE 0x199

#define OBJ_YAJIRUSI_SHADOW_ALPHA 15

enum DaObjYajirusiCActorId {
    ACTOR_BOMBHEI = 206,
    ACTOR_YAJIRUSI_L = 0x12b,
    ACTOR_YAJIRUSI_R = 0x12c,
};

struct ArrowSignAssets {
    SharedFileRef* model_file;
    SharedFileRef* clsn_file;
    CLPSBlock* clps;
};

extern "C" void matrix4_x3_from_rotation_y(void* mtx, int angle);
void play_bank3_sound_at_position(unsigned int id, const FxVec3* pos);

extern "C" ArrowSignAssets s_yajirusi_assets[];
extern CLPSBlock g_yajirusi_l_clps;
extern CLPSBlock g_yajirusi_r_clps;

int* da_obj_yajirusi_c_class_init_yajirusi_l(void)
{
    return (int*)new daObjYajirusi_c;
}

int* da_obj_yajirusi_c_class_init_yajirusi_r(void)
{
    return (int*)new daObjYajirusi_c;
}

int daObjYajirusi_c::init_resources()
{
    u16 id = actor_id_value;
    if (id != ACTOR_YAJIRUSI_L) {
        if (id == ACTOR_YAJIRUSI_R)
            m_variant = 1;
    } else {
        m_variant = 0;
    }

    u32 model_index = m_variant;
    BMDFile* model = dExtSimpleModel_c::load_file(*s_yajirusi_assets[model_index].model_file);
    m_model.dExtModel_c::set_file(model, 1, -1);
    m_shadow_model.init_cuboid();
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    update_shadow_matrix();

    u32 collision_index = m_variant;
    KCLFile* kcl = dBgW_Kc::load_file(*s_yajirusi_assets[collision_index].clsn_file);
    m_mesh_collider.set_file(
            kcl, m_clsn_mat, OBJ_YAJIRUSI_CLSN_SCALE, m_angle.y, *s_yajirusi_assets[collision_index].clps
    );
    return 1;
}

int daObjYajirusi_c::behavior()
{
    if (update_kill_by_mega_char(-DEG(45), 0, 0, FX32_CONST(150)))
        return 1;
    m_mesh_collider.set_clip_offset_y(FX32_CONST(192));
    m_mesh_collider.set_clip_radius(FX32_CONST(224));
    drop_shadow_scale_xyz(
            m_shadow_model,
            m_shadow_mat,
            FX32_CONST(270),
            FX32_CONST(100),
            FX32_CONST(70),
            OBJ_YAJIRUSI_SHADOW_ALPHA
    );
    is_clsn_in_range_on_screen(FX32_CONST(1536), 0);
    return 1;
}

int daObjYajirusi_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjYajirusi_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    s_yajirusi_assets[m_variant].model_file->release();
    s_yajirusi_assets[m_variant].clsn_file->release();
    return 1;
}

void daObjYajirusi_c::on_hit_by_mega_char(daPly_c& player)
{
    player.inc_mega_kill_count();
    play_bank3_sound_at_position(NCS_SE_SCT_HIT_LARGE, &m_cam_space_pos);
    kill_by_mega_char(player);
}

void daObjYajirusi_c::on_attacked1(dActor_c& other)
{
    unsigned r = (other.actor_id_value == ACTOR_BOMBHEI) ? 1u : 0u;
    if (r == 0)
        return;
    kill();
}

void daObjYajirusi_c::kill()
{
    FxVec3 pos;
    FxVec3 dust_pos;
    fx32 x = m_pos.x;
    fx32 y = m_pos.y + FX32_CONST(40);
    fx32 z = m_pos.z;
    pos.x = x;
    pos.y = y;
    pos.z = z;
    ParticleFx::EffectSystem::new_simple(OBJ_YAJIRUSI_PTCL_BREAK, pos.x, pos.y, pos.z);
    dust_pos.x = pos.x;
    dust_pos.y = pos.y;
    dust_pos.z = pos.z;
    disappear_poof_dust_at(dust_pos);
    Audio::play_bank3(NCS_SE_SCT_BLOCK_BURST, m_cam_space_pos);
    mark_for_destruction();
}

void daObjYajirusi_c::update_shadow_matrix()
{
    matrix4_x3_from_rotation_y(&m_shadow_mat, m_angle.y);
    m_shadow_mat.t.x = m_pos.x >> 3;
    m_shadow_mat.t.y = m_pos.y >> 3;
    m_shadow_mat.t.z = m_pos.z >> 3;
}

enum DaObjYajirusiCAssetId {
    ASSET_YAJIRUSI_L_BMD = 0x0497,
    ASSET_YAJIRUSI_L_KCL = 0x0498,
    ASSET_YAJIRUSI_R_BMD = 0x0499,
    ASSET_YAJIRUSI_R_KCL = 0x049a
};

ModelFileRef g_yajirusi_l_model_file(ASSET_YAJIRUSI_L_BMD);
ModelFileRef g_yajirusi_r_model_file(ASSET_YAJIRUSI_R_BMD);
CollisionFileRef g_yajirusi_l_collision_file(ASSET_YAJIRUSI_L_KCL);
CollisionFileRef g_yajirusi_r_collision_file(ASSET_YAJIRUSI_R_KCL);
ArrowSignAssets s_yajirusi_assets[2] = {
    { &g_yajirusi_l_model_file, &g_yajirusi_l_collision_file, &g_yajirusi_l_clps },
    { &g_yajirusi_r_model_file, &g_yajirusi_r_collision_file, &g_yajirusi_r_clps },
};
