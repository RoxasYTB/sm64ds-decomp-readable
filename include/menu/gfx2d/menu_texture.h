#ifndef OV007_TEXTURE_H
#define OV007_TEXTURE_H

#include "base_types.h"

#define OV007_TEXTURE_HAS_TEXELS  0x1
#define OV007_TEXTURE_HAS_PALETTE 0x2

struct BMDFile;

typedef struct MenuTexture {
    u32 flags;
    u32 fmt;
    const void* tex_src;
    u32 tex_size;
    u32 texAddr;
    u32 tex_size_s;
    u32 tex_size_t;
    const void* pltt_src;
    u32 pltt_size;
    u32 pltt_addr;
    u16 pltt_color_count;
#ifdef __cplusplus
    void clear_record();
    void free_record();
    void upload_to_vram();
    void bind_tex_image_param(u32 texGen, u32 repeat, u32 flip, u32 color0);
    void bind_bmd_record(struct BMDFile* file, int i);
    void bind_palette();
    static MenuTexture*
    create(int fmt, int tex_src, int tex_size_s, int tex_size_t, int pltt_src, unsigned short pltt_color_count);
    static MenuTexture* create_from_bmd(struct BMDFile* file, int index);
    void load_palette();
    void load_texels();
#endif
} MenuTexture;

typedef char Ov007TextureSizeMustBe0x2c[sizeof(MenuTexture) == 0x2c ? 1 : -1];

#endif
