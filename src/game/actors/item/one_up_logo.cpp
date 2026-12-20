enum DaObj1UpLogoCAssetId {
    ASSET_BIG_1UP_NUMBER_BMD = 0x0436,
    ASSET_BIG_1UP_NUMBER_BTP = 0x0437
};

#include "game/game_common.h"
#include "game/actor/spawn_params.h"
#include "game/game_decls.h"
#include "game/actors/item/one_up_logo.h"
#include "engine/file/shared_file_ref.h"
#include "engine/particle/particle_engine.h"
#include "engine/math/matrix_stack.h"

enum {
    RISE_SPEED = 0x14000,
    kGravity = -0x2000,
    TERMINAL_SPEED = -0x32000,
    BOUNCE_SPEED = 0xf000,
    POP_PARTICLE = 0xd2,
    BTP_FLAGS = 0x40000000,
    FRAME_COUNT_CAP = 8,
    LAST_FRAME = 7
};

extern ModelFileRef g_big1_up_number_model_file;
extern TexPatternFileRef g_big1_up_number_texture_sequence_file;

#pragma defer_codegen off

daObj1UpLogo_c::~daObj1UpLogo_c()
{ }

void daObj1UpLogo_c::set_follow_target(dActor_c* owner)
{
    if (owner == 0)
        return;
    m_owner_unique_id = owner->unique_id;
    m_follow_offset_y = m_pos.y - owner->m_pos.y;
}

s32 daObj1UpLogo_c::cleanup_resources()
{
    g_big1_up_number_model_file.release();
    g_big1_up_number_texture_sequence_file.release();
    return 1;
}

s32 daObj1UpLogo_c::render()
{
    if (m_delay != 0) {
        m_delay--;
        return 1;
    }
    m_texture_sequence.refresh_frame(m_model.data);
    m_model.render(0);
    return 1;
}

static inline void spawn_pop_particle(const FxVec3& pos)
{
    ParticleFx::EffectSystem::new_simple(POP_PARTICLE, pos.x, pos.y, pos.z);
}

s32 daObj1UpLogo_c::behavior()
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
                m_speed.y = BOUNCE_SPEED;
                m_state++;
            }
            break;
        case 1:
            if (m_pos.y < m_start_pos.y) {
                spawn_pop_particle(m_pos);
                mark_for_destruction();
            }
            break;
    }

    pos.x = m_pos.x;
    pos.y = m_pos.y;
    pos.z = m_pos.z;
    if (m_owner_unique_id != 0) {
        dActor_c* other = find_with_id(m_owner_unique_id);
        if (other != 0) {
            FxVec3* other_pos = &other->m_pos;
            s32 other_y;
            pos.x = other_pos->x;
            pos.y = other_y = other_pos->y;
            pos.z = other_pos->z;
            pos.y = other_y + (m_follow_offset_y + (m_pos.y - m_start_pos.y));
        }
    }
    matrix4_x3_from_translation(&m_model.mat4x3, pos.x >> 3, pos.y >> 3, pos.z >> 3);
    return 1;
}

s32 daObj1UpLogo_c::init_resources()
{
    unsigned int count = create_param;
    unsigned short frame = (unsigned short)(count > FRAME_COUNT_CAP ? LAST_FRAME : (count - 1));
    dExtAnmTexPat_c::load_file(g_big1_up_number_texture_sequence_file);
    if (m_model.set_file(dExtSimpleModel_c::load_file(g_big1_up_number_model_file), 1, -1) == 0)
        return 0;
    dExtAnmTexPat_c::prepare(
            *(BMDFile*)g_big1_up_number_model_file.file_ptr,
            *(BTPFile*)g_big1_up_number_texture_sequence_file.file_ptr
    );
    m_texture_sequence.set_file(
            *(BTPFile*)g_big1_up_number_texture_sequence_file.file_ptr, BTP_FLAGS, 0, frame
    );
    m_state = 0;
    m_start_pos.x = m_pos.x;
    m_start_pos.y = m_pos.y;
    m_start_pos.z = m_pos.z;
    m_speed.y = RISE_SPEED;
    m_vert_accel = kGravity;
    m_terminal_velocity = TERMINAL_SPEED;
    m_delay = 0;
    m_owner_unique_id = 0;
    m_follow_offset_y = 0;
    return 1;
}

daObj1UpLogo_c* da_obj1_up_logo_c_class_init()
{
    return new daObj1UpLogo_c();
}

extern "C" SpawnInfo<daObj1UpLogo_c> g_profile_obj_1_uplogo = {
    da_obj1_up_logo_c_class_init,
    0x014b,
    0x014d,
    ACTOR_UPDATE_MASK_STAR_CUTSCENE | ACTOR_UPDATE_MASK_TALK,
    0,
    0x0000a000,
    0,
    0,
};

ModelFileRef g_big1_up_number_model_file(ASSET_BIG_1UP_NUMBER_BMD);
TexPatternFileRef g_big1_up_number_texture_sequence_file(ASSET_BIG_1UP_NUMBER_BTP);
