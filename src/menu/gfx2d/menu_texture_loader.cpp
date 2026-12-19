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

u32 g_texture_next_slot;
u32 g_palette_region_end;
u32 g_texture_region_end;
u32 g_palette_next_slot;

void texture_reset_regions(void)
{
    int tex_banks = GX_GetBankForTex();
    int pltt_banks = GX_GetBankForTexPltt();

    g_texture_next_slot = 0;
    g_texture_region_end = 0;
    g_palette_next_slot = 0;
    g_palette_region_end = 0;

    switch (tex_banks) {
        case GX_VRAM_A:
        case GX_VRAM_B:
        case GX_VRAM_C:
        case GX_VRAM_D:
            g_texture_region_end = TEXTURE_BANK_SIZE;
            break;
        case GX_VRAM_A | GX_VRAM_B:
        case GX_VRAM_A | GX_VRAM_C:
        case GX_VRAM_B | GX_VRAM_C:
        case GX_VRAM_A | GX_VRAM_D:
        case GX_VRAM_B | GX_VRAM_D:
        case GX_VRAM_C | GX_VRAM_D:
            g_texture_region_end = TEXTURE_BANK_SIZE * 2;
            break;
        case GX_VRAM_A | GX_VRAM_B | GX_VRAM_C:
        case GX_VRAM_A | GX_VRAM_B | GX_VRAM_D:
        case GX_VRAM_A | GX_VRAM_C | GX_VRAM_D:
        case GX_VRAM_B | GX_VRAM_C | GX_VRAM_D:
            g_texture_region_end = TEXTURE_BANK_SIZE * 2 + TEXTURE_BANK_SIZE;
            break;
        case GX_VRAM_A | GX_VRAM_B | GX_VRAM_C | GX_VRAM_D:
            g_texture_region_end = TEXTURE_BANK_SIZE * 4;
            break;
    }

    switch (pltt_banks) {
        case 0:
            break;
        case GX_VRAM_F:
        case GX_VRAM_G:
            g_palette_region_end = TEXPLTT_BANK_FG_SIZE;
            break;
        case GX_VRAM_F | GX_VRAM_G:
            g_palette_region_end = TEXPLTT_BANK_FG_SIZE * 2;
            break;
        case GX_VRAM_E:
            g_palette_region_end = TEXPLTT_BANK_E_SIZE;
            break;
        case GX_VRAM_E | GX_VRAM_F:
            g_palette_region_end = TEXPLTT_BANK_E_SIZE + TEXPLTT_BANK_FG_SIZE;
            break;
        case GX_VRAM_E | GX_VRAM_F | GX_VRAM_G:
            g_palette_region_end = TEXPLTT_BANK_E_SIZE + TEXPLTT_BANK_FG_SIZE * 2;
            break;
    }
}

void texture_init_regions(int texture_offset, int palette_offset)
{
    texture_reset_regions();
    g_texture_next_slot = texture_offset;
    g_palette_next_slot = palette_offset;
}

int texture_get_next_texture_slot(void)
{
    return g_texture_next_slot;
}

int texture_get_next_palette_slot(void)
{
    return g_palette_next_slot;
}

void texture_get_sizes(int fmt, int width, int height, int color_count, u32* tex_size, u32* pltt_size)
{
    switch (fmt) {
        case GX_TEXFMT_NONE:
            *tex_size = 0;
            *pltt_size = 0;
            break;
        case GX_TEXFMT_A3I5:
            *tex_size = width * height;
            *pltt_size = color_count << 1;
            break;
        case GX_TEXFMT_PLTT4:
            *tex_size = (unsigned)(width * height) >> 2;
            *pltt_size = color_count << 1;
            break;
        case GX_TEXFMT_PLTT16:
            *tex_size = (unsigned)(width * height) >> 1;
            *pltt_size = color_count << 1;
            break;
        case GX_TEXFMT_PLTT256:
            *tex_size = width * height;
            *pltt_size = color_count << 1;
            break;
        case GX_TEXFMT_COMP4x4:
            *tex_size = 0;
            *pltt_size = 0;
            break;
        case GX_TEXFMT_A5I3:
            *tex_size = width * height;
            *pltt_size = color_count << 1;
            break;
        case GX_TEXFMT_DIRECT:
            *tex_size = 0;
            *pltt_size = 0;
            break;
        default:
            break;
    }
}

