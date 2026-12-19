#include "base_types.h"
#include "engine/model/model_file.h"
#include "menu/gfx2d/menu_texture.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007Texture::BindBmdRecord(struct BMD_File *file, int i) {
    struct BMD_Texture *texture = &file->textures[i];
    struct BMD_Palette *palette = &file->palettes[i];

    texSrc = texture->data;
    plttSrc = palette->data;
}
