#include "menu/core/menu_work.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/core/menu_input_lock.h"
#include "menu/item/item_viewer.h"
#include "menu/core/menu.h"

void Menu_ResetVisit(void)
{
    InputLock_Set(0);
    gMenuWork->pendingCapture = 0;
    gMenuWork->pendingBgMode = 1;
    gMenuWork->pendingChoice = MENU_CHOICE_NONE;
    gMenuWork->choiceReady = 0;
    gMenuWork->frameCount = 0;
    gMenuWork->chosenItemId = -1;
    gMenuWork->cameraPreset = 0;
    gMenuWork->transitionMode = 1;
    Camera_FrameItemViews();
    int i;
    for (i = 0; i < MENU_ITEM_VIEW_COUNT; i++) {
        gMenuWork->itemViews[i]->ResetSprite(gMenuWork->cameras[1]);
    }
}
