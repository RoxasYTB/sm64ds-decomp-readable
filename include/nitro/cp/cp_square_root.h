#ifndef NITRO_CP_SQRT_H
#define NITRO_CP_SQRT_H

#include "base_types.h"
#include "nitro/hw/io_registers.h"

#define CP_SQRT_32BIT_MODE 0
#define CP_SQRT_64BIT_MODE 1

static inline void CP_SetSqrtImm64(u64 param) {
    u16 ime = REG_IME;
    REG_IME = 0;
    *(volatile u64 *)REG_SQRT_PARAM_ADDR = param;
    (void)REG_IME;
    REG_IME = ime;
}

static inline void CP_SetSqrtImm32(u32 param) {
    u16 ime = REG_IME;
    REG_IME = 0;
    *(volatile u32 *)REG_SQRT_PARAM_ADDR = param;
    (void)REG_IME;
    REG_IME = ime;
}

static inline void CP_SetSqrt64(u64 param) {
    u16 ime = REG_IME;
    REG_IME = 0;
    REG_SQRTCNT = CP_SQRT_64BIT_MODE;
    *(volatile u64 *)REG_SQRT_PARAM_ADDR = param;
    (void)REG_IME;
    REG_IME = ime;
}

static inline void CP_SetSqrt32(u32 param) {
    u16 ime = REG_IME;
    REG_IME = 0;
    REG_SQRTCNT = CP_SQRT_32BIT_MODE;
    *(volatile u32 *)REG_SQRT_PARAM_ADDR = param;
    (void)REG_IME;
    REG_IME = ime;
}

static inline s32 CP_IsSqrtBusy(void) {
    return REG_SQRTCNT & REG_CP_SQRTCNT_BUSY_MASK;
}

static inline void CP_WaitSqrt(void) {
    while (CP_IsSqrtBusy()) {
    }
}

static inline u32 CP_GetSqrtResultImm32(void) {
    return REG_SQRT_RESULT;
}

static inline u32 CP_GetSqrtResult32(void) {
    CP_WaitSqrt();
    return CP_GetSqrtResultImm32();
}

#endif
