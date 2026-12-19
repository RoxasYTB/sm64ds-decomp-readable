#ifndef FILE_SHARE_ALLOC_H
#define FILE_SHARE_ALLOC_H

#include "private/arm9_a1fc0_file_share.h"
#include "nitro/os/system.h"

static inline void *WFSi_Alloc(unsigned int size) {
    OSIntrMode saved = OS_DisableInterrupts();
    void *p = gWfsWork.alloc_func(gWfsWork.alloc_arg, size, 0);
    OS_RestoreInterrupts(saved);
    return p;
}

static inline void WFSi_Free(void *p) {
    if (p != 0) {
        OSIntrMode saved = OS_DisableInterrupts();
        gWfsWork.alloc_func(gWfsWork.alloc_arg, 0, p);
        OS_RestoreInterrupts(saved);
    }
}

#endif
