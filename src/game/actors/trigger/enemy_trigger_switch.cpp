#include "game/actors/trigger/enemy_trigger_switch.h"
#include "game/actors/trigger/enemy_spawn_trigger.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_simple.h"
#include "game/stage/stage_events.h"
#include "game/actors/enemy/bob_omb.h"

#define ESWITCH_EVENT_MASK 0x1f
#define ESWITCH_DEFAULT_HOLD 150
#define ESWITCH_ACTOR_BOMBHEI 0xce
#define ESWITCH_SPAWN_PARAM 4

extern ModelFileRef g_bombhei_model_file;

daESwitch_c* da_e_switch_c_class_init()
{
    return new daESwitch_c;
}

daECreate_c* da_e_create_c_class_init()
{
    return new daECreate_c;
}

int daESwitch_c::init_resources()
{
    md_cc_ac_c.init(
            this, ((m_angle.x + 1) * 100) << 12, ((m_angle.y + 1) * 200) << 12, DCC_CHAR_MOVEMENT, DCC_PLAYER
    );
    mEventID = create_param & ESWITCH_EVENT_MASK;
    m_is_reusable = (create_param >> 5) & 1;
    if (m_angle.z <= 0)
        m_hold_duration = ESWITCH_DEFAULT_HOLD;
    else
        m_hold_duration = m_angle.z;
    m_hold_timer = 0;
    Event::clear_bit(mEventID);
    return 1;
}

int daECreate_c::init_resources()
{
    m_actor_to_spawn = ESWITCH_ACTOR_BOMBHEI;
    m_event_bit = m_angle.z & ESWITCH_EVENT_MASK;
    m_previous_event_bit = Event::get_bit(m_event_bit);
    dExtSimpleModel_c::load_file(g_bombhei_model_file);
    return 1;
}

int daECreate_c::cleanup_resources()
{
    g_bombhei_model_file.release();
    return 1;
}

int daESwitch_c::behavior()
{
    if (m_hold_timer != 0) {
        --m_hold_timer;
        if (m_hold_timer == 0) {
            md_cc_ac_c.flags &= ~DCC_DISABLED;
            Event::clear_bit(mEventID);
        }
    }
    if (md_cc_ac_c.other_owner != 0) {
        md_cc_ac_c.flags |= DCC_DISABLED;
        Event::set_bit(mEventID);
        if (m_is_reusable != 0)
            m_hold_timer = m_hold_duration;
        else
            mark_for_destruction();
    }
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daECreate_c::behavior()
{
    if (Event::get_bit(m_event_bit) && m_previous_event_bit == 0) {
        daBmb_c* actor = (daBmb_c*)dActor_c::spawn(
                m_actor_to_spawn, ESWITCH_SPAWN_PARAM, m_pos, &m_prev_angle, m_area_id, -1
        );
        if (actor != 0)
            actor->chase_closest_player();
    }
    m_previous_event_bit = Event::get_bit(m_event_bit);
    return 1;
}

int daESwitch_c::cleanup_resources()
{
    Event::clear_bit(mEventID);
    return 1;
}
