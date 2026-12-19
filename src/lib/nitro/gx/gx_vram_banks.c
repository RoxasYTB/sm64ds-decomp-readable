#include "base_types.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_saved_state.h"
#include "nitro/gx/gx_3d_engine.h"
#include "nitro/gx/gx_vram_banks.h"

#define GX_VRAMCNT_MST_BG                  1
#define GX_VRAMCNT_MST_OBJ                 2
#define GX_VRAMCNT_MST_TEX                 3
#define GX_VRAMCNT_MST_TEX_PLTT            3
#define GX_VRAMCNT_MST_BG_EXT_PLTT         4
#define GX_VRAMCNT_MST_SUB_BG_FROM_C       4
#define GX_VRAMCNT_MST_SUB_OBJ_FROM_D      4
#define GX_VRAMCNT_MST_SUB_OBJ_FROM_I      2
#define GX_VRAMCNT_MST_SUB_BG_EXT_PLTT_FROM_H  2
#define GX_VRAMCNT_MST_SUB_OBJ_EXT_PLTT_FROM_I 3
#define GX_VRAM_SIZE_ABCD 0x20000
#define GX_VRAM_SIZE_E    0x10000
#define GX_VRAM_SIZE_FGI  0x4000
#define GX_VRAM_SIZE_H    0x8000

#define REG_GX_VRAMCNT_E_MASK    0x80
#define REG_GX_VRAMCNT_OFS_SHIFT 3
#define REG_GX_VRAMCNT_MST_SHIFT 0
#define GX_VRAMCNT(bank_mst, bank_offset)                                                                      \
    (REG_GX_VRAMCNT_E_MASK | ((bank_offset) << REG_GX_VRAMCNT_OFS_SHIFT) |                              \
     ((bank_mst) << REG_GX_VRAMCNT_MST_SHIFT))

void GX_VRAMCNT_SetLCDC_(int bit_mask)
{
    if (bit_mask & GX_VRAM_A)
        REG_VRAMCNT_A = GX_VRAMCNT(0, 0);
    if (bit_mask & GX_VRAM_B)
        REG_VRAMCNT_B = GX_VRAMCNT(0, 0);
    if (bit_mask & GX_VRAM_C)
        REG_VRAMCNT_C = GX_VRAMCNT(0, 0);
    if (bit_mask & GX_VRAM_D)
        REG_VRAMCNT_D = GX_VRAMCNT(0, 0);
    if (bit_mask & GX_VRAM_E)
        REG_VRAMCNT_E = GX_VRAMCNT(0, 0);
    if (bit_mask & GX_VRAM_F)
        REG_VRAMCNT_F = GX_VRAMCNT(0, 0);
    if (bit_mask & GX_VRAM_G)
        REG_VRAMCNT_G = GX_VRAMCNT(0, 0);
    if (bit_mask & GX_VRAM_H)
        REG_VRAMCNT_H = GX_VRAMCNT(0, 0);
    if (bit_mask & GX_VRAM_I)
        REG_VRAMCNT_I = GX_VRAMCNT(0, 0);
}

