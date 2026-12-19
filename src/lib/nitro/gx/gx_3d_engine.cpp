#include "nitro/gx/gx_3d_engine.h"
#include "nitro/gx/gx_3d_immediate.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_dma_transfer.h"

#define GX_DEPTH_MAX 0x7fff

#define GX_TOON_TABLE_SIZE   0x40
#define GX_CLEAR_COLOR_FOG   0x8000
#define GX_EDGE_COLOR_SIZE   0x10
#define GX_FOG_TABLE_SIZE    0x50
#define GX_SHININESS_ENTRIES 32

extern "C" {
extern int GXi_DmaId;
void GXi_NopClearFifo128_(unsigned addr);
}

static inline bool G3X_IsGeometryBusy(void) {
    return (REG_GXSTAT & REG_G3X_GXSTAT_B_MASK) != 0;
}

static inline void G3X_SetFifoIntrCond(int cond) {
    REG_GXSTAT = (REG_GXSTAT & ~REG_G3X_GXSTAT_FI_MASK) | (cond << REG_G3X_GXSTAT_FI_SHIFT);
}

#define G3X_POLYGON_ATTR_DEFAULT 0x001f0080

void G3X_Init(void) {
    G3X_ClearFifo();
    REG_END_VTXS = 0;
    while (G3X_IsGeometryBusy())
        ;
    REG_DISP3DCNT = 0;
    REG_GXSTAT = 0;
    REG_BG0OFS = 0;
    REG_DISP3DCNT |= REG_G3X_DISP3DCNT_GO_MASK;
    REG_DISP3DCNT |= REG_G3X_DISP3DCNT_RO_MASK;
    G3X_SetShading(GX_SHADING_TOON);
    G3X_AntiAlias(true);
    G3X_AlphaTest(false, 0);
    REG_GXSTAT |= REG_G3X_GXSTAT_SE_MASK;
    G3X_SetFifoIntrCond(GX_FIFOINTR_COND_EMPTY);
    G3X_InitMtxStack();
    REG_CLEAR_COLOR = 0;
    REG_CLEAR_DEPTH = GX_DEPTH_MAX;
    REG_CLRIMAGE_OFFSET = 0;
    REG_FOG_COLOR = 0;
    REG_FOG_OFFSET = 0;
    G2_SetBG0Priority(0);
    G3X_InitTable();
    REG_POLYGON_ATTR = G3X_POLYGON_ATTR_DEFAULT;
    reg_G3_TEXIMAGE_PARAM = 0;
    reg_G3_TEXPLTT_BASE = 0;
}

void G3X_Reset(void) {
    while (G3X_IsGeometryBusy())
        ;
    REG_GXSTAT |= REG_G3X_GXSTAT_SE_MASK;
    REG_DISP3DCNT |= REG_G3X_DISP3DCNT_GO_MASK;
    REG_DISP3DCNT |= REG_G3X_DISP3DCNT_RO_MASK;
    G3X_ResetMtxStack();
    REG_POLYGON_ATTR = G3X_POLYGON_ATTR_DEFAULT;
    reg_G3_TEXIMAGE_PARAM = 0;
    reg_G3_TEXPLTT_BASE = 0;
}

void G3X_ClearFifo(void) {
    GXi_NopClearFifo128_(REG_GXFIFO_ADDR);
    while (REG_GXSTAT & REG_G3X_GXSTAT_B_MASK)
        ;
}

void G3X_InitMtxStack(void) {
    int PV_level, PJ_level;
    REG_GXSTAT |= REG_G3X_GXSTAT_SE_MASK;
    while (G3X_GetMtxStackLevelPV(&PV_level))
        ;
    while (G3X_GetMtxStackLevelPJ(&PJ_level))
        ;
    REG_MTX_MODE = GX_MTXMODE_TEXTURE;
    REG_MTX_IDENTITY = 0;
    REG_MTX_MODE = GX_MTXMODE_PROJECTION;
    if (PJ_level != 0)
        REG_MTX_POP = PJ_level;
    REG_MTX_IDENTITY = 0;
    REG_MTX_MODE = GX_MTXMODE_POSITION_VECTOR;
    REG_MTX_POP = PV_level;
    REG_MTX_IDENTITY = 0;
}

