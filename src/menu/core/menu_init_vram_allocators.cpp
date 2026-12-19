#include "engine/model/model_simple.h"
#include "menu/core/menu.h"
#include "menu/gfx2d/menu_texture_loader.h"

void menu_init_vram_allocators(int phase)
{
    switch (phase) {
        case 0:
            initialise_vram_globals();
            break;
        case 1:
            texture_init_regions(vram_get_tex4_x4_texel_data_start(), vram_get_palette_start());
            break;
    }
}
