#ifndef NITRO_GX_GXASM_H
#define NITRO_GX_GXASM_H

#include "nitro/mi/mi_memory_ops.h"

#ifdef __cplusplus
extern "C" {
#endif

void GX_SendFifo48B(const void *, void *);

#ifdef __cplusplus
}
#endif

static inline void GX_SendFifo36B(const void *pSrc, void *pDest) {
    MI_Copy36B(pSrc, pDest);
}

#endif