void GX_SetBankForBG(int bg)
{
    g_gx_state.lcdc = (u16)((g_gx_state.lcdc | g_gx_state.bg) & ~bg);
    g_gx_state.bg = bg;
    switch (bg) {
        case GX_VRAM_BG_NONE:
            break;
        case GX_VRAM_BG_128_D:
            REG_VRAMCNT_D = GX_VRAMCNT(1, 0);
            break;
        case GX_VRAM_BG_256_CD:
            REG_VRAMCNT_D = GX_VRAMCNT(1, 1);
        case GX_VRAM_BG_128_C:
            REG_VRAMCNT_C = GX_VRAMCNT(1, 0);
            break;
        case GX_VRAM_BG_384_BCD:
            REG_VRAMCNT_D = GX_VRAMCNT(GX_VRAMCNT_MST_BG, 2);
        case GX_VRAM_BG_256_BC:
            REG_VRAMCNT_C = GX_VRAMCNT(1, 1);
        case GX_VRAM_BG_128_B:
            REG_VRAMCNT_B = GX_VRAMCNT(1, 0);
            break;
        case GX_VRAM_BG_512_ABCD:
            REG_VRAMCNT_D = GX_VRAMCNT(GX_VRAMCNT_MST_BG, 3);
        case GX_VRAM_BG_384_ABC:
            REG_VRAMCNT_C = GX_VRAMCNT(GX_VRAMCNT_MST_BG, 2);
        case GX_VRAM_BG_256_AB:
            REG_VRAMCNT_B = GX_VRAMCNT(1, 1);
        case GX_VRAM_BG_128_A:
            REG_VRAMCNT_A = GX_VRAMCNT(1, 0);
            break;
        case GX_VRAM_BG_384_ABD:
            REG_VRAMCNT_A = GX_VRAMCNT(1, 0);
            REG_VRAMCNT_B = GX_VRAMCNT(1, 1);
            REG_VRAMCNT_D = GX_VRAMCNT(GX_VRAMCNT_MST_BG, 2);
            break;
        case GX_VRAM_BG_384_ACD:
            REG_VRAMCNT_D = GX_VRAMCNT(GX_VRAMCNT_MST_BG, 2);
        case GX_VRAM_BG_256_AC:
            REG_VRAMCNT_A = GX_VRAMCNT(1, 0);
            REG_VRAMCNT_C = GX_VRAMCNT(1, 1);
            break;
        case GX_VRAM_BG_256_AD:
            REG_VRAMCNT_A = GX_VRAMCNT(1, 0);
            REG_VRAMCNT_D = GX_VRAMCNT(1, 1);
            break;
        case GX_VRAM_BG_256_BD:
            REG_VRAMCNT_B = GX_VRAMCNT(1, 0);
            REG_VRAMCNT_D = GX_VRAMCNT(1, 1);
            break;
        case GX_VRAM_BG_96_EFG:
            REG_VRAMCNT_G = GX_VRAMCNT(GX_VRAMCNT_MST_BG, 3);
        case GX_VRAM_BG_80_EF:
            REG_VRAMCNT_F = GX_VRAMCNT(GX_VRAMCNT_MST_BG, 2);
        case GX_VRAM_BG_64_E:
            REG_VRAMCNT_E = GX_VRAMCNT(1, 0);
            break;
        case GX_VRAM_BG_80_EG:
            REG_VRAMCNT_G = GX_VRAMCNT(GX_VRAMCNT_MST_BG, 2);
            REG_VRAMCNT_E = GX_VRAMCNT(1, 0);
            break;
        case GX_VRAM_BG_32_FG:
            REG_VRAMCNT_G = GX_VRAMCNT(1, 1);
        case GX_VRAM_BG_16_F:
            REG_VRAMCNT_F = GX_VRAMCNT(1, 0);
            break;
        case GX_VRAM_BG_16_G:
            REG_VRAMCNT_G = GX_VRAMCNT(1, 0);
            break;
    }
    GX_VRAMCNT_SetLCDC_(g_gx_state.lcdc);
}

