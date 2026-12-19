#include "BMD_File.h"
#include "dsmt/g2d.h"
#include "dsmt/texture.h"

Ov007Texture *Ov007Texture::CreateFromBmd(struct BMD_File *file, int index) {
    BMD_Texture *texture = &file->textures[index];
    unsigned flags = texture->flags;
    BMD_Palette *palette = &file->palettes[index];
    return Ov007Texture::Create((flags << 3) >> 29, reinterpret_cast<int>(texture->data),
                          (flags << 9) >> 29, (flags << 6) >> 29,
                          reinterpret_cast<int>(palette->data),
                          static_cast<unsigned short>(static_cast<int>(palette->size) / 2));
}
