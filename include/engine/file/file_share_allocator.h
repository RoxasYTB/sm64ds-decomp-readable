#ifndef FILE_SHARE_ALLOC_H
#define FILE_SHARE_ALLOC_H

#include "engine/file/file_share_table.h"
#include "nitro/os/os_cpu_mode.h"

static inline void *wf_si_alloc(unsigned int size) {
    OSIntrMode saved = OS_DisableInterrupts();
    void *p = g_wfs_work.alloc_func(g_wfs_work.alloc_arg, size, 0);
    OS_RestoreInterrupts(saved);
    return p;
}

static inline void wf_si_free(void *p) {
    if (p != 0) {
        OSIntrMode saved = OS_DisableInterrupts();
        g_wfs_work.alloc_func(g_wfs_work.alloc_arg, 0, p);
        OS_RestoreInterrupts(saved);
    }
}

#endif
