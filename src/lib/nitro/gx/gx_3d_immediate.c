#include "base_types.h"
#include "nitro/gx/gx_3d.h"
#include "nitro/gx/gx_asm_helpers.h"
#include "nitro/hw/io_registers.h"

void G3_LoadMtx43(int *m) {
    REG_GXFIFO = G3OP_MTX_LOAD_4x3;
    GX_SendFifo48B(m, (void *)&REG_GXFIFO);
}

void G3_MultMtx43(int *m) {
    REG_GXFIFO = G3OP_MTX_MULT_4x3;
    GX_SendFifo48B(m, (void *)&REG_GXFIFO);
}

void G3_MultMtx33(int *m) {
    REG_GXFIFO = G3OP_MTX_MULT_3x3;
    GX_SendFifo36B(m, (void *)&REG_GXFIFO);
}

void G3_MultTransMtx33(int *mtx, int *trans) {
    REG_GXFIFO = G3OP_MTX_MULT_4x3;
    GX_SendFifo36B(mtx, (void *)&REG_GXFIFO);
    REG_GXFIFO = trans[0];
    REG_GXFIFO = trans[1];
    REG_GXFIFO = trans[2];
}
