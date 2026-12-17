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
    Ov007Work *g = gMenuWork;
    Ov007MenuState *r6 = g->states[0];
    Ov007MenuState *r5 = g->states[1];
    int i;

    for (i = 0; i < 24; i++) {
        gMenuWork->itemViews[i]->ItemView_HandleTouch(gMenuWork->touch);
    }

    MessageWindow_Update();
    MenuState_Update(r6);

    if (r6->stateTicks == 0) {
        MenuState_Init(r5, 0);
        switch (r6->currentState) {
        case 0: Title_Enter(); break;
        case 2: PickerShow_Enter(); break;
        case 3: PickerDraw_Enter(); break;
        case 4: PickerExit_Enter(); break;
        case 5: FileSelect_Enter(); break;
        case 6: TitleRestart_Enter(); break;
        }
    }

    MenuState_Update(r5);

    if (r6->stateTicks == 0 || r5->stateTicks == 0) {
        Pad_ClearFrameCounts(gMenuWork->pad);
    }

    switch (r6->currentState) {
    case 0: Title_Update(); break;
    case 1: PickerEntry_Update(); break;
    case 2: PickerShow_Update(); break;
    case 3: PickerDraw_Update(); break;
    case 4: PickerExit_Update(); break;
    case 5: FileSelect_Update(); break;
    case 6: TitleRestart_Update(); break;
    }

    MenuState_Update(gMenuWork->states[2]);

    gMenuWork->chosenItemId = -1;
    for (i = 0; i < 24; i++) {
        ItemView_Update(gMenuWork->itemViews[i]);
    }
    for (i = 0; i < 9; i++) {
        ItemNode_Update(gMenuWork->itemNodes[i]);
    }
    for (i = 0; i < 8; i++) {
        LayerSlot_Update(gMenuWork->layerSlots[i]);
    }
}
