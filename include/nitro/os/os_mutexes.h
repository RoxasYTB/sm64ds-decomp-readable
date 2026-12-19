#ifndef NITRO_OS_MUTEX_H
#define NITRO_OS_MUTEX_H

#include "nitro/os/os_threads.h"

#ifdef __cplusplus
extern "C" {
#endif

void OS_InitMutex(OSMutex *);
void OS_LockMutex(OSMutex *);
void OS_UnlockMutex(OSMutex *);
int OS_TryLockMutex(OSMutex *);
void OSi_UnlockAllMutex(OSThread *);

#ifdef __cplusplus
}
#endif

#endif
