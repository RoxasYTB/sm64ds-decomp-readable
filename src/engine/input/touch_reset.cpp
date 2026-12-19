#include "engine/input/input_devices.h"
#include "engine/link/wireless_session.h"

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

TouchPointSlots gTouchPoint;
