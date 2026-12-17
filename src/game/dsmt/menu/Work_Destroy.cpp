//cpp
#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007MenuMem.h"
#include "Ov007Texture.h"

extern "C" void MenuState_Free(void *state);
extern "C" void Camera_Destroy(struct Ov007Camera *cam);
extern "C" void Light_Free(void *block);
extern "C" void Touch_Destroy(void *block);
extern "C" void Pad_Free(void *block);
extern "C" void Tween_Free(void *block);
extern "C" void FileCache_Release(int a);
extern "C" void PaletteBuf_Free(void *block);
extern "C" void ItemView_Destroy(struct Ov007ItemView *view);
extern "C" void Work_DestroyDisplay(void);
extern "C" void FigureScene_Destroy(void);
extern "C" void PickerScene_Destroy(void);
extern "C" void MeshScene_Destroy(void);

/* Frees everything the menu built, then the work block itself. */
extern "C" void Work_Destroy(void) {
    int i;

    if (gMenuWork->states[STATES_SCREEN] != 0) {
        MenuState_Free(gMenuWork->states[STATES_SCREEN]);
        gMenuWork->states[STATES_SCREEN] = 0;
    }
    if (gMenuWork->states[STATES_STEP] != 0) {
        MenuState_Free(gMenuWork->states[STATES_STEP]);
        gMenuWork->states[STATES_STEP] = 0;
    }
    if (gMenuWork->states[STATES_BUTTONS] != 0) {
        MenuState_Free(gMenuWork->states[STATES_BUTTONS]);
        gMenuWork->states[STATES_BUTTONS] = 0;
    }
    if (gMenuWork->cameras[0] != 0) {
        Camera_Destroy(gMenuWork->cameras[0]);
        gMenuWork->cameras[0] = 0;
    }
    if (gMenuWork->cameras[1] != 0) {
        Camera_Destroy(gMenuWork->cameras[1]);
        gMenuWork->cameras[1] = 0;
    }
    if (gMenuWork->lights[0] != 0) {
        Light_Free(gMenuWork->lights[0]);
        gMenuWork->lights[0] = 0;
    }
    if (gMenuWork->lights[1] != 0) {
        Light_Free(gMenuWork->lights[1]);
        gMenuWork->lights[1] = 0;
    }
    if (gMenuWork->touch != 0) {
        Touch_Destroy(gMenuWork->touch);
        gMenuWork->touch = 0;
    }
    if (gMenuWork->pad != 0) {
        Pad_Free(gMenuWork->pad);
        gMenuWork->pad = 0;
    }
    if (gMenuWork->tweens[0] != 0) {
        Tween_Free(gMenuWork->tweens[0]);
        gMenuWork->tweens[0] = 0;
    }
    if (gMenuWork->tweens[1] != 0) {
        Tween_Free(gMenuWork->tweens[1]);
        gMenuWork->tweens[1] = 0;
    }
    if (gMenuWork->settings != 0) {
        MenuMem_Free(gMenuWork->settings);
        gMenuWork->settings = 0;
    }

    for (i = 0; i < MENU_TEXTURE_COUNT; i++) {
        if (gMenuWork->textures[i] != 0) {
            ((Ov007Texture *)gMenuWork->textures[i])->FreeRecord();
            gMenuWork->textures[i] = 0;
        }
    }

    FileCache_Release(FILE_SLOT_MENU_TEXTURES);

    if (gMenuWork->paletteState != 0) {
        MenuState_Free(gMenuWork->paletteState);
        gMenuWork->paletteState = 0;
    }

    for (i = 0; i < 3; i++) {
        if (gMenuWork->paletteBufs[i] != 0) {
            PaletteBuf_Free(gMenuWork->paletteBufs[i]);
            gMenuWork->paletteBufs[i] = 0;
        }
    }

    for (i = 0; i < MENU_ITEM_VIEW_COUNT; i++) {
        if (gMenuWork->itemViews[i] != 0) {
            ItemView_Destroy(gMenuWork->itemViews[i]);
            gMenuWork->itemViews[i] = 0;
        }
    }

    Work_DestroyDisplay();
    FigureScene_Destroy();
    PickerScene_Destroy();
    MeshScene_Destroy();

    if (gMenuWork == 0) {
        return;
    }

    MenuMem_Free(gMenuWork);
    gMenuWork = 0;
}
