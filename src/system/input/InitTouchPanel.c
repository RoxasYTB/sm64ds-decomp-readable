#include "nitro/spi/tp.h"
#include "nitro/os/system.h"

extern TPCalibrateParam gTouchCalibration;
extern volatile TPData gTouchSampleRing[9];

/* Touch-panel setup at boot (InitGame): TP_Init, TP_GetUserInfo and
   TP_SetCalibrateParam on the calibration gTouchCalibration, then the SDK's
   synchronous TP_RequestSetStability(3, 30) and TP_RequestAutoSamplingStart
   at V-count 0, four samples a frame, into the nine-entry ring
   gTouchSampleRing that ReadTouchPanel reads. An error from either crashes. */
void InitTouchPanel(void)
{
    TP_Init();
    TP_GetUserInfo(&gTouchCalibration);
    TP_SetCalibrateParam(&gTouchCalibration);
    if (TP_RequestSetStability(3, 30) != 0)
        OS_Terminate();
    if (TP_RequestAutoSamplingStart(0, 4, (TPData *)gTouchSampleRing, 9) != 0)
        OS_Terminate();
}

/* The nine-entry auto-sampling ring ReadTouchPanel reads: nine TPData,
   0x48 bytes. The words the ROM keeps right after it (gActivePlayerSlot on) are
   the player-slot, pad and heap data of other translation units. */
volatile TPData gTouchSampleRing[9];
