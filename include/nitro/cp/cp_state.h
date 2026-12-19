#ifndef NITRO_CP_CONTEXT_H
#define NITRO_CP_CONTEXT_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CPContext {
    u64 div_numer;
    u64 div_denom;
    u64 sqrt;
    u16 div_mode;
    u16 sqrt_mode;
} CPContext;

void CP_SaveContext(CPContext *);
void CPi_RestoreContext(const CPContext *);

#ifdef __cplusplus
}
#endif

typedef char CPContext_size_must_be_0x1c[sizeof(CPContext) == 0x1c ? 1 : -1];

#endif
