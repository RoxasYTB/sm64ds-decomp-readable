//cpp
#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"
#include "Ov007Model.h"
#include "Ov007Figure.h"

extern "C" {
extern void FigureScene_Destroy(void);
extern void PickerScene_Destroy(void);
extern void MeshScene_Destroy(void);
extern void Menu_ResetVisit(void);
extern void Menu_LoadScreenSet(int i);
extern void Menu_ShowBgLayerSet(int i);
extern void RequestScreenFade(int kind, int flags, void (*onEnd)(void));
extern void Menu_SetupScene3D(int i);
extern void Title_ResetPanels(void);
}

/* Enter handler of screen 0 (the title): tears down the screen it came from
 * (at boot, reads the save files and minigame data), starts the opening
 * (states[1] 11), the intro after a soft reset (10) or the return fade (5),
 * and swaps in the other figure (Mario's / Yoshi's face). */
void Title_Enter(void) {
    switch (gMenuWork->states[0]->previousState) {
    case 6:
        FigureScene_Destroy();
        break;
    case 4:
        PickerScene_Destroy();
        break;
    case 5:
        MeshScene_Destroy();
        gMenuWork->callback(0x11);
        break;
    default:
        gMenuWork->settings->minigamesFailed = gMenuWork->callback(0x15);
        gMenuWork->settings->filesFailed = gMenuWork->callback(0x14);
        gMenuWork->settings->dialogKind = 0;
        break;
    }

    Menu_ResetVisit();
    Menu_LoadScreenSet(1);
    Menu_ShowBgLayerSet(0);

    {
        Ov007Work *bb = gMenuWork;
        if ((unsigned short)(short)(bb->states[0]->previousState - 4) <= 2) {
            bb->states[1]->requestedState = 5;
        } else {
            switch (bb->settings->bootArgs->status) {
            case 0:
            case 2:
                bb->states[1]->requestedState = 0xb;
                break;
            case 1:
                bb->states[1]->requestedState = 0xa;
                RequestScreenFade(3, 0xa, 0);
                break;
            }
        }
    }

    gMenuWork->states[2]->requestedState = 0;

    gMenuWork->figureIndex = gMenuWork->nextFigureIndex;

    if (gMenuWork->nextFigureIndex == 0)
        gMenuWork->nextFigureIndex = 1;
    else
        gMenuWork->nextFigureIndex = 0;

    Menu_SetupScene3D(0);

    gMenuWork->model->visible = 0;
    gMenuWork->figure->model->visible = 0;
    gMenuWork->altFigure->model->visible = 0;
    Title_ResetPanels();
}
