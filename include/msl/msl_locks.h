#ifndef MSL_CRITICAL_REGIONS_H
#define MSL_CRITICAL_REGIONS_H

#include "nitro/os/os_threads.h"

enum MslLockRegion {
    MSL_LOCK_ATEXIT_FUNCS = 0,
    MSL_LOCK_MALLOC_POOL = 1,
    MSL_LOCK_STDIN = 2,
    MSL_LOCK_STDOUT = 3,
    MSL_LOCK_STDERR = 4,
    MSL_LOCK_FILES = 5,
    MSL_LOCK_CONSOLE_STATUS = 6,
    MSL_LOCK_SIGNAL_FUNCS = 7,
    MSL_LOCK_THREAD = 8,
    MSL_LOCK_REGION_COUNT = 9
};

#ifdef __cplusplus
extern "C" {
#endif

extern int __cs_id[MSL_LOCK_REGION_COUNT];
extern int __cs_ref[MSL_LOCK_REGION_COUNT];
extern OSMutex __cs[MSL_LOCK_REGION_COUNT];

#ifdef __cplusplus
}
#endif

#endif
