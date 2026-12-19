#ifndef MSL_CRITICAL_REGIONS_H
#define MSL_CRITICAL_REGIONS_H

#include "nitro/os/os_threads.h"

enum critical_regions {
    atexit_funcs_access = 0,
    malloc_pool_access = 1,
    stdin_access = 2,
    stdout_access = 3,
    stderr_access = 4,
    files_access = 5,
    console_status_access = 6,
    signal_funcs_access = 7,
    thread_access = 8,
    num_critical_regions = 9
};

#ifdef __cplusplus
extern "C" {
#endif

extern int __cs_id[num_critical_regions];
extern int __cs_ref[num_critical_regions];
extern OSMutex __cs[num_critical_regions];

#ifdef __cplusplus
}
#endif

#endif
