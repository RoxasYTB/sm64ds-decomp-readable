#ifndef ISDBGLIB_H
#define ISDBGLIB_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    OVERLAYPROC_ARM9,
    OVERLAYPROC_ARM7
} OverlayInitProc;

int _ISDbgLib_RegistOverlayInfo(OverlayInitProc, u32, u32, u32);
int _ISDbgLib_UnregistOverlayInfo(OverlayInitProc, u32, u32);

#ifdef __cplusplus
}
#endif

#endif
