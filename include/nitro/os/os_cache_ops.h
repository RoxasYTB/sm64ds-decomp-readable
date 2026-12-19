#ifndef NITRO_OS_CACHE_H
#define NITRO_OS_CACHE_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void DC_StoreAll(void);
void DC_FlushAll(void);
void DC_InvalidateRange(void *, u32);
void DC_StoreRange(void *, u32);
void DC_FlushRange(const void *, u32);
void DC_WaitWriteBufferEmpty(void);
void IC_InvalidateRange(void *, u32);

#ifdef __cplusplus
}
#endif

#endif
