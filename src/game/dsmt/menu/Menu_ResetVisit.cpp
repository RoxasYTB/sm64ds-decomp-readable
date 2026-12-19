#include "Ov007Work.h"
#include "dsmt/g3d.h"
#include "dsmt/input_lock.h"
#include "dsmt/item_view.h"
#include "dsmt/menu.h"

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
