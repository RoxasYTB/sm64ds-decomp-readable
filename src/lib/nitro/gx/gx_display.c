#include "base_types.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_dma_transfer.h"

typedef struct {
    u16 blk1;
    u16 blk2;
    u16 sz_blk1;
} gx_tex_start_addr;

extern int GXi_DmaId;
extern const u16 sTexPlttStartAddrTable[8];
extern const gx_tex_start_addr sTexStartAddrTable[];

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
    sSzTexBlk1 = sTexStartAddrTable[sTex].sz_blk1 << 12;
}

void GX_LoadTex(const void* pSrc, u32 dest_slot_addr, u32 sz_byte)
{
    void* p_lcdc;
    if (sTexLCDCBlk2 == 0) {
        p_lcdc = (void*)(sTexLCDCBlk1 + dest_slot_addr);
    } else if (dest_slot_addr + sz_byte < sSzTexBlk1) {
        p_lcdc = (void*)(sTexLCDCBlk1 + dest_slot_addr);
    } else if (dest_slot_addr >= sSzTexBlk1) {
        p_lcdc = (void*)(sTexLCDCBlk2 + dest_slot_addr - sSzTexBlk1);
    } else {
        void* p_lcdc2 = (void*)sTexLCDCBlk2;
        u32 sz = sSzTexBlk1 - dest_slot_addr;
        p_lcdc = (void*)(sTexLCDCBlk1 + dest_slot_addr);
        if (GXi_DmaId != GX_DMA_NOT_USE) {
            MI_DmaCopy32(GXi_DmaId, pSrc, p_lcdc, sz);
            MI_DmaCopy32Async(GXi_DmaId, (const u8*)pSrc + sz, p_lcdc2, sz_byte - sz, 0, 0);
        } else {
            MI_CpuCopy32(pSrc, p_lcdc, sz);
            MI_CpuCopy32((const u8*)pSrc + sz, p_lcdc2, sz_byte - sz);
        }
        return;
    }
    GXi_DmaCopy32Async(GXi_DmaId, pSrc, p_lcdc, sz_byte, 0, 0);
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

void GX_LoadTexPltt(const void* pSrc, u32 dest_slot_addr, u32 sz_byte)
{
    GXi_DmaCopy32Async(GXi_DmaId, pSrc, (void*)(sTexPlttLCDCBlk + dest_slot_addr), sz_byte, 0, 0);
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

const gx_tex_start_addr sTexStartAddrTable[16] = {
    { 0x0000, 0x0000, 0x0000 }, { 0x6800, 0x0000, 0x0000 }, { 0x6820, 0x0000, 0x0000 },
    { 0x6800, 0x0000, 0x0000 }, { 0x6840, 0x0000, 0x0000 }, { 0x6800, 0x6840, 0x0020 },
    { 0x6820, 0x0000, 0x0000 }, { 0x6800, 0x0000, 0x0000 }, { 0x6860, 0x0000, 0x0000 },
    { 0x6800, 0x6860, 0x0020 }, { 0x6820, 0x6860, 0x0020 }, { 0x6800, 0x6860, 0x0040 },
    { 0x6840, 0x0000, 0x0000 }, { 0x6800, 0x6840, 0x0020 }, { 0x6820, 0x0000, 0x0000 },
    { 0x6800, 0x0000, 0x0000 },
};
