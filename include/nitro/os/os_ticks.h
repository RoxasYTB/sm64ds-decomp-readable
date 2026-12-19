#ifndef NITRO_OS_TICK_H
#define NITRO_OS_TICK_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void OS_InitTick(void);
s64 OS_GetTick(void);

#ifdef __cplusplus
}
#endif

#endif
