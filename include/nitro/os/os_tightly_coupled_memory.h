#ifndef NITRO_OS_TCM_H
#define NITRO_OS_TCM_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void OS_EnableDTCM(void);
u32 OS_GetDTCMAddress(void);

#ifdef __cplusplus
}
#endif

#endif
