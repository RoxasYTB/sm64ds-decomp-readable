#include "PlayerInput.h"
extern int Link_GetPresentPlayerCount(void);
void ClearTouchInfo(void) {
    TouchInfo *p = gTouchInfo;
    int i = 0;
    if (Link_GetPresentPlayerCount() <= 0)
        return;
    do {
        p->held = 0;
        p->edge = 0;
        i++;
        p++;
    } while (i < Link_GetPresentPlayerCount());
}

u8 gTouchPoint[0x10];