MenuTexture* MenuTexture::create(
        int fmt, int tex_src, int tex_size_s, int tex_size_t, int pltt_src, unsigned short pltt_color_count
)
{
    MenuTexture* tex = (MenuTexture*)menu_mem_alloc(0, sizeof(MenuTexture));
    int width = TEXTURE_MIN_SIZE << tex_size_s;
    int height = TEXTURE_MIN_SIZE << tex_size_t;
    tex->clear_record();
    tex->fmt = fmt;
    tex->tex_src = (const void*)tex_src;
    tex->tex_size_s = tex_size_s;
    tex->tex_size_t = tex_size_t;
    tex->pltt_src = (const void*)pltt_src;
    tex->pltt_color_count = pltt_color_count;
    if (tex_src != 0)
        tex->flags |= OV007_TEXTURE_HAS_TEXELS;
    if (pltt_src != 0)
        tex->flags |= OV007_TEXTURE_HAS_PALETTE;
    texture_get_sizes(fmt, width, height, pltt_color_count, &tex->tex_size, &tex->pltt_size);
    return tex;
}

#pragma long_calls on
void MenuTexture::free_record()
{
    menu_mem_free(this);
}
#pragma long_calls off

void MenuTexture::clear_record()
{
    this->flags = 0;
    this->fmt = 0;
    this->tex_src = 0;
    this->tex_size_s = 0;
    this->tex_size_t = 0;
    this->tex_size = 0;
    this->texAddr = 0;
    this->pltt_src = 0;
    this->pltt_color_count = 0;
    this->pltt_size = 0;
    this->pltt_addr = 0;
}

void MenuTexture::load_texels()
{
    if (!(flags & OV007_TEXTURE_HAS_TEXELS))
        return;

    if (g_texture_next_slot + tex_size <= g_texture_region_end) {
        GX_BeginLoadTex();
        GX_LoadTex(tex_src, g_texture_next_slot, tex_size);
        GX_EndLoadTex();

        texAddr = g_texture_next_slot;
        g_texture_next_slot += tex_size;
    } else {
        OS_Terminate();
    }
}

void MenuTexture::load_palette()
{
    if (!(flags & OV007_TEXTURE_HAS_PALETTE))
        return;

    if (g_palette_next_slot + pltt_size <= g_palette_region_end) {
        GX_BeginLoadTexPltt();
        GX_LoadTexPltt(pltt_src, g_palette_next_slot, pltt_size);
        GX_EndLoadTexPltt();

        pltt_addr = g_palette_next_slot;
        g_palette_next_slot += pltt_size;
    } else {
        OS_Terminate();
    }
}

void MenuTexture::upload_to_vram()
{
    load_texels();
    load_palette();
}

void MenuTexture::bind_tex_image_param(u32 texGen, u32 repeat, u32 flip, u32 color0)
{
    if (this != 0) {
        G3_TexImageParam(
                (GXTexFmt)this->fmt,
                (GXTexGen)texGen,
                (GXTexSizeS)this->tex_size_s,
                (GXTexSizeT)this->tex_size_t,
                (GXTexRepeat)repeat,
                (GXTexFlip)flip,
                (GXTexPlttColor0)color0,
                this->texAddr
        );
    } else {
        reg_G3_TEXIMAGE_PARAM = TEXIMAGE_PARAM_NONE;
    }
}

void MenuTexture::bind_palette()
{
    if (this) {
        G3_TexPlttBase(pltt_addr, (GXTexFmt)fmt);
    } else {
        reg_G3_TEXPLTT_BASE = 0;
    }
}
