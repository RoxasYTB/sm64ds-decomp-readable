#include "types.h"
#include "BMD_File.h"
#include "Ov007Texture.h"
#include "dsmt/g2d.h"

void Ov007Texture::BindBmdRecord(struct BMD_File *file, int i) {
    struct BMD_Texture *texture = &file->textures[i];
    struct BMD_Palette *palette = &file->palettes[i];

    texSrc = texture->data;
    plttSrc = palette->data;
}
