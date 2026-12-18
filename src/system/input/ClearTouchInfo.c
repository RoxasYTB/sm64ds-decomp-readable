/* Clear the held and edge bytes of the touch record (gTouchInfo,
   PlayerInput.h) of each player present (Link_GetPresentPlayerCount). The
   soft reset (UpdateSoftReset in func_0202345c.cpp) runs it every frame
   while a reset is pending. */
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

/* The calibrated touch point and the user calibration record the TP setup
   writes. One object; gTouchCalibration is an interior label. */
u8 gTouchPoint[0x10];