void GX_SetBankForOBJ(int obj)
{
    g_gx_state.lcdc = (u16)((g_gx_state.lcdc | g_gx_state.obj) & ~obj);
    g_gx_state.obj = obj;
    switch (obj) {
        case GX_VRAM_OBJ_NONE:
            break;
        case GX_VRAM_OBJ_256_AB:
            REG_VRAMCNT_B = GX_VRAMCNT(GX_VRAMCNT_MST_OBJ, 1);
        case GX_VRAM_OBJ_128_A:
            REG_VRAMCNT_A = GX_VRAMCNT(GX_VRAMCNT_MST_OBJ, 0);
            break;
        case GX_VRAM_OBJ_128_B:
            REG_VRAMCNT_B = GX_VRAMCNT(GX_VRAMCNT_MST_OBJ, 0);
            break;
        case GX_VRAM_OBJ_96_EFG:
            REG_VRAMCNT_G = GX_VRAMCNT(GX_VRAMCNT_MST_OBJ, 3);
        case GX_VRAM_OBJ_80_EF:
            REG_VRAMCNT_F = GX_VRAMCNT(GX_VRAMCNT_MST_OBJ, 2);
        case GX_VRAM_OBJ_64_E:
            REG_VRAMCNT_E = GX_VRAMCNT(GX_VRAMCNT_MST_OBJ, 0);
            break;
        case GX_VRAM_OBJ_80_EG:
            REG_VRAMCNT_G = GX_VRAMCNT(GX_VRAMCNT_MST_OBJ, 2);
            REG_VRAMCNT_E = GX_VRAMCNT(GX_VRAMCNT_MST_OBJ, 0);
            break;
        case GX_VRAM_OBJ_32_FG:
            REG_VRAMCNT_G = GX_VRAMCNT(GX_VRAMCNT_MST_OBJ, 1);
        case GX_VRAM_OBJ_16_F:
            REG_VRAMCNT_F = GX_VRAMCNT(GX_VRAMCNT_MST_OBJ, 0);
            break;
        case GX_VRAM_OBJ_16_G:
            REG_VRAMCNT_G = GX_VRAMCNT(GX_VRAMCNT_MST_OBJ, 0);
            break;
    }
    GX_VRAMCNT_SetLCDC_(g_gx_state.lcdc);
}

void GX_SetBankForBGExtPltt(int bg_ext_pltt)
{
    g_gx_state.lcdc = (u16)((g_gx_state.lcdc | g_gx_state.bg_ext_pltt) & ~bg_ext_pltt);
    g_gx_state.bg_ext_pltt = (u16)bg_ext_pltt;
    switch (bg_ext_pltt) {
        case GX_VRAM_BGEXTPLTT_NONE:
            REG_DISPCNT &= ~DISPLAY_CONTROL_BG_EXT_PALETTE;
            break;
        case GX_VRAM_BGEXTPLTT_0123_E:
            REG_DISPCNT |= DISPLAY_CONTROL_BG_EXT_PALETTE;
            REG_VRAMCNT_E = GX_VRAMCNT(GX_VRAMCNT_MST_BG_EXT_PLTT, 0);
            break;
        case GX_VRAM_BGEXTPLTT_23_G:
            REG_DISPCNT |= DISPLAY_CONTROL_BG_EXT_PALETTE;
            REG_VRAMCNT_G = GX_VRAMCNT(GX_VRAMCNT_MST_BG_EXT_PLTT, 1);
            break;
        case GX_VRAM_BGEXTPLTT_0123_FG:
            REG_VRAMCNT_G = GX_VRAMCNT(GX_VRAMCNT_MST_BG_EXT_PLTT, 1);
        case GX_VRAM_BGEXTPLTT_01_F:
            REG_VRAMCNT_F = GX_VRAMCNT(GX_VRAMCNT_MST_BG_EXT_PLTT, 0);
            REG_DISPCNT |= DISPLAY_CONTROL_BG_EXT_PALETTE;
            break;
    }
    GX_VRAMCNT_SetLCDC_(g_gx_state.lcdc);
}

