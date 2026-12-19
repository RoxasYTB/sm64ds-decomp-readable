#include "engine/input/input_devices.h"
#include "nitro/os/os_cpu_mode.h"

#define TOUCH_SAMPLES_PER_FRAME 4
#define TOUCH_STABILITY_RETRY   3
#define TOUCH_STABILITY_RANGE   30

void InitTouchPanel(void)
{
    TP_Init();
    TP_GetUserInfo(&gTouchCalibration);
    TP_SetCalibrateParam(&gTouchCalibration);
    if (TP_RequestSetStability(TOUCH_STABILITY_RETRY, TOUCH_STABILITY_RANGE) != 0)
        OS_Terminate();
    if (TP_RequestAutoSamplingStart(0, TOUCH_SAMPLES_PER_FRAME, const_cast<TPData *>(gTouchSampleRing.samples), TOUCH_RING_SIZE) != 0)
        OS_Terminate();
}

volatile TouchSampleRing gTouchSampleRing;
