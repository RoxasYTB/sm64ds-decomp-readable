#include "Ov007Work.h"
#include "Ov007Sprite.h"

/* Draws the three screen sprites, each with its drop shadow
 * (Sprite_Draw). */
void Title_DrawScreenSprites(void) {
    int i;
    for (i = 0; i < MENU_NUM_SCREEN_SPRITES; i++) {
        Sprite_Draw(gMenuWork->screenSprites[i]);
    }
}
