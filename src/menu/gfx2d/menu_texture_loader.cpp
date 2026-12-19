#include "base_types.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_vram_load.h"
#include "menu/gfx2d/menu_texture.h"
#include "nitro/gx/gx_3d_immediate.h"
#include "nitro/os/os_cpu_mode.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/menu_texture_loader.h"

#define TEXIMAGE_PARAM_NONE 0x40000000
#define TEXTURE_MIN_SIZE 8

#define TEXTURE_BANK_SIZE   0x20000
#define TEXPLTT_BANK_E_SIZE 0x10000
#define TEXPLTT_BANK_FG_SIZE 0x4000

u32 gTextureNextSlot;
u32 gPaletteRegionEnd;
u32 gTextureRegionEnd;
u32 gPaletteNextSlot;

void Texture_ResetRegions(void) {
    int texBanks = GX_GetBankForTex();
    int plttBanks = GX_GetBankForTexPltt();

    gTextureNextSlot = 0;
    gTextureRegionEnd = 0;
    gPaletteNextSlot = 0;
    gPaletteRegionEnd = 0;

    switch (texBanks) {
    case GX_VRAM_A:
    case GX_VRAM_B:
    case GX_VRAM_C:
    case GX_VRAM_D:
        gTextureRegionEnd = TEXTURE_BANK_SIZE;
        break;
    case GX_VRAM_A | GX_VRAM_B:
    case GX_VRAM_A | GX_VRAM_C:
    case GX_VRAM_B | GX_VRAM_C:
    case GX_VRAM_A | GX_VRAM_D:
    case GX_VRAM_B | GX_VRAM_D:
    case GX_VRAM_C | GX_VRAM_D:
        gTextureRegionEnd = TEXTURE_BANK_SIZE * 2;
        break;
    case GX_VRAM_A | GX_VRAM_B | GX_VRAM_C:
    case GX_VRAM_A | GX_VRAM_B | GX_VRAM_D:
    case GX_VRAM_A | GX_VRAM_C | GX_VRAM_D:
    case GX_VRAM_B | GX_VRAM_C | GX_VRAM_D:
        gTextureRegionEnd = TEXTURE_BANK_SIZE * 2 + TEXTURE_BANK_SIZE;
        break;
    case GX_VRAM_A | GX_VRAM_B | GX_VRAM_C | GX_VRAM_D:
        gTextureRegionEnd = TEXTURE_BANK_SIZE * 4;
        break;
    }

    switch (plttBanks) {
    case 0:
        break;
    case GX_VRAM_F:
    case GX_VRAM_G:
        gPaletteRegionEnd = TEXPLTT_BANK_FG_SIZE;
        break;
    case GX_VRAM_F | GX_VRAM_G:
        gPaletteRegionEnd = TEXPLTT_BANK_FG_SIZE * 2;
        break;
    case GX_VRAM_E:
        gPaletteRegionEnd = TEXPLTT_BANK_E_SIZE;
        break;
    case GX_VRAM_E | GX_VRAM_F:
        gPaletteRegionEnd = TEXPLTT_BANK_E_SIZE + TEXPLTT_BANK_FG_SIZE;
        break;
    case GX_VRAM_E | GX_VRAM_F | GX_VRAM_G:
        gPaletteRegionEnd = TEXPLTT_BANK_E_SIZE + TEXPLTT_BANK_FG_SIZE * 2;
        break;
    }
}

void Texture_InitRegions(int textureOffset, int paletteOffset) {
    Texture_ResetRegions();
    gTextureNextSlot = textureOffset;
    gPaletteNextSlot = paletteOffset;
}

int Texture_GetNextTextureSlot(void) {
    return gTextureNextSlot;
}

int Texture_GetNextPaletteSlot(void) {
    return gPaletteNextSlot;
}

