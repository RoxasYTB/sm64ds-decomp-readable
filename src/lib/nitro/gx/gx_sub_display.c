#include "base_types.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/hw/memory_map.h"
#include "nitro/gx/gx_dma_transfer.h"

#define GXS_OBJ_EXT_PLTT 0x068a0000u
#define GXS_BG_EXT_PLTT  0x06898000u

extern int GXi_DmaId;

u32 sSubBGExtPltt;
u32 sSubOBJExtPltt;

void GX_LoadBGPltt(const void* pSrc, u32 offset, u32 sz_byte)
{
    GXi_DmaCopy16(GXi_DmaId, pSrc, (void*)(HW_BG_PLTT + offset), sz_byte);
}

void GXS_LoadBGPltt(const void* pSrc, u32 offset, u32 sz_byte)
{
    GXi_DmaCopy16(GXi_DmaId, pSrc, (void*)(HW_DB_BG_PLTT + offset), sz_byte);
}

void GX_LoadOBJPltt(const void* pSrc, u32 offset, u32 sz_byte)
{
    GXi_DmaCopy16(GXi_DmaId, pSrc, (void*)(HW_OBJ_PLTT + offset), sz_byte);
}

void GXS_LoadOBJPltt(const void* pSrc, u32 offset, u32 sz_byte)
{
    GXi_DmaCopy16(GXi_DmaId, pSrc, (void*)(HW_DB_OBJ_PLTT + offset), sz_byte);
}

void GX_LoadOAM(const void* pSrc, u32 offset, u32 sz_byte)
{
    GXi_DmaCopy32(GXi_DmaId, pSrc, (void*)(HW_OAM + offset), sz_byte);
}

void GXS_LoadOAM(const void* pSrc, u32 offset, u32 sz_byte)
{
    GXi_DmaCopy32(GXi_DmaId, pSrc, (void*)(HW_DB_OAM + offset), sz_byte);
}

void GX_LoadOBJ(const void* pSrc, u32 offset, u32 sz_byte)
{
    u32 base = (u32)G2_GetOBJCharPtr();
    GXi_DmaCopy32(GXi_DmaId, pSrc, (void*)(base + offset), sz_byte);
}

void GXS_LoadOBJ(const void* pSrc, u32 offset, u32 sz_byte)
{
    u32 base = (u32)G2S_GetOBJCharPtr();
    GXi_DmaCopy32(GXi_DmaId, pSrc, (void*)(base + offset), sz_byte);
}

void GX_LoadBG0Scr(const void* pSrc, int offset, int sz_byte)
{
    u32 base = (u32)G2_GetBG0ScrPtr();
    GXi_DmaCopy16(GXi_DmaId, pSrc, (void*)(base + offset), sz_byte);
}

void GXS_LoadBG0Scr(const void* pSrc, int offset, int sz_byte)
{
    u32 base = (u32)G2S_GetBG0ScrPtr();
    GXi_DmaCopy16(GXi_DmaId, pSrc, (void*)(base + offset), sz_byte);
}

void GX_LoadBG1Scr(const void* pSrc, int offset, int sz_byte)
{
    u32 base = (u32)G2_GetBG1ScrPtr();
    GXi_DmaCopy16(GXi_DmaId, pSrc, (void*)(base + offset), sz_byte);
}

void GXS_LoadBG1Scr(const void* pSrc, int offset, int sz_byte)
{
    u32 base = (u32)G2S_GetBG1ScrPtr();
    GXi_DmaCopy16(GXi_DmaId, pSrc, (void*)(base + offset), sz_byte);
}

void GX_LoadBG2Scr(const void* pSrc, u32 offset, u32 sz_byte)
{
    u32 base = (u32)G2_GetBG2ScrPtr();
    GXi_DmaCopy16(GXi_DmaId, pSrc, (void*)(base + offset), sz_byte);
}

void GXS_LoadBG2Scr(const void* pSrc, u32 offset, u32 sz_byte)
{
    u32 base = (u32)G2S_GetBG2ScrPtr();
    GXi_DmaCopy16(GXi_DmaId, pSrc, (void*)(base + offset), sz_byte);
}

