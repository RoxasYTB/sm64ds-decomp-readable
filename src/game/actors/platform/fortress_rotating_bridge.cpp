enum DAObjBkRotebarAssetId {
    ASSET_BK_ROTEBAR_BMD = 0x059b,
    ASSET_BK_ROTEBAR_KCL = 0x059c
};

#include "game/actors/platform/fortress_rotating_bridge.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define OBJ_BK_ROTEBAR_INIT_RESOURCES_PAUSE_TIMER_FRAMES 60
#define OBJ_BK_ROTEBAR_BEHAVIOR_PAUSE_TIMER_FRAMES 60

#define OBJ_BK_ROTEBAR_CLSN_SCALE 0x199
#define OBJ_BK_ROTEBAR_HALF_TURN_MASK 0x7fff

struct KCLFile;
struct CLPSBlock;

extern CollisionFileRef g_bk_rotebar_collision_file;
extern ModelFileRef g_bk_rotebar_model_file;
extern struct CLPSBlock s_obj_bk_rotebar_clps;

daObjBk_Rotebar_c* da_obj_bk_rotebar_c_class_init()
{
    return new daObjBk_Rotebar_c();
}

s32 daObjBk_Rotebar_c::init_resources()
{
    m_model.set_file(dExtSimpleModel_c::load_file(g_bk_rotebar_model_file), 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    KCLFile* kcl = dBgW_Kc::load_file(g_bk_rotebar_collision_file);
    m_mesh_collider.set_file(kcl, m_clsn_mat, OBJ_BK_ROTEBAR_CLSN_SCALE, m_angle.y, s_obj_bk_rotebar_clps);

    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_and_angs);

    m_pause_timer = OBJ_BK_ROTEBAR_INIT_RESOURCES_PAUSE_TIMER_FRAMES;
    return 1;
}

s32 daObjBk_Rotebar_c::behavior()
{
    if (dec_if_above0_byte(&m_pause_timer) == 0) {
        m_prev_angle.y += DEG(1.40625);
        m_angle.y = m_prev_angle.y;
        m_turn_sound
                = Audio::play_long(m_turn_sound, NCS_SEQARC_SCENE, NCS_SE_SCL_CONVEYOR, m_cam_space_pos, 0);
        if ((m_prev_angle.y & OBJ_BK_ROTEBAR_HALF_TURN_MASK) == 0)
            m_pause_timer = OBJ_BK_ROTEBAR_BEHAVIOR_PAUSE_TIMER_FRAMES;
    }

    update_model_pos_and_rot_y();
    m_mesh_collider.set_clip_radius(FX32_CONST(800));
    if (is_clsn_in_range(FX32_CONST(800), 0))
        update_clsn_pos_and_rot();

    return 1;
}

s32 daObjBk_Rotebar_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daObjBk_Rotebar_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();

    g_bk_rotebar_model_file.release();
    g_bk_rotebar_collision_file.release();
    return 1;
}

ModelFileRef g_bk_rotebar_model_file(ASSET_BK_ROTEBAR_BMD);
CollisionFileRef g_bk_rotebar_collision_file(ASSET_BK_ROTEBAR_KCL);