void Texture_GetSizes(int fmt, int width, int height, int colorCount, u32 *texSize, u32 *plttSize) {
    switch (fmt) {
    case GX_TEXFMT_NONE:
        *texSize = 0;
        *plttSize = 0;
        break;
    case GX_TEXFMT_A3I5:
        *texSize = width * height;
        *plttSize = colorCount << 1;
        break;
    case GX_TEXFMT_PLTT4:
        *texSize = (unsigned)(width * height) >> 2;
        *plttSize = colorCount << 1;
        break;
    case GX_TEXFMT_PLTT16:
        *texSize = (unsigned)(width * height) >> 1;
        *plttSize = colorCount << 1;
        break;
    case GX_TEXFMT_PLTT256:
        *texSize = width * height;
        *plttSize = colorCount << 1;
        break;
    case GX_TEXFMT_COMP4x4:
        *texSize = 0;
        *plttSize = 0;
        break;
    case GX_TEXFMT_A5I3:
        *texSize = width * height;
        *plttSize = colorCount << 1;
        break;
    case GX_TEXFMT_DIRECT:
        *texSize = 0;
        *plttSize = 0;
        break;
    default:
        break;
    }
}

Ov007Texture *Ov007Texture::Create(int fmt, int texSrc, int sizeS, int sizeT, int plttSrc, unsigned short plttColorCount) {
    Ov007Texture *tex = (Ov007Texture *)MenuMem_Alloc(0, sizeof(Ov007Texture));
    int width = TEXTURE_MIN_SIZE << sizeS;
    int height = TEXTURE_MIN_SIZE << sizeT;
    tex->ClearRecord();
    tex->fmt = fmt;
    tex->texSrc = (const void *)texSrc;
    tex->sizeS = sizeS;
    tex->sizeT = sizeT;
    tex->plttSrc = (const void *)plttSrc;
    tex->plttColorCount = plttColorCount;
    if (texSrc != 0)
        tex->flags |= OV007_TEXTURE_HAS_TEXELS;
    if (plttSrc != 0)
        tex->flags |= OV007_TEXTURE_HAS_PALETTE;
    Texture_GetSizes(fmt, width, height, plttColorCount, &tex->texSize, &tex->plttSize);
    return tex;
}

#pragma long_calls on
void Ov007Texture::FreeRecord() {
    MenuMem_Free(this);
}
#pragma long_calls off

void Ov007Texture::ClearRecord() {
    this->flags = 0;
    this->fmt = 0;
    this->texSrc = 0;
    this->sizeS = 0;
    this->sizeT = 0;
    this->texSize = 0;
    this->texAddr = 0;
    this->plttSrc = 0;
    this->plttColorCount = 0;
    this->plttSize = 0;
    this->plttAddr = 0;
}

void Ov007Texture::LoadTexels() {
    if (!(flags & OV007_TEXTURE_HAS_TEXELS))
        return;

    if (gTextureNextSlot + texSize <= gTextureRegionEnd) {
        GX_BeginLoadTex();
        GX_LoadTex(texSrc, gTextureNextSlot, texSize);
        GX_EndLoadTex();

        texAddr = gTextureNextSlot;
        gTextureNextSlot += texSize;
    } else {
        OS_Terminate();
    }
}

void Ov007Texture::LoadPalette() {
    if (!(flags & OV007_TEXTURE_HAS_PALETTE))
        return;

    if (gPaletteNextSlot + plttSize <= gPaletteRegionEnd) {
        GX_BeginLoadTexPltt();
        GX_LoadTexPltt(plttSrc, gPaletteNextSlot, plttSize);
        GX_EndLoadTexPltt();

        plttAddr = gPaletteNextSlot;
        gPaletteNextSlot += plttSize;
    } else {
        OS_Terminate();
    }
}

void Ov007Texture::UploadToVram() {
    LoadTexels();
    LoadPalette();
}

void Ov007Texture::BindTexImageParam(u32 texGen, u32 repeat, u32 flip, u32 color0) {
    if (this != 0) {
        G3_TexImageParam((GXTexFmt)this->fmt, (GXTexGen)texGen, (GXTexSizeS)this->sizeS,
                         (GXTexSizeT)this->sizeT, (GXTexRepeat)repeat, (GXTexFlip)flip,
                         (GXTexPlttColor0)color0, this->texAddr);
    } else {
        reg_G3_TEXIMAGE_PARAM = TEXIMAGE_PARAM_NONE;
    }
}

void Ov007Texture::BindPalette() {
    if (this) {
        G3_TexPlttBase(plttAddr, (GXTexFmt)fmt);
    } else {
        reg_G3_TEXPLTT_BASE = 0;
    }
}
