#include "menu/hud/touch_icon.h"
#include "game/player/player_controls.h"
#include "engine/link/wireless_settings.h"

extern int g_frame_step;

#define DTHICON_TOUCH_ON_BEGIN 1
#define DTHICON_TOUCH_ON_ENTER 2

void dThIcon_c::place_at(int kind, s16 x, s16 y, s16 half_w, s16 half_h)
{
    m_touch_kind = kind;
    m_x = x;
    m_y = y;
    m_half_w = half_w;
    m_half_h = half_h;
    m_press_timer = 0;
    m_on = 0;
    m_pen_inside = 0;
    if (m_touch_kind >= 1)
        m_ready = 1;
    m_press_time = 10;
}

void dThIcon_c::behavior()
{
    if (m_press_timer <= 0)
        return;

    m_press_timer -= g_frame_step;
    if (m_press_timer > 0)
        return;

    if (m_on != 0)
        m_on = 0;
    else
        m_on = 1;

    if (m_touch_kind >= 1)
        m_ready = 1;
}

void dThIcon_c::render()
{ }

int dThIcon_c::touch_area_update(int player)
{
    int fired;
    int inside;
    int dx, dy;
    int kind;

    if (this->m_ready == 0)
        return 0;
    if (player < 0)
        player = get_local_player_id();
    fired = 0;
    inside = 0;
    if (g_touch_info[player].held != 0) {
        dx = g_touch_info[player].x - this->m_x;
        dy = g_touch_info[player].y - this->m_y;
        if (dx >= -this->m_half_w && dx <= this->m_half_w && dy >= -this->m_half_h && dy <= this->m_half_h)
            inside = 1;
    }
    if (inside != 0) {
        kind = this->m_touch_kind;
        if ((kind == DTHICON_TOUCH_ON_BEGIN && g_touch_info[player].edge != 0)
            || (kind == DTHICON_TOUCH_ON_ENTER && this->m_pen_inside == 0))
            fired = 1;
    }
    this->m_pen_inside = inside;
    return fired;
}

void dThIcon_c::select()
{
    if (m_on == 0) {
        m_on = 1;
        return;
    }
    press();
}
