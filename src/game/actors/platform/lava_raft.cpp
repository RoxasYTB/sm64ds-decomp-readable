enum DaObjFlBlockCAssetId {
    ASSET_FL_BLOCK_BMD = 0x05f1,
    ASSET_FL_BLOCK_KCL = 0x05f2
};

#include "game/actor/spawn_params.h"
#include "game/actors/platform/lava_raft.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"

#define OBJ_FL_BLOCK_CLSN_SCALE 0x199

enum DaObjFlBlockCActorId {
    ACTOR_PLAYER = 191,
};

extern ModelFileRef g_fl_block_model_file;
extern CollisionFileRef g_fl_block_collision_file;
extern CLPSBlock s_fl_block_clps_block;

extern "C" { }

daObjFl_Block_c* da_obj_fl_block_c_class_init(void)
{
    return new daObjFl_Block_c;
}

#pragma push
#pragma long_calls on
void daObjFl_Block_c::on_stood_upon(dBgW* collider, dActor_c* self, dActor_c* other)
{
    static_cast<daObjFl_Block_c*>(self)->on_stood_on(other);
}
#pragma pop

void daObjFl_Block_c::on_stood_on(dActor_c* other)
{
    u8 isPlayer = other->actor_id_value == ACTOR_PLAYER;
    if (isPlayer)
        m_had_clsn = 1;
}

s32 daObjFl_Block_c::init_resources()
{
    m_model.set_file(dExtSimpleModel_c::load_file(g_fl_block_model_file), 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    KCLFile* kcl = dBgW_Kc::load_file(g_fl_block_collision_file);
    m_mesh_collider.set_file(kcl, m_clsn_mat, OBJ_FL_BLOCK_CLSN_SCALE, m_angle.y, s_fl_block_clps_block);

    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_velocity);
    m_mesh_collider.set_stood_on_callback(&on_stood_upon);

    m_max_pos_y = m_pos.y;
    return 1;
}

s32 daObjFl_Block_c::behavior()
{
    m_mesh_collider.set_clip_radius(FX32_CONST(336));

    if (m_had_clsn) {
        m_pos.y -= FX32_CONST(2);
        if (m_pos.y < m_max_pos_y - FX32_CONST(200))
            m_pos.y = m_max_pos_y - FX32_CONST(200);
        m_had_clsn = 0;
    } else {
        m_pos.y += FX32_CONST(2);
        if (m_pos.y > m_max_pos_y)
            m_pos.y = m_max_pos_y;
    }

    update_model_pos_and_rot_y();
    if (is_clsn_in_range(0, 0) != 0)
        update_clsn_pos_and_rot();
    return 1;
}

s32 daObjFl_Block_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daObjFl_Block_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();

    g_fl_block_model_file.release();
    g_fl_block_collision_file.release();
    return 1;
}

ModelFileRef g_fl_block_model_file(ASSET_FL_BLOCK_BMD);
CollisionFileRef g_fl_block_collision_file(ASSET_FL_BLOCK_KCL);

extern "C" SpawnInfo<daObjFl_Block_c> g_profile_fl_block = {
    da_obj_fl_block_c_class_init, 74, 282, 0x00000002, 0x00080000, 0x00150000, 0x02000000, 0x02000000
};
