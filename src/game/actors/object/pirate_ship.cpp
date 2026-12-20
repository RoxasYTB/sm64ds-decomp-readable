enum DAObjKiFuneAssetId {
    ASSET_KI_FUNE_DOWN_A_BMD = 0x0639,
    ASSET_KI_FUNE_DOWN_A_KCL = 0x063a,
    ASSET_KI_FUNE_UP_BMD = 0x063b,
    ASSET_KI_FUNE_UP_KCL = 0x063c
};

#include "game/actors/object/pirate_ship.h"
#include "game/game_decls.h"
#include "engine/math/matrix_stack.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/collision/terrain_world.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define OBJ_KI_FUNE_STAR_CHECKED 1
enum DAObjKiFuneActorId {
    ACTOR_KI_FUNE_UP = 57,
};

extern "C" {
extern unsigned char g_current_star_id;
}
extern int is_star_collected(int course_id, int star_id);
extern SharedFileRef* const s_ki_fune_model_files[2];
extern SharedFileRef* const s_ki_fune_collision_files[2];

static inline int is_rocking_hull(daObjKi_Fune_c* ship)
{
    return ship->actor_id_value == ACTOR_KI_FUNE_UP;
}

daObjKi_Fune_c* da_obj_ki_fune_c_class_init_ki_fune()
{
    return new daObjKi_Fune_c();
}

daObjKi_Fune_c* da_obj_ki_fune_c_class_init_ki_fune_up()
{
    return new daObjKi_Fune_c();
}

int daObjKi_Fune_c::init_resources()
{
    void* clps_blocks[2];
    unsigned int idx;
    clps_blocks[0] = s_ki_fune_clps_blocks[0];
    clps_blocks[1] = s_ki_fune_clps_blocks[1];
    if (is_rocking_hull(this))
        m_model_index = 0;
    else
        m_model_index = 1;
    idx = m_model_index;
    SharedFileRef* model_file = s_ki_fune_model_files[idx];
    BMDFile* model = dExtSimpleModel_c::load_file(*model_file);
    m_model.set_file(model, 1, -1);
    update_model_matrix();
    update_clsn_pos_and_rot();
    idx = m_model_index;
    SharedFileRef* collision_file = s_ki_fune_collision_files[idx];
    KCLFile* collision = dBgW_Kc::load_file(*collision_file);
    CLPSBlock* clps = (CLPSBlock*)clps_blocks[idx];
    m_mesh_collider.set_file(collision, m_clsn_mat, FX32_CONST(1.0), m_angle.y, *clps);
    if (m_model_index == 0) {
        m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    }
    m_mesh_collider.enable_for(this);
    m_sound_handle = 0;
    m_unused_timer = 0;
    if (g_current_star_id > 1
        && is_star_collected(sublevel_to_level(SUBLEVEL_KAIZOKU_IRIE), OBJ_KI_FUNE_STAR_CHECKED) != 0) {
        if (m_model_index != 0)
            return 0;
    } else if (m_model_index == 0) {
        return 0;
    }
    return 1;
}

int daObjKi_Fune_c::behavior()
{
    if (m_mesh_collider.is_enabled() == 0) {
        m_mesh_collider.enable_for(this);
    }
    m_mesh_collider.set_clip_radius(FX32_CONST(8192));
    if (m_model_index == 0) {
        m_bob_angle += DEG(1.198);
        m_angle.x = (s16)((FX_SinIdx((u16)m_bob_angle >> 4) << 10) >> 12);
        if (dist_to_c_player() < FX32_CONST(3000)) {
            m_sound_handle = Audio::play_long(
                    m_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_BRIDGESLOPE, m_cam_space_pos, 0
            );
        }
        update_model_matrix();
        update_clsn_pos_and_rot();
    }
    return 1;
}

int daObjKi_Fune_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjKi_Fune_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    s_ki_fune_model_files[m_model_index]->release();
    s_ki_fune_collision_files[m_model_index]->release();
    return 1;
}

void daObjKi_Fune_c::update_model_matrix()
{
    matrix4_x3_from_rotation_xyz_ext(&m_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

ModelFileRef g_ki_fune_up_model_file(ASSET_KI_FUNE_UP_BMD);
ModelFileRef g_ki_fune_down_a_model_file(ASSET_KI_FUNE_DOWN_A_BMD);
CollisionFileRef g_ki_fune_up_collision_file(ASSET_KI_FUNE_UP_KCL);
CollisionFileRef g_ki_fune_down_a_collision_file(ASSET_KI_FUNE_DOWN_A_KCL);

extern struct CLPSBlock s_obj_ki_fune_clps1;
extern struct CLPSBlock s_obj_ki_fune_clps0;

void* s_ki_fune_clps_blocks[2] = {
    &s_obj_ki_fune_clps0,
    &s_obj_ki_fune_clps1,
};
extern SharedFileRef* const s_ki_fune_model_files[2] = {
    &g_ki_fune_up_model_file,
    &g_ki_fune_down_a_model_file,
};
extern SharedFileRef* const s_ki_fune_collision_files[2] = {
    &g_ki_fune_up_collision_file,
    &g_ki_fune_down_a_collision_file,
};
