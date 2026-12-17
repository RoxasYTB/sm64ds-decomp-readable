//cpp
#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Item.h"

extern void MessageWindow_Update(void);
extern "C" void MenuState_Update(Ov007MenuState *state);
extern void MenuState_Init(Ov007MenuState *state, int initialState);
extern void Title_Enter(void);
extern "C" void PickerShow_Enter(void);
extern "C" void PickerDraw_Enter(void);
extern void PickerExit_Enter(void);
extern "C" void FileSelect_Enter(void);
extern "C" void TitleRestart_Enter(void);
extern "C" void Pad_ClearFrameCounts(struct Ov007Pad *pad);
extern "C" void Title_Update(void);
extern "C" void PickerEntry_Update(void);
extern void PickerShow_Update(void);
extern "C" void PickerDraw_Update(void);
extern "C" void PickerExit_Update(void);
extern "C" void FileSelect_Update(void);
extern "C" void TitleRestart_Update(void);
extern void ItemView_Update(struct Ov007ItemView *view);
extern "C" void ItemNode_Update(struct Ov007ItemNode *self);
extern void LayerSlot_Update(struct Ov007LayerSlot *slot);

/* One frame of menu logic: item-view touches, the message window, the
 * states[0] screen machine (its enter handler on the first tick, then its
 * update), then every item view, item node and layer slot. Screens: 0 title,
 * 1 picker entry, 2 picker edit, 3 picker drawing, 4 picker exit, 5 file
 * select, 6 title restart. */
void Menu_UpdateScreens(void)
{
    Ov007Work *work = gMenuWork;
    Ov007MenuState *screen = work->states[STATES_SCREEN];
    Ov007MenuState *step = work->states[STATES_STEP];
    int i;

    for (i = 0; i < MENU_ITEM_VIEW_COUNT; i++) {
        gMenuWork->itemViews[i]->ItemView_HandleTouch(gMenuWork->touch);
    }

    MessageWindow_Update();
    MenuState_Update(screen);

    if (screen->stateTicks == 0) {
        MenuState_Init(step, 0);
        switch (screen->currentState) {
        case SCREEN_TITLE: Title_Enter(); break;
        case SCREEN_PICKER_SHOW: PickerShow_Enter(); break;
        case SCREEN_PICKER_DRAW: PickerDraw_Enter(); break;
        case SCREEN_PICKER_EXIT: PickerExit_Enter(); break;
        case SCREEN_FILE_SELECT: FileSelect_Enter(); break;
        case SCREEN_TITLE_RESTART: TitleRestart_Enter(); break;
        }
    }

    MenuState_Update(step);

    if (screen->stateTicks == 0 || step->stateTicks == 0) {
        Pad_ClearFrameCounts(gMenuWork->pad);
    }

    switch (screen->currentState) {
    case SCREEN_TITLE: Title_Update(); break;
    case SCREEN_PICKER_ENTRY: PickerEntry_Update(); break;
    case SCREEN_PICKER_SHOW: PickerShow_Update(); break;
    case SCREEN_PICKER_DRAW: PickerDraw_Update(); break;
    case SCREEN_PICKER_EXIT: PickerExit_Update(); break;
    case SCREEN_FILE_SELECT: FileSelect_Update(); break;
    case SCREEN_TITLE_RESTART: TitleRestart_Update(); break;
    }

    MenuState_Update(gMenuWork->states[STATES_BUTTONS]);

    gMenuWork->chosenItemId = -1;
    for (i = 0; i < MENU_ITEM_VIEW_COUNT; i++) {
        ItemView_Update(gMenuWork->itemViews[i]);
    }
    for (i = 0; i < MENU_ITEM_NODE_COUNT; i++) {
        ItemNode_Update(gMenuWork->itemNodes[i]);
    }
    for (i = 0; i < MENU_LAYER_SLOT_COUNT; i++) {
        LayerSlot_Update(gMenuWork->layerSlots[i]);
    }
}