void GX_LoadBG3Scr(const void* pSrc, u32 offset, u32 sz_byte)
{
    u32 base = (u32)G2_GetBG3ScrPtr();
    GXi_DmaCopy16(GXi_DmaId, pSrc, (void*)(base + offset), sz_byte);
}

void GXS_LoadBG3Scr(const void* pSrc, u32 offset, u32 sz_byte)
{
    u32 base = (u32)G2S_GetBG3ScrPtr();
    GXi_DmaCopy16(GXi_DmaId, pSrc, (void*)(base + offset), sz_byte);
}

void GX_LoadBG0Char(const void* pSrc, u32 offset, u32 sz_byte)
{
    u32 base = (u32)G2_GetBG0CharPtr();
    GXi_DmaCopy32(GXi_DmaId, pSrc, (void*)(base + offset), sz_byte);
}

void GXS_LoadBG0Char(const void* pSrc, u32 offset, u32 sz_byte)
{
    u32 base = (u32)G2S_GetBG0CharPtr();
    GXi_DmaCopy32(GXi_DmaId, pSrc, (void*)(base + offset), sz_byte);
}

void GX_LoadBG1Char(const void* pSrc, u32 offset, u32 sz_byte)
{
    u32 base = (u32)G2_GetBG1CharPtr();
    GXi_DmaCopy32(GXi_DmaId, pSrc, (void*)(base + offset), sz_byte);
}

void GXS_LoadBG1Char(const void* pSrc, u32 offset, u32 sz_byte)
{
    u32 base = (u32)G2S_GetBG1CharPtr();
    GXi_DmaCopy32(GXi_DmaId, pSrc, (void*)(base + offset), sz_byte);
}

void GX_LoadBG2Char(const void* pSrc, u32 offset, u32 sz_byte)
{
    u32 base = (u32)G2_GetBG2CharPtr();
    GXi_DmaCopy32(GXi_DmaId, pSrc, (void*)(base + offset), sz_byte);
}

void GXS_LoadBG2Char(const void* pSrc, u32 offset, u32 sz_byte)
{
    u32 base = (u32)G2S_GetBG2CharPtr();
    GXi_DmaCopy32(GXi_DmaId, pSrc, (void*)(base + offset), sz_byte);
}

void GX_LoadBG3Char(const void* pSrc, u32 offset, u32 sz_byte)
{
    u32 base = (u32)G2_GetBG3CharPtr();
    GXi_DmaCopy32(GXi_DmaId, pSrc, (void*)(base + offset), sz_byte);
}

void GXS_LoadBG3Char(const void* pSrc, u32 offset, u32 sz_byte)
{
    u32 base = (u32)G2S_GetBG3CharPtr();
    GXi_DmaCopy32(GXi_DmaId, pSrc, (void*)(base + offset), sz_byte);
}

void GXS_BeginLoadBGExtPltt()
{
    sSubBGExtPltt = GX_ResetBankForSubBGExtPltt();
}

void GXS_LoadBGExtPltt(const void* pSrc, u32 dest_slot_addr, u32 sz_byte)
{
    GXi_DmaCopy32Async(GXi_DmaId, pSrc, (void*)(GXS_BG_EXT_PLTT + dest_slot_addr), sz_byte, 0, 0);
}

void GXS_EndLoadBGExtPltt(void)
{
    GXi_WaitDma(GXi_DmaId);
    GX_SetBankForSubBGExtPltt(sSubBGExtPltt);
    sSubBGExtPltt = 0;
}

void GXS_BeginLoadOBJExtPltt()
{
    sSubOBJExtPltt = GX_ResetBankForSubOBJExtPltt();
}

void GXS_LoadOBJExtPltt(const void* pSrc, u32 dest_slot_addr, u32 sz_byte)
{
    GXi_DmaCopy32Async(GXi_DmaId, pSrc, (void*)(GXS_OBJ_EXT_PLTT + dest_slot_addr), sz_byte, 0, 0);
}

void GXS_EndLoadOBJExtPltt(void)
{
    GXi_WaitDma(GXi_DmaId);
    GX_SetBankForSubOBJExtPltt(sSubOBJExtPltt);
    sSubOBJExtPltt = 0;
}
