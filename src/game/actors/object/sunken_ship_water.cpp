enum DAObjKsWaterAssetId {
    ASSET_KS_MIZU_BMD = 0x0689,
    ASSET_KS_MIZU_KCL = 0x068a
};

#include "audio/sound_player.h"

#include "game/actors/object/sunken_ship_water.h"
#include "engine/file/shared_file_ref.h"
#include "game/actors/object/treasure_chest.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "audio/sound_ids.h"

#define OBJ_KS_WATER_TBOX_STATE_OPEN 2
enum DAObjKsWaterActorId {
    ACTOR_TREASURE_BOX = 13,
};

struct BMDFile;
struct KCLFile;

extern CollisionFileRef g_ks_mizu_collision_file;
extern ModelFileRef g_ks_mizu_model_file;

extern BTAFile s_obj_ks_water_tex_anim;
extern CLPSBlock s_obj_ks_water_clps;

daObjKsWater_c* da_obj_ks_water_c_class_init()
{
    return new daObjKsWater_c();
}

int daObjKsWater_c::init_resources()
{
    m_model.set_file(dExtSimpleModel_c::load_file(g_ks_mizu_model_file), 1, -1);
    dExtAnmTexSRT_c::prepare(*(BMDFile*)g_ks_mizu_model_file.file_ptr, s_obj_ks_water_tex_anim);
    m_texture_transformer.set_file(s_obj_ks_water_tex_anim, ANIM_LOOP, FX32_ONE, 0);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    m_mesh_collider.set_file(
            dBgW_Kc::load_file(g_ks_mizu_collision_file),
            m_clsn_mat,
            FX32_CONST(1.0),
            m_angle.y,
            s_obj_ks_water_clps
    );
    m_mesh_collider.enable_for(this);
    m_original_pos_y = m_pos.y;
    return 1;
}

int daObjKsWater_c::behavior()
{
    if (m_chests_open == 0) {
        int ok = 1;
        dActor_c* p = dActor_c::find_with_actor_id(ACTOR_TREASURE_BOX, 0);
        while (p != 0) {
            int state = ((daObjTbox_c*)p)->m_state;
            int cond = 1;
            if (state != 1) {
                if (state != OBJ_KS_WATER_TBOX_STATE_OPEN)
                    cond = 0;
            }
            if (cond == 0)
                ok = 0;
            p = dActor_c::find_with_actor_id(ACTOR_TREASURE_BOX, p);
        }
        if (ok != 0)
            m_chests_open = 1;
    } else {
        int d = m_original_pos_y - m_pos.y;
        if (d < 0)
            d = -d;
        if (d < FX32_CONST(2350)) {
            m_sound_id = Audio::play_long(
                    m_sound_id, NCS_SEQARC_SCENE, NCS_SE_SCL_WATERLEVEL_UPDOWN, m_cam_space_pos, 0
            );
            m_pos.y -= FX32_CONST(5);
        }
    }
    m_texture_transformer.speed = FX32_ONE;
    m_texture_transformer.advance();
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    return 1;
}

int daObjKsWater_c::render()
{
    m_texture_transformer.refresh_frame(m_model.data);
    m_model.render(0);
    return 1;
}

int daObjKsWater_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    g_ks_mizu_model_file.release();
    g_ks_mizu_collision_file.release();
    return 1;
}

ModelFileRef g_ks_mizu_model_file(ASSET_KS_MIZU_BMD);
CollisionFileRef g_ks_mizu_collision_file(ASSET_KS_MIZU_KCL);