void G3X_ResetMtxStack(void) {
    int PV_level;
    int PJ_level;
    REG_GXSTAT |= REG_G3X_GXSTAT_SE_MASK;
    while (G3X_GetMtxStackLevelPV(&PV_level))
        ;
    while (G3X_GetMtxStackLevelPJ(&PJ_level))
        ;
    REG_MTX_MODE = GX_MTXMODE_TEXTURE;
    REG_MTX_IDENTITY = 0;
    REG_MTX_MODE = GX_MTXMODE_PROJECTION;
    if (PJ_level != 0)
        REG_MTX_POP = PJ_level;
    REG_MTX_MODE = GX_MTXMODE_POSITION_VECTOR;
    REG_MTX_POP = PV_level;
    REG_MTX_IDENTITY = 0;
}

void G3X_SetFog(int enable, int fogMode, int fogSlope, int fogOffset) {
    if (enable) {
        REG_FOG_OFFSET = (u16)fogOffset;
        REG_DISP3DCNT =
            (fogSlope << REG_G3X_DISP3DCNT_FOG_SHIFT_SHIFT) |
            (fogMode << REG_G3X_DISP3DCNT_FMOD_SHIFT) | REG_G3X_DISP3DCNT_FME_MASK |
            (REG_DISP3DCNT & ~(REG_G3X_DISP3DCNT_FOG_SHIFT_MASK | REG_G3X_DISP3DCNT_FMOD_MASK |
                               REG_G3X_DISP3DCNT_RO_MASK | REG_G3X_DISP3DCNT_GO_MASK));
    } else {
        REG_DISP3DCNT =
            REG_DISP3DCNT & (u16) ~(REG_G3X_DISP3DCNT_FME_MASK | REG_G3X_DISP3DCNT_RO_MASK |
                                    REG_G3X_DISP3DCNT_GO_MASK);
    }
}

void G3X_SetFogTable(void *fogTable) {
    MI_Copy32B(fogTable, (void *)REG_FOG_TABLE_ADDR);
}

void G3X_SetToonTable(void *toonTable) {
    MI_CpuCopy16(toonTable, (void *)REG_TOON_TABLE_ADDR, GX_TOON_TABLE_SIZE);
}

void G3X_SetClearColor(unsigned short color, int alpha, int depth, int polygonID, int fog) {
    unsigned int val = (color | (alpha << 16)) | (polygonID << 24);
    if (fog)
        val |= GX_CLEAR_COLOR_FOG;
    REG_CLEAR_COLOR = val;
    REG_CLEAR_DEPTH = (unsigned short)depth;
}

void G3X_InitTable(void) {
    int i;
    if (GXi_DmaId != GX_DMA_NOT_USE) {
        MI_DmaClear32Async(GXi_DmaId, (void *)REG_EDGE_COLOR_ADDR, GX_EDGE_COLOR_SIZE, 0, 0);
        MI_DmaClear32(GXi_DmaId, (void *)REG_FOG_TABLE_ADDR, GX_FOG_TABLE_SIZE);
    } else {
        volatile int a = 0;
        volatile int b;
        MI_CpuFill32((void *)REG_EDGE_COLOR_ADDR, a, GX_EDGE_COLOR_SIZE);
        b = 0;
        MI_CpuFill32((void *)REG_FOG_TABLE_ADDR, b, GX_FOG_TABLE_SIZE);
    }
    for (i = 0; i < GX_SHININESS_ENTRIES; i++)
        REG_SHININESS = 0;
}

int G3X_GetMtxStackLevelPV(int *level) {
    if (REG_GXSTAT & REG_G3X_GXSTAT_SB_MASK)
        return -1;
    *level = (REG_GXSTAT & REG_G3X_GXSTAT_PV_MASK) >> REG_G3X_GXSTAT_PV_SHIFT;
    return 0;
}

int G3X_GetMtxStackLevelPJ(int *level) {
    if (REG_GXSTAT & REG_G3X_GXSTAT_SB_MASK)
        return -1;
    *level = (REG_GXSTAT & REG_G3X_GXSTAT_PJ_MASK) >> REG_G3X_GXSTAT_PJ_SHIFT;
    return 0;
}

void G3X_SetHOffset(int hOffset) {
    REG_BG0OFS = hOffset;
}
