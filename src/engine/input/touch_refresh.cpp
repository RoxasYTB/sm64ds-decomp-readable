#include "engine/input/input_devices.h"
#include "engine/link/wireless_session.h"

void update_touch_info(void)
{
    TouchSample* p = g_touch_info;
    int i;
    for (i = 0; i < TOUCH_PLAYERS; i++) {
        TPData* s = link_get_player_touch(i);
        p->edge = (u8)(s->touch ^ p->held);
        p->held = (u8)s->touch;
        p->x = (u8)s->x;
        p->y = (u8)s->y;
        p++;
    }
}
