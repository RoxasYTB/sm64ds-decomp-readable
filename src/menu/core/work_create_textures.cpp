#include "menu/core/menu_work.h"
#include "menu/core/menu_file_cache.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu.h"

void Work_CreateTextures(void) {
    int i;
    BMD_File *menuTextures = (BMD_File *)FileCache_Get(FILE_SLOT_MENU_TEXTURES);
    for (i = 0; i < MENU_TEXTURE_COUNT; i++) {
        gMenuWork->textures[i] = Ov007Texture::CreateFromBmd(menuTextures, i);
    }
}
