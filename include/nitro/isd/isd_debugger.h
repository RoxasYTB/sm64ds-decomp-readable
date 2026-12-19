#ifndef ISDBGLIB_H
#define ISDBGLIB_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    OVERLAYPROC_ARM9,
    OVERLAYPROC_ARM7
} OVERLAYPROC;

int _ISDbgLib_RegistOverlayInfo(OVERLAYPROC, u32, u32, u32);
int _ISDbgLib_UnregistOverlayInfo(OVERLAYPROC, u32, u32);

#ifdef __cplusplus
}
#endif

#endif
