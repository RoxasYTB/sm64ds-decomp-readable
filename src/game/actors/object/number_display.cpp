#include "game/actors/object/number_display.h"
#include "game/actor/spawn_params.h"
#include "game/actors/item/power_star.h"
#include "engine/file/shared_file_ref.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_types.h"

#define OBJ_NUMBER_SILVER_PARAM 0x10
#define OBJ_NUMBER_DIGIT_PARAM_MASK 15
#define OBJ_NUMBER_DIGIT_COUNT 10
#define OBJ_NUMBER_STAR_CAM_SEQ_DONE 0x64
enum DaObjNumberCActorId {
    ACTOR_STAR = 178,
};

inline void* ParticleFx::EffectSystem::new_simple(u32 id, const FxVec3& pos)
{
    return new_simple(id, pos.x, pos.y, pos.z);
}

extern TexPatternFileRef g_s_number_texture_sequence_file;
extern ModelFileRef g_silver_number_model_file;
extern TexPatternFileRef g_number_texture_sequence_file;
extern ModelFileRef g_number_model_file;

extern u32 g_next_actor_update_mask;

daObjNumber_c* da_obj_number_c_class_init(void)
{
    return new daObjNumber_c();
}

extern "C" SpawnInfo<daObjNumber_c> g_profile_obj_number = {
    da_obj_number_c_class_init,
    0x014a,
    0x014c,
    ACTOR_UPDATE_MASK_STAR_CUTSCENE | ACTOR_UPDATE_MASK_TALK,
    0,
    0x0000a000,
    0,
    0,
};

s32 daObjNumber_c::init_resources()
{
    if (create_param & OBJ_NUMBER_SILVER_PARAM) {
        dExtAnmTexPat_c::load_file(g_s_number_texture_sequence_file);
        BMDFile* m = dExtSimpleModel_c::load_file(g_silver_number_model_file);
        if (m_model.set_file(m, 1, 1) == 0)
            return 0;
        dExtAnmTexPat_c::prepare(
                *(BMDFile*)g_silver_number_model_file.file_ptr,
                *(BTPFile*)g_s_number_texture_sequence_file.file_ptr
        );
        m_texture_sequence.set_file(
                *(BTPFile*)g_s_number_texture_sequence_file.file_ptr, ANIM_PLAY_ONCE, 0, 0
        );
        m_texture_sequence.curr_frame
                = (int)((((create_param & OBJ_NUMBER_DIGIT_PARAM_MASK) % OBJ_NUMBER_DIGIT_COUNT) << 16) >> 4);
    } else {
        dExtAnmTexPat_c::load_file(g_number_texture_sequence_file);
        BMDFile* m = dExtSimpleModel_c::load_file(g_number_model_file);
        if (m_model.set_file(m, 1, 1) == 0)
            return 0;
        dExtAnmTexPat_c::prepare(
                *(BMDFile*)g_number_model_file.file_ptr, *(BTPFile*)g_number_texture_sequence_file.file_ptr
        );
        m_texture_sequence.set_file(*(BTPFile*)g_number_texture_sequence_file.file_ptr, ANIM_PLAY_ONCE, 0, 0);
        m_texture_sequence.curr_frame
                = (int)((((create_param & OBJ_NUMBER_DIGIT_PARAM_MASK) % OBJ_NUMBER_DIGIT_COUNT) << 16) >> 4);
    }

    m_state = 0;
    m_start_pos.x = m_pos.x;
    m_start_pos.y = m_pos.y;
    m_start_pos.z = m_pos.z;
    m_speed.y = FX32_CONST(20);
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(50);
    m_delay = 0;
    m_owner_unique_id = 0;
    m_follow_offset_y = 0;
    return 1;
}

s32 daObjNumber_c::behavior()
{
    FxVec3 pos;

    if (m_delay != 0)
        return 1;

    m_speed.y += m_vert_accel;
    if (m_speed.y < m_terminal_velocity)
        m_speed.y = m_terminal_velocity;
    m_pos.y += m_speed.y;

    switch (m_state) {
        case 0:
            if (m_pos.y < m_start_pos.y) {
                m_pos.y = m_start_pos.y;
                m_speed.y = FX32_CONST(15);
                m_state++;
            }
            break;
        case 1:
            if (m_pos.y < m_start_pos.y) {
                ParticleFx::EffectSystem::new_simple(PTCL_ITEM_VANISH, m_pos);
                mark_for_destruction();
            }
            break;
    }

    pos = m_pos;
    if (m_owner_unique_id != 0) {
        dActor_c* other = find_with_id(m_owner_unique_id);
        if (other != 0) {
            {
                const FxVec3& op = other->m_pos;
                pos = op;
            }
            pos.y += m_follow_offset_y + (m_pos.y - m_start_pos.y);
        }
    }
    matrix4_x3_from_translation(&m_model.mat4x3, pos.x >> 3, pos.y >> 3, pos.z >> 3);
    return 1;
}

s32 daObjNumber_c::render()
{
    if (g_next_actor_update_mask & ACTOR_UPDATE_MASK_STAR_CUTSCENE) {
        daStar_c* a = 0;
        for (;;) {
            if ((a = (daStar_c*)find_with_actor_id(ACTOR_STAR, a)) == 0)
                break;
            if (a->m_kind == daStar_c::KIND_SILVER_STARS && a->m_cam_seq == OBJ_NUMBER_STAR_CAM_SEQ_DONE) {
                mark_for_destruction();
                return 1;
            }
        }
    }

    if (m_delay != 0) {
        m_delay--;
        return 1;
    }

    m_texture_sequence.refresh_frame(m_model.data);
    m_model.render(0);
    return 1;
}

s32 daObjNumber_c::cleanup_resources()
{
    if (create_param & OBJ_NUMBER_SILVER_PARAM) {
        g_silver_number_model_file.release();
        g_s_number_texture_sequence_file.release();
    } else {
        g_number_model_file.release();
        g_number_texture_sequence_file.release();
    }
    return 1;
}

daObjNumber_c* daObjNumber_c::set_owner(dActor_c* owner)
{
    if (!owner)
        return this;
    m_owner_unique_id = owner->unique_id;
    m_follow_offset_y = m_pos.y - owner->m_pos.y;
    return this;
}