void GX_SetBankForTex(int tex)
{
    g_gx_state.lcdc = (u16)((g_gx_state.lcdc | g_gx_state.tex) & ~tex);
    g_gx_state.tex = tex;
    if (tex == GX_VRAM_TEX_NONE) {
        REG_DISP3DCNT &= (u16
        ) ~(REG_G3X_DISP3DCNT_TME_MASK | REG_G3X_DISP3DCNT_RO_MASK | REG_G3X_DISP3DCNT_GO_MASK);
    } else {
        REG_DISP3DCNT = (u16)((REG_DISP3DCNT & ~(REG_G3X_DISP3DCNT_RO_MASK | REG_G3X_DISP3DCNT_GO_MASK))
                              | REG_G3X_DISP3DCNT_TME_MASK);
        switch (tex) {
            case GX_VRAM_TEX_NONE:
                break;
            case GX_VRAM_TEX_01_AC:
                REG_VRAMCNT_A = GX_VRAMCNT(GX_VRAMCNT_MST_TEX, 0);
                REG_VRAMCNT_C = GX_VRAMCNT(GX_VRAMCNT_MST_TEX, 1);
                break;
            case GX_VRAM_TEX_01_AD:
                REG_VRAMCNT_A = GX_VRAMCNT(GX_VRAMCNT_MST_TEX, 0);
                REG_VRAMCNT_D = GX_VRAMCNT(GX_VRAMCNT_MST_TEX, 1);
                break;
            case GX_VRAM_TEX_01_BD:
                REG_VRAMCNT_B = GX_VRAMCNT(GX_VRAMCNT_MST_TEX, 0);
                REG_VRAMCNT_D = GX_VRAMCNT(GX_VRAMCNT_MST_TEX, 1);
                break;
            case GX_VRAM_TEX_012_ABD:
                REG_VRAMCNT_A = GX_VRAMCNT(GX_VRAMCNT_MST_TEX, 0);
                REG_VRAMCNT_B = GX_VRAMCNT(GX_VRAMCNT_MST_TEX, 1);
                REG_VRAMCNT_D = GX_VRAMCNT(GX_VRAMCNT_MST_TEX, 2);
                break;
            case GX_VRAM_TEX_012_ACD:
                REG_VRAMCNT_A = GX_VRAMCNT(GX_VRAMCNT_MST_TEX, 0);
                REG_VRAMCNT_C = GX_VRAMCNT(GX_VRAMCNT_MST_TEX, 1);
                REG_VRAMCNT_D = GX_VRAMCNT(GX_VRAMCNT_MST_TEX, 2);
                break;
            case GX_VRAM_TEX_0_D:
                REG_VRAMCNT_D = GX_VRAMCNT(GX_VRAMCNT_MST_TEX, 0);
                break;
            case GX_VRAM_TEX_01_CD:
                REG_VRAMCNT_D = GX_VRAMCNT(GX_VRAMCNT_MST_TEX, 1);
            case GX_VRAM_TEX_0_C:
                REG_VRAMCNT_C = GX_VRAMCNT(GX_VRAMCNT_MST_TEX, 0);
                break;
            case GX_VRAM_TEX_012_BCD:
                REG_VRAMCNT_D = GX_VRAMCNT(GX_VRAMCNT_MST_TEX, 2);
            case GX_VRAM_TEX_01_BC:
                REG_VRAMCNT_C = GX_VRAMCNT(GX_VRAMCNT_MST_TEX, 1);
            case GX_VRAM_TEX_0_B:
                REG_VRAMCNT_B = GX_VRAMCNT(GX_VRAMCNT_MST_TEX, 0);
                break;
            case GX_VRAM_TEX_0123_ABCD:
                REG_VRAMCNT_D = GX_VRAMCNT(GX_VRAMCNT_MST_TEX, 3);
            case GX_VRAM_TEX_012_ABC:
                REG_VRAMCNT_C = GX_VRAMCNT(GX_VRAMCNT_MST_TEX, 2);
            case GX_VRAM_TEX_01_AB:
                REG_VRAMCNT_B = GX_VRAMCNT(GX_VRAMCNT_MST_TEX, 1);
            case GX_VRAM_TEX_0_A:
                REG_VRAMCNT_A = GX_VRAMCNT(GX_VRAMCNT_MST_TEX, 0);
                break;
        }
    }
    GX_VRAMCNT_SetLCDC_(g_gx_state.lcdc);
}

