#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007MenuMem.h"
#include "Ov007Texture.h"
#include "dsmt/figure_scene.h"
#include "dsmt/file_cache.h"
#include "dsmt/g2d.h"
#include "dsmt/g3d.h"
#include "dsmt/item_view.h"
#include "dsmt/math.h"
#include "dsmt/menu.h"
#include "dsmt/mesh_scene.h"
#include "dsmt/picker_scene.h"
#include "dsmt/touch.h"

void Work_Destroy(void) {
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
            gMenuWork->textures[i]->FreeRecord();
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
            gMenuWork->itemViews[i]->Destroy();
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
