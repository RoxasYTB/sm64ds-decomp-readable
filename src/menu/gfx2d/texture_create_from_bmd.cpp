#include "engine/model/model_file.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/gfx2d/menu_texture_loader.h"

Ov007Texture* Ov007Texture::create_from_bmd(struct BMDFile* file, int index)
{
    BMDTexture* texture = &file->textures[index];
    unsigned flags = texture->flags;
    BMDPalette* palette = &file->palettes[index];
    return Ov007Texture::create(
            (flags << 3) >> 29,
            reinterpret_cast<int>(texture->data),
            (flags << 9) >> 29,
            (flags << 6) >> 29,
            reinterpret_cast<int>(palette->data),
            static_cast<unsigned short>(static_cast<int>(palette->size) / 2)
    );
}