void GX_SetBankForTexPltt(int texPltt)
{
    g_gx_state.lcdc = (u16)((g_gx_state.lcdc | g_gx_state.texPltt) & ~texPltt);
    g_gx_state.texPltt = texPltt;
    switch (texPltt) {
        case GX_VRAM_TEXPLTT_0_G:
            REG_VRAMCNT_G = GX_VRAMCNT(GX_VRAMCNT_MST_TEX_PLTT, 0);
            break;
        case GX_VRAM_TEXPLTT_01_FG:
            REG_VRAMCNT_G = GX_VRAMCNT(GX_VRAMCNT_MST_TEX_PLTT, 1);
        case GX_VRAM_TEXPLTT_0_F:
            REG_VRAMCNT_F = GX_VRAMCNT(GX_VRAMCNT_MST_TEX_PLTT, 0);
            break;
        case GX_VRAM_TEXPLTT_012345_EFG:
            REG_VRAMCNT_G = GX_VRAMCNT(GX_VRAMCNT_MST_TEX_PLTT, 3);
        case GX_VRAM_TEXPLTT_01234_EF:
            REG_VRAMCNT_F = GX_VRAMCNT(GX_VRAMCNT_MST_TEX_PLTT, 2);
        case GX_VRAM_TEXPLTT_0123_E:
            REG_VRAMCNT_E = GX_VRAMCNT(GX_VRAMCNT_MST_TEX_PLTT, 0);
        case GX_VRAM_TEXPLTT_NONE:
            break;
    }
    GX_VRAMCNT_SetLCDC_(g_gx_state.lcdc);
}

void GX_SetBankForLCDC(int lcdc)
{
    g_gx_state.lcdc |= lcdc;
    GX_VRAMCNT_SetLCDC_(lcdc);
}

void GX_SetBankForSubBG(int subBg)
{
    g_gx_state.lcdc = (u16)((g_gx_state.lcdc | g_gx_state.sub_bg) & ~subBg);
    g_gx_state.sub_bg = subBg;
    switch (subBg) {
        case GX_VRAM_SUB_BG_NONE:
            break;
        case GX_VRAM_SUB_BG_128_C:
            REG_VRAMCNT_C = GX_VRAMCNT(GX_VRAMCNT_MST_SUB_BG_FROM_C, 0);
            break;
        case GX_VRAM_SUB_BG_48_HI:
            REG_VRAMCNT_I = GX_VRAMCNT(1, 0);
        case GX_VRAM_SUB_BG_32_H:
            REG_VRAMCNT_H = GX_VRAMCNT(1, 0);
            break;
    }
    GX_VRAMCNT_SetLCDC_(g_gx_state.lcdc);
}

void GX_SetBankForSubOBJ(int subObj)
{
    g_gx_state.lcdc = (u16)((g_gx_state.lcdc | g_gx_state.sub_obj) & ~subObj);
    g_gx_state.sub_obj = subObj;
    switch (subObj) {
        case GX_VRAM_SUB_OBJ_NONE:
            break;
        case GX_VRAM_SUB_OBJ_128_D:
            REG_VRAMCNT_D = GX_VRAMCNT(GX_VRAMCNT_MST_SUB_OBJ_FROM_D, 0);
            break;
        case GX_VRAM_SUB_OBJ_16_I:
            REG_VRAMCNT_I = GX_VRAMCNT(GX_VRAMCNT_MST_SUB_OBJ_FROM_I, 0);
            break;
    }
    GX_VRAMCNT_SetLCDC_(g_gx_state.lcdc);
}

void GX_SetBankForSubBGExtPltt(int sub_bg_ext_pltt)
{
    g_gx_state.lcdc = (u16)((g_gx_state.lcdc | g_gx_state.sub_bgExtPltt) & ~sub_bg_ext_pltt);
    g_gx_state.sub_bgExtPltt = sub_bg_ext_pltt;
    if (sub_bg_ext_pltt != GX_VRAM_SUB_BGEXTPLTT_NONE) {
        if (sub_bg_ext_pltt == GX_VRAM_SUB_BGEXTPLTT_0123_H) {
            REG_DISPCNT_SUB |= DISPLAY_CONTROL_BG_EXT_PALETTE;
            REG_VRAMCNT_H = GX_VRAMCNT(GX_VRAMCNT_MST_SUB_BG_EXT_PLTT_FROM_H, 0);
        }
    } else {
        REG_DISPCNT_SUB &= ~DISPLAY_CONTROL_BG_EXT_PALETTE;
    }
    GX_VRAMCNT_SetLCDC_(g_gx_state.lcdc);
}

