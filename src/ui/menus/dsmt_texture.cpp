//cpp
/* dsmt_texture -- ov007 unit: 13 functions, .text only.
 *
 * The title menu's textures. ov007 is the title and file-select menu
 * program that dScDSMT_c hosts; outside dScDSMT_c it has no ROM RTTI or
 * vtable, so no class name is claimed; the file is named after
 * its module.
 *
 * What the code does. A texture is one 0x2c-byte Ov007Texture record:
 * Texture_Create allocates and fills one from a BMD texture and
 * palette pair (Texture_CreateFromBmd), Texture_GetSizes working out its
 * texel and palette byte sizes, and FreeRecord frees one.
 * UploadToVram uploads a record's texels and palette into VRAM.
 * Each comes from a bump allocator over one region: four bss words hold
 * the next free texture slot (gTextureNextSlot) and the region's end
 * (gTextureRegionEnd), and the next free palette slot
 * (gPaletteNextSlot) and that region's end (gPaletteRegionEnd).
 * Texture_InitRegions (called from Menu_InitVramAllocators) sizes both regions
 * from the VRAM banks mapped to texture and palette use and starts each
 * at the given offset; Texture_GetNextTextureSlot and Texture_GetNextPaletteSlot read the two next
 * slots back. BindTexImageParam and Texture_BindPalette bind a record for
 * drawing, writing its TEXIMAGE_PARAM and PLTT_BASE.
 *
 * Edges: the four bss words are referenced by these
 * functions and nothing else in the overlay. BindTexImageParam and
 * Texture_BindPalette touch no data; their callers (Sprite_DrawQuad,
 * Mesh_Draw) are outside the run, but both functions take the
 * record the rest of the unit builds. The previous function,
 * Cell_Free, is a callee of SpriteBank_Destroy's module; the
 * next one, Stroke_DrawRibbon, references no ov007 data and is called
 * only from Picker_DrawToLimit / Picker_DrawHighlighted / Picker_DrawAll. Both edges are
 * medium.
 *
 * Emission order: mwccarm 2004/b56 emits one .text section per function in
 * the reverse of source order, so the highest-address function is written
 * first here and the functions come out in ROM order.
 *
 * The Texture_ names are coined from the
 * bodies, after the in-tree Ov007Texture (include/Ov007Texture.h).
 */
#include "types.h"
#include "nitro/gx/gx_vramcnt.h"
#include "nitro/gx/gx_load.h"
#include "Ov007Texture.h"
#include "nitro/gx/g3imm.h"
#include "nitro/os/system.h"
#include "Ov007MenuMem.h"

/* TEXIMAGE_PARAM with only bit 30 set (texture coordinate mode 1): no texture. */
#define TEXIMAGE_PARAM_NONE 0x40000000
#define TEXTURE_MIN_SIZE 8 /* smallest texture dimension, px; sizeS and sizeT are log2 steps above it */

/* Texture VRAM is banks A-D of 128 KB each; texture palette VRAM is bank E (64 KB) or
 * banks F and G (16 KB each). */
#define TEXTURE_BANK_SIZE   0x20000
#define TEXPLTT_BANK_E_SIZE 0x10000
#define TEXPLTT_BANK_FG_SIZE 0x4000

u32 gTextureNextSlot; /* next free texture slot */
u32 gPaletteRegionEnd; /* end of the palette region */
u32 gTextureRegionEnd; /* end of the texture region */
u32 gPaletteNextSlot; /* next free palette slot */

void Texture_GetSizes(int fmt, int width, int height, int colorCount, u32 *texSize, u32 *plttSize);

/* Resets both regions to start at 0: the texture region's end from the
 * texture VRAM banks GX_GetBankForTex reports (one 0x20000-byte bank per
 * bit), the palette region's end from the palette banks GX_GetBankForTexPltt
 * reports. */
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

/* Sizes both regions and starts them at the given VRAM offsets. */
void Texture_InitRegions(int textureOffset, int paletteOffset) {
    Texture_ResetRegions();
    gTextureNextSlot = textureOffset;
    gPaletteNextSlot = paletteOffset;
}

