#include "types.h"
#include "nitro/spi/tp.h"

#define TOUCH_WINDOW      4
#define TOUCH_RING_SIZE   9
#define TOUCH_NO_COORD    0xff

extern volatile TPData gTouchSampleRing[];
extern TPData gTouchPoint;

void ReadTouchPanel(TPData *out) {
    TPData samples[TOUCH_WINDOW];
    int i;
    int flag;
    int idx;

    idx = TP_GetLatestIndexInAuto();
    flag = 0;
    for (i = 0; i < TOUCH_WINDOW; i++) {
        int k = idx - TOUCH_WINDOW + i;
        if (k < 0)
            k += TOUCH_RING_SIZE;
        if (gTouchSampleRing[k].touch != 0)
            flag = 1;
        if (gTouchSampleRing[k].validity != 0) {
            samples[i].touch = 0;
        } else {
            samples[i].x = gTouchSampleRing[k].x;
            samples[i].y = gTouchSampleRing[k].y;
            samples[i].touch = gTouchSampleRing[k].touch;
            samples[i].validity = gTouchSampleRing[k].validity;
        }
    }

    if (samples[3].touch != 0 && samples[2].touch != 0 && samples[1].touch != 0) {
        TP_GetCalibratedPoint(&gTouchPoint, &samples[2]);
    } else if (samples[0].touch != 0 && samples[1].touch != 0 && samples[2].touch != 0) {
        TP_GetCalibratedPoint(&gTouchPoint, &samples[1]);
    } else if (flag == 0) {
        gTouchPoint.touch = 0;
        gTouchPoint.x = TOUCH_NO_COORD;
        gTouchPoint.y = TOUCH_NO_COORD;
        gTouchPoint.validity = 0;
    }

    *out = gTouchPoint;
}
