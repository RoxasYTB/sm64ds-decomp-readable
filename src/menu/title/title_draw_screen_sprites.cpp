#include "menu/core/menu_work.h"
#include "menu/gfx2d/menu_sprite.h"
#include "menu/title/title_screen.h"

void title_draw_screen_sprites(void)
{
    int i;
    for (i = 0; i < MENU_NUM_SCREEN_SPRITES; i++) {
        g_menu_work->screen_sprites[i]->draw_self();
    }
}
