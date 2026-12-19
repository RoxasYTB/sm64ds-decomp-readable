enum DaObjFlRingCAssetId {
    ASSET_FL_RING_BMD = 0x060e,
    ASSET_FL_RING_KCL = 0x060f
};

#include "game/actor/spawn_params.h"
#include "game/actors/object/volcano_ring.h"
#include "engine/file/shared_file_ref.h"
#include "game/actors/object/volcano_fire.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define OBJ_FL_RING_BEHAVIOR_COOLDOWN_FRAMES 150

#define OBJ_FL_RING_CLSN_SCALE 0x199
#define OBJ_FL_RING_SPIN_DIV 0xf
#define OBJ_FL_RING_SPIN_MAX_STEP 0x30
#define OBJ_FL_RING_SPIN_MIN_STEP 2
#define OBJ_FL_RING_SPAWN_GUARD_FRAMES 2

#define MFLAG_OFF_SCREEN 0x8

enum DaObjFlRingCActorId {
    ACTOR_OBJ_VOLCANO_CANNON = 243,
};

struct DaObjFlRingCFiles {
    SharedFileRef* m_model_file;
    SharedFileRef* m_clsn_file;
    CLPSBlock* m_clps;
};

extern DaObjFlRingCFiles s_fl_ring_files;
extern ModelFileRef g_fl_ring_model_file;
extern CollisionFileRef g_fl_ring_collision_file;

extern "C" { }

static inline int is_off_screen(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_OFF_SCREEN) != 0;
}

daObjFl_Ring_c* da_obj_fl_ring_c_class_init(void)
{
    return new daObjFl_Ring_c;
}

#pragma push
#pragma long_calls on
void daObjFl_Ring_c::on_stood_upon(dBgW* collider, daObjFl_Ring_c* self, dActor_c* other)
{
    self->on_stood_on(other);
}
#pragma pop

void daObjFl_Ring_c::on_stood_on(dActor_c* other)
{
    m_triggered = 1;
}

s32 daObjFl_Ring_c::init_resources()
{
    BMDFile* f = dExtSimpleModel_c::load_file(*s_fl_ring_files.m_model_file);
    m_model.set_file(f, 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    KCLFile* k = dBgW_Kc::load_file(*s_fl_ring_files.m_clsn_file);
    m_mesh_collider.set_file(k, m_clsn_mat, OBJ_FL_RING_CLSN_SCALE, m_angle.y, *s_fl_ring_files.m_clps);

    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_and_angs);
    m_mesh_collider.set_stood_on_callback((::on_stood_upon)on_stood_upon);

    m_prev_angle.z = -DEG(1.40625);
    if (m_angle.z != 0)
        m_prev_angle.z = m_angle.z;
    return 1;
}

s32 daObjFl_Ring_c::behavior()
{
    switch (m_state) {
        case 0:

            if (dec_if_above0_short(&m_cooldown) != 0)
                break;
            if (m_triggered == 0)
                break;
            if (approach_angle(
                        &m_prev_angle.z,
                        0,
                        OBJ_FL_RING_SPIN_DIV,
                        OBJ_FL_RING_SPIN_MAX_STEP,
                        OBJ_FL_RING_SPIN_MIN_STEP
                )
                != 0)
                break;
            m_cooldown = OBJ_FL_RING_BEHAVIOR_COOLDOWN_FRAMES;
            m_state = 1;
            Audio::play_bank3(NCS_SE_SCT_VOLCANO, m_cam_space_pos);
            break;

        case 1:
            if (dec_if_above0_short(&m_cooldown) == 0) {
                if (approach_angle(
                            &m_prev_angle.z,
                            -DEG(1.40625),
                            OBJ_FL_RING_SPIN_DIV,
                            OBJ_FL_RING_SPIN_MAX_STEP,
                            OBJ_FL_RING_SPIN_MIN_STEP
                    )
                    != 0)
                    break;
                m_cooldown = OBJ_FL_RING_BEHAVIOR_COOLDOWN_FRAMES;
                m_state = 0;
                break;
            }
            if (is_off_screen(this))
                break;
            if (dec_if_above0_byte(&m_spawn_guard) != 0)
                break;
            {
                int v[3];
                daObj_volcanoCannon_c* s;
                v[0] = m_pos.x;
                v[1] = m_pos.y;
                v[2] = m_pos.z;
                v[1] = m_pos.y + FX32_CONST(500);
                s = (daObj_volcanoCannon_c*)dActor_c::spawn(
                        ACTOR_OBJ_VOLCANO_CANNON, 0, *(FxVec3*)v, 0, m_area_id, -1
                );
                s->m_spawner = this;
                s->m_kill_pos_y = m_pos.y;
                m_spawn_count++;
                m_spawn_guard = OBJ_FL_RING_SPAWN_GUARD_FRAMES;
            }
            break;
    }

    m_prev_angle.y += m_prev_angle.z;
    m_angle.y = m_prev_angle.y;

    m_mesh_collider.set_clip_radius(FX32_CONST(1920));
    m_mesh_collider.set_clip_offset_y(FX32_ONE);
    update_model_pos_and_rot_y();
    if (is_clsn_in_range(FX32_CONST(1920), FX32_ONE) != 0)
        update_clsn_pos_and_rot();

    m_triggered = 0;
    return 1;
}

s32 daObjFl_Ring_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daObjFl_Ring_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();

    s_fl_ring_files.m_model_file->release();
    s_fl_ring_files.m_clsn_file->release();
    return 1;
}

ModelFileRef g_fl_ring_model_file(ASSET_FL_RING_BMD);
CollisionFileRef g_fl_ring_collision_file(ASSET_FL_RING_KCL);

extern "C" SpawnInfo<daObjFl_Ring_c> g_profile_fl_ring = {
    da_obj_fl_ring_c_class_init, 71, 279, 0x00000002, 0x00000000, 0x00780000, 0x02000000, 0x00000000
};

extern "C" u32 s_fl_ring_clps_block[];

DaObjFlRingCFiles s_fl_ring_files = {
    &g_fl_ring_model_file,
    &g_fl_ring_collision_file,
    (CLPSBlock*)s_fl_ring_clps_block,
};
