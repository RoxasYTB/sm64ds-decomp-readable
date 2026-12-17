#include "Ov007Work.h"

extern void InputLock_Set(int i);
extern void Camera_FrameItemViews(void);
extern void ItemView_ResetSprite(struct Ov007ItemView *view, struct Ov007Camera *camera);

/* Resets the manager's per-visit state, re-aims camera 1
 * (Camera_FrameItemViews) and puts every item view back at its home point
 * under it. */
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
        ItemView_ResetSprite(gMenuWork->itemViews[i], gMenuWork->cameras[1]);
    }
}
