#include "Ov007Work.h"
#include "Ov007Sprite.h"
#include "dsmt/title.h"

void Title_DrawScreenSprites(void) {
    int i;
    for (i = 0; i < MENU_NUM_SCREEN_SPRITES; i++) {
        gMenuWork->screenSprites[i]->Draw();
    }
}
