#include "menu/core/menu_work.h"
#include "menu/core/menu_file_cache.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu.h"

void work_create_textures(void) {
    int i;
    BMDFile *menu_textures = (BMDFile *)file_cache_get(FILE_SLOT_MENU_TEXTURES);
    for (i = 0; i < MENU_TEXTURE_COUNT; i++) {
        g_menu_work->textures[i] = Ov007Texture::create_from_bmd(menu_textures, i);
    }
}