/* The next free texture slot. */
int Texture_GetNextTextureSlot(void) {
    return gTextureNextSlot;
}

/* The next free palette slot. */
int Texture_GetNextPaletteSlot(void) {
    return gPaletteNextSlot;
}

/* Texel and palette byte sizes of a width x height texture of format fmt
 * with colorCount palette colours; the direct formats (GX_TEXFMT_NONE, GX_TEXFMT_COMP4x4 and GX_TEXFMT_DIRECT) are
 * given none. */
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

/* Allocates and fills a texture record for texels of format fmt at texSrc,
 * (8 << sizeS) by (8 << sizeT), with an optional palette of plttColorCount
 * colours at plttSrc. */
Ov007Texture *Texture_Create(int fmt, int texSrc, int sizeS, int sizeT, int plttSrc,
                             unsigned short plttColorCount) {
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

/* Frees a texture record. Built with long_calls, so the tail call is the
 * pooled `ldr ip,[pc]; bx ip` form; bracketed because the pragma is
 * positional. */
#pragma long_calls on
void Ov007Texture::FreeRecord() {
    MenuMem_Free(this);
}
#pragma long_calls off

/* Clears a texture record. */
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

/* Loads a record's texels at the next free texture slot, if it has any;
 * an overflowing region is fatal. */
void Texture_LoadTexels(Ov007Texture *tex) {
    if (!(tex->flags & OV007_TEXTURE_HAS_TEXELS))
        return;

    if (gTextureNextSlot + tex->texSize <= gTextureRegionEnd) {
        GX_BeginLoadTex();
        GX_LoadTex(tex->texSrc, gTextureNextSlot, tex->texSize);
        GX_EndLoadTex();

        tex->texAddr = gTextureNextSlot;
        gTextureNextSlot += tex->texSize;
    } else {
        OS_Terminate();
    }
}

/* Loads a record's palette at the next free palette slot, if it has one;
 * an overflowing region is fatal. */
void Texture_LoadPalette(Ov007Texture *tex) {
    if (!(tex->flags & OV007_TEXTURE_HAS_PALETTE))
        return;

    if (gPaletteNextSlot + tex->plttSize <= gPaletteRegionEnd) {
        GX_BeginLoadTexPltt();
        GX_LoadTexPltt(tex->plttSrc, gPaletteNextSlot, tex->plttSize);
        GX_EndLoadTexPltt();

        tex->plttAddr = gPaletteNextSlot;
        gPaletteNextSlot += tex->plttSize;
    } else {
        OS_Terminate();
    }
}

/* Loads a record's texels and palette into VRAM. */
void Ov007Texture::UploadToVram() {
    Texture_LoadTexels(this);
    Texture_LoadPalette(this);
}

/* Binds a record's texels for drawing: TEXIMAGE_PARAM gets its VRAM slot,
 * format and size with the given coordinate source (texGen), repeat, flip
 * and colour-0 bits. No record selects no texture. */
void Ov007Texture::BindTexImageParam(u32 texGen, u32 repeat, u32 flip, u32 color0) {
    if (this != 0) {
        G3_TexImageParam((GXTexFmt)this->fmt, (GXTexGen)texGen, (GXTexSizeS)this->sizeS,
                         (GXTexSizeT)this->sizeT, (GXTexRepeat)repeat, (GXTexFlip)flip,
                         (GXTexPlttColor0)color0, this->texAddr);
    } else {
        reg_G3_TEXIMAGE_PARAM = TEXIMAGE_PARAM_NONE;
    }
}

/* Binds a record's palette for drawing: PLTT_BASE gets its VRAM slot, in
 * 8-byte units for 4-colour textures (format 2) and 16-byte units
 * otherwise. No record writes 0. */
extern "C" void Texture_BindPalette(Ov007Texture *tex) {
    if (tex) {
        G3_TexPlttBase(tex->plttAddr, (GXTexFmt)tex->fmt);
    } else {
        reg_G3_TEXPLTT_BASE = 0;
    }
}
