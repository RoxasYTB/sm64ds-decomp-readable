#include "base_types.h"
#include "nitro/hw/io_registers.h"
#include "nitro/cp/cp_state.h"

void CP_SaveContext(CPContext *context) {
    context->div_numer = *(volatile u64 *)REG_DIV_NUMER_ADDR;
    context->div_denom = *(volatile u64 *)REG_DIV_DENOM_ADDR;
    context->div_mode = (u16)(REG_DIVCNT & REG_CP_DIVCNT_MODE_MASK);
    context->sqrt = *(volatile u64 *)REG_SQRT_PARAM_ADDR;
    context->sqrt_mode = (u16)(REG_SQRTCNT & REG_CP_SQRTCNT_MODE_MASK);
}

void CPi_RestoreContext(const CPContext *context) {
    *(volatile u64 *)REG_DIV_NUMER_ADDR = context->div_numer;
    *(volatile u64 *)REG_DIV_DENOM_ADDR = context->div_denom;
    REG_DIVCNT = context->div_mode;
    *(volatile u64 *)REG_SQRT_PARAM_ADDR = context->sqrt;
    REG_SQRTCNT = context->sqrt_mode;
}
