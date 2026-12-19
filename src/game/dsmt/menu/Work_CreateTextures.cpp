#include "Ov007Work.h"
#include "dsmt/file_cache.h"
#include "dsmt/g2d.h"
#include "dsmt/menu.h"

void Work_CreateTextures(void) {
    int i;
    BMD_File *menuTextures = (BMD_File *)FileCache_Get(FILE_SLOT_MENU_TEXTURES);
    for (i = 0; i < MENU_TEXTURE_COUNT; i++) {
        gMenuWork->textures[i] = Ov007Texture::CreateFromBmd(menuTextures, i);
    }
}