void GX_SetBankForSubOBJExtPltt(int sub_obj_ext_pltt)
{
    g_gx_state.lcdc = (u16)((g_gx_state.lcdc | g_gx_state.sub_objExtPltt) & ~sub_obj_ext_pltt);
    g_gx_state.sub_objExtPltt = sub_obj_ext_pltt;
    if (sub_obj_ext_pltt != GX_VRAM_SUB_OBJEXTPLTT_NONE) {
        if (sub_obj_ext_pltt == GX_VRAM_SUB_OBJEXTPLTT_0_I) {
            REG_DISPCNT_SUB |= DISPLAY_CONTROL_OBJ_EXT_PALETTE;
            REG_VRAMCNT_I = GX_VRAMCNT(GX_VRAMCNT_MST_SUB_OBJ_EXT_PLTT_FROM_I, 0);
        }
    } else {
        REG_DISPCNT_SUB &= ~DISPLAY_CONTROL_OBJ_EXT_PALETTE;
    }
    GX_VRAMCNT_SetLCDC_(g_gx_state.lcdc);
}

u16 reset_bank_slot(u16* bank)
{
    u16 bit_mask = *bank;
    *bank = 0;
    g_gx_state.lcdc |= bit_mask;
    GX_VRAMCNT_SetLCDC_(bit_mask);
    return bit_mask;
}

u16 GX_ResetBankForBG(void)
{
    return reset_bank_slot(&g_gx_state.bg);
}

u16 GX_ResetBankForOBJ(void)
{
    return reset_bank_slot(&g_gx_state.obj);
}

u16 GX_ResetBankForTex(void)
{
    return reset_bank_slot(&g_gx_state.tex);
}

u16 GX_ResetBankForTexPltt(void)
{
    return reset_bank_slot(&g_gx_state.texPltt);
}

u16 GX_ResetBankForSubBG(void)
{
    return reset_bank_slot(&g_gx_state.sub_bg);
}

u16 GX_ResetBankForSubOBJ(void)
{
    return reset_bank_slot(&g_gx_state.sub_obj);
}

u16 GX_ResetBankForSubBGExtPltt(void)
{
    REG_DISPCNT_SUB &= ~DISPLAY_CONTROL_BG_EXT_PALETTE;
    return reset_bank_slot(&g_gx_state.sub_bgExtPltt);
}

u16 GX_ResetBankForSubOBJExtPltt(void)
{
    REG_DISPCNT_SUB &= ~DISPLAY_CONTROL_OBJ_EXT_PALETTE;
    return reset_bank_slot(&g_gx_state.sub_objExtPltt);
}

u16 disable_bank_slot(u16* bank)
{
    u16 bit_mask = *bank;
    *bank = 0;
    if (bit_mask & GX_VRAM_A)
        REG_VRAMCNT_A = 0;
    if (bit_mask & GX_VRAM_B)
        REG_VRAMCNT_B = 0;
    if (bit_mask & GX_VRAM_C)
        REG_VRAMCNT_C = 0;
    if (bit_mask & GX_VRAM_D)
        REG_VRAMCNT_D = 0;
    if (bit_mask & GX_VRAM_E)
        REG_VRAMCNT_E = 0;
    if (bit_mask & GX_VRAM_F)
        REG_VRAMCNT_F = 0;
    if (bit_mask & GX_VRAM_G)
        REG_VRAMCNT_G = 0;
    if (bit_mask & GX_VRAM_H)
        REG_VRAMCNT_H = 0;
    if (bit_mask & GX_VRAM_I)
        REG_VRAMCNT_I = 0;
    return bit_mask;
}

