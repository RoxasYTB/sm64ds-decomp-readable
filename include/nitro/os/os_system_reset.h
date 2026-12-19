#ifndef NITRO_OS_RESET_H
#define NITRO_OS_RESET_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void OS_InitReset(void);
void OS_ResetSystem(u32);

#ifdef __cplusplus
}
#endif

#endif
