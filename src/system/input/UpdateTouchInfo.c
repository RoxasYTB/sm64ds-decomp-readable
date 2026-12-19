#include "types.h"
#include "PlayerInput.h"
#include "nitro/spi/tp.h"

#define TOUCH_PLAYERS 4

extern TPData *Link_GetPlayerTouch(int idx);

void UpdateTouchInfo(void)
{
    TouchInfo *p = gTouchInfo;
    int i;
    for (i = 0; i < TOUCH_PLAYERS; i++) {
        TPData *s = Link_GetPlayerTouch(i);
        p->edge = (u8)(s->touch ^ p->held);
        p->held = (u8)s->touch;
        p->x = (u8)s->x;
        p->y = (u8)s->y;
        p++;
    }
}
