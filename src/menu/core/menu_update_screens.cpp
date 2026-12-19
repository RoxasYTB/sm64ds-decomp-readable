#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/item/item_state.h"
#include "menu/file_select/file_select.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/item/menu_item.h"
#include "menu/item/item_viewer.h"
#include "menu/core/menu.h"
#include "menu/core/menu_message_window.h"
#include "menu/doodle/doodle.h"
#include "menu/title/title_screen.h"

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
        step->Init(0);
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
        gMenuWork->pad->ClearFrameCounts();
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
        gMenuWork->itemViews[i]->Update();
    }
    for (i = 0; i < MENU_ITEM_NODE_COUNT; i++) {
        gMenuWork->itemNodes[i]->Update();
    }
    for (i = 0; i < MENU_LAYER_SLOT_COUNT; i++) {
        gMenuWork->layerSlots[i]->Update();
    }
}
