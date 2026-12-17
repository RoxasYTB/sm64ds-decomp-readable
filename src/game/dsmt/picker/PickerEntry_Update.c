#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern void InputLock_Set(int i);
extern void Menu_ShowBgLayerSet(int i);
extern void Menu_LoadScreenSet(int i);
extern void FigureScene_Destroy(void);
extern void MenuEffect_RemoveAll(void);
extern void Menu_SetupScene3D(int i);
extern Ov007MenuState *PickerScene_GetDisplayState(void);

typedef char Ov007Work_transitionMode_must_be_at_0x20[(int)&((Ov007Work *)0)->transitionMode == 0x20
                                                          ? 1
                                                          : -1];

/* Screen 1, from the title into the picker: captures the display, steps BG
 * modes 3 and 4, frees the figure scene, then waits for the picker's display
 * state (8 after a tap, 5 after a button) to go to screen 2 or 3. */
void PickerEntry_Update(void)
{
    Ov007Work *work = gMenuWork;
    Ov007MenuState *menuState = work->states[STATES_STEP];
    int state = menuState->currentState;
    int r5 = menuState->stateTicks;

    switch (state) {
    case 0:
        if (r5 == 0) {
            work->pendingCapture = 1;
            InputLock_Set(0);
            return;
        }
        if (r5 != 1)
            return;
        work->pendingBgMode = 3;
        Menu_ShowBgLayerSet(1);
        gMenuWork->states[STATES_STEP]->requestedState = 1;
        return;
    case 1:
        if (r5 == 0) {
            Menu_LoadScreenSet(2);
            return;
        }
        if (r5 != 1)
            return;
        work->pendingBgMode = 4;
        Menu_ShowBgLayerSet(2);
        gMenuWork->states[STATES_STEP]->requestedState = 2;
        return;
    case 2: {
        int hit = 0;
        int st2;
        if (r5 == 0) {
            FigureScene_Destroy();
            MenuEffect_RemoveAll();
            Menu_SetupScene3D(1);
        }
        if (r5 == 40) {
            gMenuWork->states[STATES_BUTTONS]->requestedState = 7;
        }
        st2 = gMenuWork->transitionMode;
        switch (st2) {
        case 1:
            if (PickerScene_GetDisplayState()->currentState == 8) {
                gMenuWork->states[STATES_SCREEN]->requestedState = 2;
                hit = 1;
            }
            break;
        case 0:
            if (PickerScene_GetDisplayState()->currentState == 5) {
                gMenuWork->states[STATES_SCREEN]->requestedState = 3;
                hit = 1;
            }
            break;
        }
        if (hit) {
            gMenuWork->pendingBgMode = 5;
        }
        return;
    }
    }
}
