#include "engine/input/input_devices.h"

#define TOUCH_WINDOW      4
#define TOUCH_NO_COORD    0xff

void read_touch_panel(TPData* out)
{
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
        if (g_touch_sample_ring.samples[k].touch != 0)
            flag = 1;
        if (g_touch_sample_ring.samples[k].validity != 0) {
            samples[i].touch = 0;
        } else {
            samples[i].x = g_touch_sample_ring.samples[k].x;
            samples[i].y = g_touch_sample_ring.samples[k].y;
            samples[i].touch = g_touch_sample_ring.samples[k].touch;
            samples[i].validity = g_touch_sample_ring.samples[k].validity;
        }
    }
    if (samples[3].touch != 0 && samples[2].touch != 0 && samples[1].touch != 0) {
        TP_GetCalibratedPoint(&g_touch_point.latest, &samples[2]);
    } else if (samples[0].touch != 0 && samples[1].touch != 0 && samples[2].touch != 0) {
        TP_GetCalibratedPoint(&g_touch_point.latest, &samples[1]);
    } else if (flag == 0) {
        g_touch_point.latest.touch = 0;
        g_touch_point.latest.x = TOUCH_NO_COORD;
        g_touch_point.latest.y = TOUCH_NO_COORD;
        g_touch_point.latest.validity = 0;
    }
    *out = g_touch_point.latest;
}
