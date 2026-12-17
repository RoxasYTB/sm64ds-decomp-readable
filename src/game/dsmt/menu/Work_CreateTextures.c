#include "Ov007Work.h"

extern void *FileCache_Get(int slot);
extern void *Texture_CreateFromBmd(void *bmd, int index);

/* Builds the menu's textures from the menu textures BMD. */
void Work_CreateTextures(void) {
    int i;
    void *menuTextures = FileCache_Get(FILE_SLOT_MENU_TEXTURES);
    for (i = 0; i < MENU_TEXTURE_COUNT; i++) {
        gMenuWork->textures[i] = Texture_CreateFromBmd(menuTextures, i);
    }
}
