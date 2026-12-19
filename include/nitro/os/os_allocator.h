#ifndef NITRO_OS_ALLOC_H
#define NITRO_OS_ALLOC_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef int OSHeapHandle;

void *OS_AllocFromHeap(int, OSHeapHandle, u32);
void OS_FreeToHeap(int, OSHeapHandle, void *);

#ifdef __cplusplus
}
#endif

#endif
