#include "engine/input/input_devices.h"
#include "engine/link/wireless_session.h"

void clear_touch_info(void)
{
    TouchSample* p = g_touch_info;
    int i = 0;
    if (link_get_present_player_count() <= 0)
        return;
    do {
        p->held = 0;
        p->edge = 0;
        i++;
        p++;
    } while (i < link_get_present_player_count());
}

TouchPointSlots g_touch_point;
