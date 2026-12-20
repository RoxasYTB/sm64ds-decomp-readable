#pragma defer_codegen off

#include "game/actors/object/switch_shutter.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "audio/sound_player.h"
#include "game/stage/stage_events.h"
#include "engine/math/calc.h"

#include "engine/file/resource_spec.h"
#include "audio/sound_ids.h"

#define OBJ_SWDOOR_UPDATE_SHUTTER_TIMER_FRAMES 64
#define OBJ_SWDOOR_INIT_RESOURCES_FROM_TIMER_FRAMES 5

#define OBJ_SWDOOR_EVENT_BIT_PARAM_SHIFT 1
#define OBJ_SWDOOR_EVENT_BIT_PARAM_MASK 0x1f

#define MFLAG_CLIP_BEHAVIOR 0x1

#define STATE_WAIT_EVENT 0
#define STATE_TURN 1
#define STATE_DONE 2

void da_obj_swdoor_c_emit_deleting_destructor(daObjSwdoor_c* p)
{
    delete p;
}

void da_obj_swdoor_c_emit_destructor(daObjSwdoor_c* p)
{
    p->~daObjSwdoor_c();
}

s32 daObjSwdoor_c::cleanup_resources_from(ResourceSpec* descriptor)
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    descriptor->model->release();
    descriptor->collision->release();
    return 1;
}

s32 daObjSwdoor_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daObjSwdoor_c::update_shutter()
{
    switch (m_state) {
        case STATE_WAIT_EVENT:
            if (Event::get_bit(m_event_bit) != 0) {
                if (dec_if_above0_byte(&m_timer) == 0) {
                    m_timer = OBJ_SWDOOR_UPDATE_SHUTTER_TIMER_FRAMES;
                    m_state++;
                    m_flags &= ~MFLAG_CLIP_BEHAVIOR;
                    Audio::play_bank3(NCS_SE_SCT_METALGATE, m_cam_space_pos);
                }
            }
            break;
        case STATE_TURN:
            if (dec_if_above0_byte(&m_timer) != 0) {
                if (m_turn_dir != 0) {
                    m_angle.y += DEG(1.40625);
                } else {
                    m_angle.y -= DEG(1.40625);
                }
            } else {
                m_state++;
                m_flags |= MFLAG_CLIP_BEHAVIOR;
            }
            break;
        case STATE_DONE:
            break;
    }

    update_model_pos_and_rot_y();
    return 1;
}

s32 daObjSwdoor_c::init_resources_from(ResourceSpec* descriptor)
{
    m_model.set_file(dExtSimpleModel_c::load_file(*descriptor->model), 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    m_mesh_collider.set_file(
            dBgW_Kc::load_file(*descriptor->collision),
            m_clsn_mat,
            FX32_CONST(1.0),
            m_angle.y,
            *descriptor->clps
    );
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_and_angs);
    m_mesh_collider.enable_for(this);
    m_turn_dir = create_param & 1;
    m_event_bit = (create_param >> OBJ_SWDOOR_EVENT_BIT_PARAM_SHIFT) & OBJ_SWDOOR_EVENT_BIT_PARAM_MASK;
    m_state = STATE_WAIT_EVENT;
    m_timer = OBJ_SWDOOR_INIT_RESOURCES_FROM_TIMER_FRAMES;
    return 1;
}
