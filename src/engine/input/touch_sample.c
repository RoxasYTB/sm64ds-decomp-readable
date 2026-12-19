#include "engine/input/input_devices.h"

#define TOUCH_WINDOW      4
#define TOUCH_NO_COORD    0xff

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
        if (gTouchSampleRing.samples[k].touch != 0)
            flag = 1;
        if (gTouchSampleRing.samples[k].validity != 0) {
            samples[i].touch = 0;
        } else {
            samples[i].x = gTouchSampleRing.samples[k].x;
            samples[i].y = gTouchSampleRing.samples[k].y;
            samples[i].touch = gTouchSampleRing.samples[k].touch;
            samples[i].validity = gTouchSampleRing.samples[k].validity;
        }
    }
    if (samples[3].touch != 0 && samples[2].touch != 0 && samples[1].touch != 0) {
        TP_GetCalibratedPoint(&gTouchPoint.latest, &samples[2]);
    } else if (samples[0].touch != 0 && samples[1].touch != 0 && samples[2].touch != 0) {
        TP_GetCalibratedPoint(&gTouchPoint.latest, &samples[1]);
    } else if (flag == 0) {
        gTouchPoint.latest.touch = 0;
        gTouchPoint.latest.x = TOUCH_NO_COORD;
        gTouchPoint.latest.y = TOUCH_NO_COORD;
        gTouchPoint.latest.validity = 0;
    }
    *out = gTouchPoint.latest;
}
