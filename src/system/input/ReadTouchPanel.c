#include "types.h"
#include "nitro/spi/tp.h"

extern volatile TPData gTouchSampleRing[];
extern TPData gTouchPoint;

/* Read the touch panel through the auto-sampling ring InitTouchPanel starts
   (gTouchSampleRing, nine samples, four samples a frame). Of the four samples
   before the latest index (TP_GetLatestIndexInAuto), an invalid one counts
   as untouched. The newest run of three touched samples has its middle one
   calibrated into gTouchPoint (TP_GetCalibratedPoint); with no touch at
   all it becomes a release at (0xff, 0xff), and anything in between keeps
   the last point.
   func_0203df40 copies the result into the local input record. */
void ReadTouchPanel(TPData *out) {
    TPData samples[4];
    int i;
    int flag;
    int idx;

    idx = TP_GetLatestIndexInAuto();
    flag = 0;
    for (i = 0; i < 4; i++) {
        int k = idx - 4 + i;
        if (k < 0)
            k += 9;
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
        gTouchPoint.x = 0xff;
        gTouchPoint.y = 0xff;
        gTouchPoint.validity = 0;
    }

    *out = gTouchPoint;
}
