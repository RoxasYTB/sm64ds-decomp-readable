#include "base_types.h"
#include "engine/model/model_file.h"
#include "menu/gfx2d/menu_texture.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007Texture::bind_bmd_record(struct BMDFile *file, int i) {
    struct BMDTexture *texture = &file->textures[i];
    struct BMDPalette *palette = &file->palettes[i];

    tex_src = texture->data;
    pltt_src = palette->data;
}
