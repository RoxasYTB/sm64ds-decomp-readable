#include "base_types.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_dma_transfer.h"

typedef struct {
    u16 blk1;
    u16 blk2;
    u16 szBlk1;
} GXTexStartAddr;

extern int GXi_DmaId;
extern const u16 sTexPlttStartAddrTable[8];
extern const GXTexStartAddr sTexStartAddrTable[];

u32 sTexLCDCBlk1;
u32 sSzTexBlk1;
u32 sTexLCDCBlk2;
u32 sTex;
int sTexPltt;
u32 sTexPlttLCDCBlk;

void GX_BeginLoadTex()
{
    sTex = GX_ResetBankForTex();
    sTexLCDCBlk1 = sTexStartAddrTable[sTex].blk1 << 12;
    sTexLCDCBlk2 = sTexStartAddrTable[sTex].blk2 << 12;
    sSzTexBlk1 = sTexStartAddrTable[sTex].szBlk1 << 12;
}

void GX_LoadTex(const void* pSrc, u32 destSlotAddr, u32 szByte)
{
    void* pLCDC;
    if (sTexLCDCBlk2 == 0) {
        pLCDC = (void*)(sTexLCDCBlk1 + destSlotAddr);
    } else if (destSlotAddr + szByte < sSzTexBlk1) {
        pLCDC = (void*)(sTexLCDCBlk1 + destSlotAddr);
    } else if (destSlotAddr >= sSzTexBlk1) {
        pLCDC = (void*)(sTexLCDCBlk2 + destSlotAddr - sSzTexBlk1);
    } else {
        void* pLCDC2 = (void*)sTexLCDCBlk2;
        u32 sz = sSzTexBlk1 - destSlotAddr;
        pLCDC = (void*)(sTexLCDCBlk1 + destSlotAddr);
        if (GXi_DmaId != GX_DMA_NOT_USE) {
            MI_DmaCopy32(GXi_DmaId, pSrc, pLCDC, sz);
            MI_DmaCopy32Async(GXi_DmaId, (const u8*)pSrc + sz, pLCDC2, szByte - sz, 0, 0);
        } else {
            MI_CpuCopy32(pSrc, pLCDC, sz);
            MI_CpuCopy32((const u8*)pSrc + sz, pLCDC2, szByte - sz);
        }
        return;
    }
    GXi_DmaCopy32Async(GXi_DmaId, pSrc, pLCDC, szByte, 0, 0);
}

void GX_EndLoadTex()
{
    GXi_WaitDma(GXi_DmaId);
    GX_SetBankForTex(sTex);
    sTexLCDCBlk1 = sTexLCDCBlk2 = sSzTexBlk1 = 0;
    sTex = 0;
}

void GX_BeginLoadTexPltt()
{
    sTexPltt = GX_ResetBankForTexPltt();
    sTexPlttLCDCBlk = sTexPlttStartAddrTable[sTexPltt >> 4] << 12;
}

void GX_LoadTexPltt(const void* pSrc, u32 destSlotAddr, u32 szByte)
{
    GXi_DmaCopy32Async(GXi_DmaId, pSrc, (void*)(sTexPlttLCDCBlk + destSlotAddr), szByte, 0, 0);
}

void GX_EndLoadTexPltt()
{
    GXi_WaitDma(GXi_DmaId);
    GX_SetBankForTexPltt(sTexPltt);
    sTexPltt = 0;
    sTexPlttLCDCBlk = 0;
}
extern const u16 sTexPlttStartAddrTable[8] = {
    0, 0x6880, 0x6890, 0x6880, 0x6894, 0, 0x6890, 0x6880,
};

const GXTexStartAddr sTexStartAddrTable[16] = {
    { 0x0000, 0x0000, 0x0000 }, { 0x6800, 0x0000, 0x0000 }, { 0x6820, 0x0000, 0x0000 },
    { 0x6800, 0x0000, 0x0000 }, { 0x6840, 0x0000, 0x0000 }, { 0x6800, 0x6840, 0x0020 },
    { 0x6820, 0x0000, 0x0000 }, { 0x6800, 0x0000, 0x0000 }, { 0x6860, 0x0000, 0x0000 },
    { 0x6800, 0x6860, 0x0020 }, { 0x6820, 0x6860, 0x0020 }, { 0x6800, 0x6860, 0x0040 },
    { 0x6840, 0x0000, 0x0000 }, { 0x6800, 0x6840, 0x0020 }, { 0x6820, 0x0000, 0x0000 },
    { 0x6800, 0x0000, 0x0000 },
};
