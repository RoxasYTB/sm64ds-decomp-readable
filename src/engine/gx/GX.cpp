/* GX -- 3D VRAM uploads (the Nitro SDK's gx_load3d.c).
 * Owns .text 0x020568cc..0x02056c1c: the texture and texture-palette upload
 * family (GX_EndLoadTexPltt .. GX_BeginLoadTex). Below sits GX_LoadBGPltt at
 * 0x02056870, the last function of gx_load2d.c (src/engine/gx/GXS.cpp);
 * above is GX_SendFifo48B at 0x02056c1c.
 *
 * A Begin call takes the texture (or texture-palette) banks into LCDC mode and
 * records where their slots appear there; Load copies into that window; End
 * waits for the copy and gives the banks back.
 */
#include "types.h"
#include "nitro/gx/gx_load.h"
#include "nitro/gx/gx_vramcnt.h"
#include "private/gxdma.h"

/* One row per texture-bank combination (GX_ResetBankForTex's result): the
 * LCDC addresses of the texture slots' first and second blocks and the size of
 * the first block, all in 4 KiB units. */
typedef struct {
    u16 blk1;
    u16 blk2;
    u16 szBlk1;
} GXTexStartAddr;

extern int GXi_DmaId;                        // RENDER_DMA_CHANNEL: DMA channel number, -1 if none
extern const u16 sTexPlttStartAddrTable[8];           // texture-palette LCDC block, by bank combination
extern const GXTexStartAddr sTexStartAddrTable[]; // texture blocks, by bank combination

extern "C" {

u32 sTexLCDCBlk1; // texture slots' first LCDC block
u32 sSzTexBlk1; // size of the first block
u32 sTexLCDCBlk2; // texture slots' second LCDC block, 0 if contiguous
u32 sTex; // texture banks taken by BeginLoadTex
int sTexPltt; // texture-palette banks taken by BeginLoadTexPltt
u32 sTexPlttLCDCBlk; // texture-palette slots' LCDC block

void GX_BeginLoadTex() {
    sTex = GX_ResetBankForTex();
    sTexLCDCBlk1 = sTexStartAddrTable[sTex].blk1 << 12;
    sTexLCDCBlk2 = sTexStartAddrTable[sTex].blk2 << 12;
    sSzTexBlk1 = sTexStartAddrTable[sTex].szBlk1 << 12;
}

// A copy that straddles the end of the first block is split into two. That
// branch tests the DMA channel once for both halves rather than going
// through the GXi_ helpers, which would test it again before the second.
void GX_LoadTex(const void *pSrc, u32 destSlotAddr, u32 szByte) {
    void *pLCDC;
    if (sTexLCDCBlk2 == 0) {
        pLCDC = (void *)(sTexLCDCBlk1 + destSlotAddr);
    } else if (destSlotAddr + szByte < sSzTexBlk1) {
        pLCDC = (void *)(sTexLCDCBlk1 + destSlotAddr);
    } else if (destSlotAddr >= sSzTexBlk1) {
        pLCDC = (void *)(sTexLCDCBlk2 + destSlotAddr - sSzTexBlk1);
    } else {
        void *pLCDC2 = (void *)sTexLCDCBlk2;
        u32 sz = sSzTexBlk1 - destSlotAddr;
        pLCDC = (void *)(sTexLCDCBlk1 + destSlotAddr);
        if (GXi_DmaId != GX_DMA_NOT_USE) {
            MI_DmaCopy32(GXi_DmaId, pSrc, pLCDC, sz);
            MI_DmaCopy32Async(GXi_DmaId, (const u8 *)pSrc + sz, pLCDC2, szByte - sz, 0, 0);
        } else {
            MI_CpuCopy32(pSrc, pLCDC, sz);
            MI_CpuCopy32((const u8 *)pSrc + sz, pLCDC2, szByte - sz);
        }
        return;
    }
    GXi_DmaCopy32Async(GXi_DmaId, pSrc, pLCDC, szByte, 0, 0);
}

void GX_EndLoadTex() {
    GXi_WaitDma(GXi_DmaId);
    GX_SetBankForTex(sTex);
    sTexLCDCBlk1 = sTexLCDCBlk2 = sSzTexBlk1 = 0;
    sTex = 0;
}

void GX_BeginLoadTexPltt() {
    sTexPltt = GX_ResetBankForTexPltt();
    sTexPlttLCDCBlk = sTexPlttStartAddrTable[sTexPltt >> 4] << 12;
}

void GX_LoadTexPltt(const void *pSrc, u32 destSlotAddr, u32 szByte) {
    GXi_DmaCopy32Async(GXi_DmaId, pSrc, (void *)(sTexPlttLCDCBlk + destSlotAddr), szByte, 0, 0);
}

void GX_EndLoadTexPltt() {
    GXi_WaitDma(GXi_DmaId);
    GX_SetBankForTexPltt(sTexPltt);
    sTexPltt = 0;
    sTexPlttLCDCBlk = 0;
}

} // extern "C"
/* Texture-palette VRAM bases, indexed by the bank nibble. */
extern const u16 sTexPlttStartAddrTable[8] = {
    0, 0x6880, 0x6890, 0x6880, 0x6894, 0, 0x6890, 0x6880,
};

/* Where each texture-bank combination's two slots live in LCDC space, in
   4 KiB units, indexed by GX_ResetBankForTex's result. */
const GXTexStartAddr sTexStartAddrTable[16] = {
    {0x0000, 0x0000, 0x0000}, {0x6800, 0x0000, 0x0000}, {0x6820, 0x0000, 0x0000},
    {0x6800, 0x0000, 0x0000}, {0x6840, 0x0000, 0x0000}, {0x6800, 0x6840, 0x0020},
    {0x6820, 0x0000, 0x0000}, {0x6800, 0x0000, 0x0000}, {0x6860, 0x0000, 0x0000},
    {0x6800, 0x6860, 0x0020}, {0x6820, 0x6860, 0x0020}, {0x6800, 0x6860, 0x0040},
    {0x6840, 0x0000, 0x0000}, {0x6800, 0x6840, 0x0020}, {0x6820, 0x0000, 0x0000},
    {0x6800, 0x0000, 0x0000},
};
