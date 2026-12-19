#ifndef SYSTEM_INPUT_H
#define SYSTEM_INPUT_H

#include "types.h"
#include "PlayerInput.h"
#include "private/controller_input.h"
#include "nitro/spi/tp.h"

#define PAD_PLAYERS 4
#define TOUCH_PLAYERS 4
#define TOUCH_RING_SIZE 9

typedef struct TouchSampleRing {
    TPData samples[TOUCH_RING_SIZE];
} TouchSampleRing;

typedef struct TouchPointSlots {
    TPData latest;
    TPData spare;
} TouchPointSlots;

#ifdef __cplusplus
extern "C" {
#endif

extern PadData gPadData[PAD_PLAYERS];
extern u16 gPreviousKeys[PAD_PLAYERS];
extern u16 gReleasedKeys[PAD_PLAYERS];
extern u8 gSoftResetComboPressed;

extern TPCalibrateParam gTouchCalibration;
extern volatile TouchSampleRing gTouchSampleRing;
extern TouchPointSlots gTouchPoint;

void ClearPadData(void);
void UpdatePadData(void);

void InitTouchPanel(void);
void ReadTouchPanel(TPData *);
void ClearTouchInfo(void);
void UpdateTouchInfo(void);

#ifdef __cplusplus
}
#endif

#endif
