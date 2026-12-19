enum DaObjTtFutaCAssetId {
    ASSET_TT_OBJ_FUTA_BMD = 0x06c5,
    ASSET_TT_OBJ_FUTA_KCL = 0x06c6
};

#include "game/actors/object/tiny_island_cover.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "game/stage/stage_events.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "audio/sound_ids.h"

#define OBJ_TT_FUTA_DRAIN_EVENT_BIT 0xe
#define OBJ_TT_FUTA_CLSN_SCALE 0x199

extern ModelFile g_tt_obj_futa_model_file;
extern ClsnFile g_tt_obj_futa_collision_file;

extern CLPSBlock s_obj_tt_futa_clps;

#pragma defer_codegen off

daObjTtFuta_c::~daObjTtFuta_c()
{ }

void daObjTtFuta_c::on_ground_pounded(dActor_c& other)
{
    Vector3* v = &other.m_pos;
    Particle::System::new_simple(PTCL_DRAIN_LID_POUNDED, v->x, v->y, v->z);
    Sound::play_bank3(NCS_SE_SCT_WALLCRASH, m_cam_space_pos);
    Event::set_bit(OBJ_TT_FUTA_DRAIN_EVENT_BIT);
    mark_for_destruction();
}

s32 daObjTtFuta_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    g_tt_obj_futa_model_file.release();
    g_tt_obj_futa_collision_file.release();
    return 1;
}

s32 daObjTtFuta_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daObjTtFuta_c::behavior()
{
    is_clsn_in_range(0, 0);
    return 1;
}

s32 daObjTtFuta_c::init_resources()
{
    BMDFile* f = dExtSimpleModel_c::load_file(g_tt_obj_futa_model_file);
    m_model.set_file(f, 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    KCLFile* k = dBgW_Kc::load_file(g_tt_obj_futa_collision_file);
    m_mesh_collider.set_file(k, m_clsn_mat, OBJ_TT_FUTA_CLSN_SCALE, m_angle.y, s_obj_tt_futa_clps);
    return Event::get_bit(OBJ_TT_FUTA_DRAIN_EVENT_BIT) == 0;
}

daObjTtFuta_c* da_obj_tt_futa_c_class_init()
{
    return new daObjTtFuta_c();
}

ModelFile g_tt_obj_futa_model_file(ASSET_TT_OBJ_FUTA_BMD);
ClsnFile g_tt_obj_futa_collision_file(ASSET_TT_OBJ_FUTA_KCL);
