#ifndef SYSTEM_DISPLAY_H
#define SYSTEM_DISPLAY_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

extern u8 gBacklightEnabled;

void DisplayPowerOnStub(void);
void TurnBacklightOn(void);
void TurnBacklightOff(void);

#ifdef __cplusplus
}
#endif

#endif