u16 GX_DisableBankForBG(void)
{
    return disable_bank_slot(&g_gx_state.bg);
}

u16 GX_DisableBankForOBJ(void)
{
    return disable_bank_slot(&g_gx_state.obj);
}

u16 GX_DisableBankForBGExtPltt(void)
{
    REG_DISPCNT &= ~DISPLAY_CONTROL_BG_EXT_PALETTE;
    return disable_bank_slot(&g_gx_state.bg_ext_pltt);
}

u16 GX_DisableBankForOBJExtPltt(void)
{
    REG_DISPCNT &= ~DISPLAY_CONTROL_OBJ_EXT_PALETTE;
    return disable_bank_slot(&g_gx_state.objExtPltt);
}

u16 GX_DisableBankForTex(void)
{
    return disable_bank_slot(&g_gx_state.tex);
}

u16 GX_DisableBankForTexPltt(void)
{
    return disable_bank_slot(&g_gx_state.texPltt);
}

u16 GX_DisableBankForClearImage(void)
{
    return disable_bank_slot(&g_gx_state.clrImg);
}

u16 GX_DisableBankForARM7(void)
{
    return disable_bank_slot(&g_gx_state.arm7);
}

u16 GX_DisableBankForLCDC(void)
{
    return disable_bank_slot(&g_gx_state.lcdc);
}

u16 GX_DisableBankForSubBG(void)
{
    return disable_bank_slot(&g_gx_state.sub_bg);
}

u16 GX_DisableBankForSubOBJ(void)
{
    return disable_bank_slot(&g_gx_state.sub_obj);
}

u16 GX_DisableBankForSubBGExtPltt(void)
{
    REG_DISPCNT_SUB &= ~DISPLAY_CONTROL_BG_EXT_PALETTE;
    return disable_bank_slot(&g_gx_state.sub_bgExtPltt);
}

u16 GX_DisableBankForSubOBJExtPltt(void)
{
    REG_DISPCNT_SUB &= ~DISPLAY_CONTROL_OBJ_EXT_PALETTE;
    return disable_bank_slot(&g_gx_state.sub_objExtPltt);
}

int GX_GetBankForTex(void)
{
    return g_gx_state.tex;
}

int GX_GetBankForTexPltt(void)
{
    return g_gx_state.texPltt;
}

int GX_GetBankForSubBG(void)
{
    return g_gx_state.sub_bg;
}

int GX_GetBankForSubOBJ(void)
{
    return g_gx_state.sub_obj;
}

int GX_GetSizeOfX_(int bit_mask)
{
    int size = 0;
    if (bit_mask & GX_VRAM_A)
        size += GX_VRAM_SIZE_ABCD;
    if (bit_mask & GX_VRAM_B)
        size += GX_VRAM_SIZE_ABCD;
    if (bit_mask & GX_VRAM_C)
        size += GX_VRAM_SIZE_ABCD;
    if (bit_mask & GX_VRAM_D)
        size += GX_VRAM_SIZE_ABCD;
    if (bit_mask & GX_VRAM_E)
        size += GX_VRAM_SIZE_E;
    if (bit_mask & GX_VRAM_F)
        size += GX_VRAM_SIZE_FGI;
    if (bit_mask & GX_VRAM_G)
        size += GX_VRAM_SIZE_FGI;
    if (bit_mask & GX_VRAM_H)
        size += GX_VRAM_SIZE_H;
    if (bit_mask & GX_VRAM_I)
        size += GX_VRAM_SIZE_FGI;
    return size;
}

int GX_GetSizeOfTex(void)
{
    return GX_GetSizeOfX_(g_gx_state.tex);
}

int GX_GetSizeOfTexPltt(void)
{
    return GX_GetSizeOfX_(g_gx_state.texPltt);
}
