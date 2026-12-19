/* Rebuild the four per-player touch records described in PlayerInput.h from
 * the sample Link_GetPlayerTouch returns for each player: held, edge (old held ^ new
 * held), x and y, each truncated to a byte. */
#include "types.h"
#include "PlayerInput.h"
#include "nitro/spi/tp.h"

#define TOUCH_PLAYERS 4 /* gTouchInfo has one record per player */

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
