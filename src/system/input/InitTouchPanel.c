#include "nitro/spi/tp.h"
#include "nitro/os/system.h"

#define TOUCH_SAMPLES_PER_FRAME 4
#define TOUCH_RING_SIZE         9

extern TPCalibrateParam gTouchCalibration;
extern volatile TPData gTouchSampleRing[9];

void InitTouchPanel(void)
{
    TP_Init();
    TP_GetUserInfo(&gTouchCalibration);
    TP_SetCalibrateParam(&gTouchCalibration);
    if (TP_RequestSetStability(3, 30) != 0)
        OS_Terminate();
    if (TP_RequestAutoSamplingStart(0, TOUCH_SAMPLES_PER_FRAME, (TPData *)gTouchSampleRing, TOUCH_RING_SIZE) != 0)
        OS_Terminate();
}

volatile TPData gTouchSampleRing[9];
