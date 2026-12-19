#ifndef NITRO_CARD_PULLOUT_H
#define NITRO_CARD_PULLOUT_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*CARDPulledOutCallback)(void);

void CARD_InitPulledOutCallback(void);
void CARD_SetPulledOutCallback(CARDPulledOutCallback);
void CARD_TerminateForPulledOut(void);

#ifdef __cplusplus
}
#endif

#endif
