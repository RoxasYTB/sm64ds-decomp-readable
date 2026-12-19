#include "menu/core/menu_work.h"
#include "menu/gfx2d/menu_sprite.h"
#include "menu/title/title_screen.h"

void Title_DrawScreenSprites(void) {
    int i;
    for (i = 0; i < MENU_NUM_SCREEN_SPRITES; i++) {
        gMenuWork->screenSprites[i]->Draw();
    }
}
