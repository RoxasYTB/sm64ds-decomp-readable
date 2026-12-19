#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Picker.h"

extern void InputLock_Set(int i);
extern void Menu_ShowBgLayerSet(int sel);
extern void Menu_LoadScreenSet(int i);
extern void FigureScene_Destroy(void);
extern void MenuEffect_RemoveAll(void);
extern void Menu_SetupScene3D(int scene);
extern Ov007MenuState *PickerScene_GetDisplayState(void);

#define PICKER_ENTRY_BUTTONS_FRAME 40

typedef char Ov007Work_transitionMode_must_be_at_0x20[(int)&((Ov007Work *)0)->transitionMode == 0x20
                                                          ? 1
                                                          : -1];

void PickerEntry_Update(void)
{
    Ov007Work *work = gMenuWork;
    Ov007MenuState *menuState = work->states[STATES_STEP];
    int state = menuState->currentState;
    int ticks = menuState->stateTicks;

    switch (state) {
    case PICKER_ENTRY_CAPTURE:
        if (ticks == 0) {
            work->pendingCapture = 1;
            InputLock_Set(0);
            return;
        }
        if (ticks != 1)
            return;
        work->pendingBgMode = MENU_BGMODE_PICKER_CAPTURE;
        Menu_ShowBgLayerSet(MENU_BGSET_HIDE_LAYER_1);
        gMenuWork->states[STATES_STEP]->requestedState = PICKER_ENTRY_LOAD;
        return;
    case PICKER_ENTRY_LOAD:
        if (ticks == 0) {
            Menu_LoadScreenSet(MENU_SET_PICKER);
            return;
        }
        if (ticks != 1)
            return;
        work->pendingBgMode = MENU_BGMODE_PICKER_BG0_TOP;
        Menu_ShowBgLayerSet(MENU_BGSET_SHOW_LAYER_0);
        gMenuWork->states[STATES_STEP]->requestedState = PICKER_ENTRY_RUN;
        return;
    case PICKER_ENTRY_RUN: {
        int leaving = 0;
        int transitionMode;
        if (ticks == 0) {
            FigureScene_Destroy();
            MenuEffect_RemoveAll();
            Menu_SetupScene3D(SCENE3D_PICKER);
        }
        if (ticks == PICKER_ENTRY_BUTTONS_FRAME) {
            gMenuWork->states[STATES_BUTTONS]->requestedState = BUTTONS_PICKER_ENTRY;
        }
        transitionMode = gMenuWork->transitionMode;
        switch (transitionMode) {
        case 1:
            if (PickerScene_GetDisplayState()->currentState == PICKER_DISPLAY_IDLE) {
                gMenuWork->states[STATES_SCREEN]->requestedState = SCREEN_PICKER_SHOW;
                leaving = 1;
            }
            break;
        case 0:
            if (PickerScene_GetDisplayState()->currentState == PICKER_DISPLAY_SHOW) {
                gMenuWork->states[STATES_SCREEN]->requestedState = SCREEN_PICKER_DRAW;
                leaving = 1;
            }
            break;
        }
        if (leaving) {
            gMenuWork->pendingBgMode = MENU_BGMODE_PICKER_LEAVE;
        }
        return;
    }
    }
}
