#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Transition.h"
#include "Ov007Settings.h"
#include "Ov007Model.h"
#include "Ov007Figure.h"

extern "C" {
extern void FigureScene_Destroy(void);
extern void PickerScene_Destroy(void);
extern void MeshScene_Destroy(void);
extern void Menu_ResetVisit(void);
extern void Menu_LoadScreenSet(int i);
extern void Menu_ShowBgLayerSet(int sel);
extern void RequestScreenFade(int kind, int flags, void (*onEnd)(void));
extern void Menu_SetupScene3D(int scene);
extern void Title_ResetPanels(void);
}

void Title_Enter(void) {
    switch (gMenuWork->states[STATES_SCREEN]->previousState) {
    case SCREEN_TITLE_RESTART:
        FigureScene_Destroy();
        break;
    case SCREEN_PICKER_EXIT:
        PickerScene_Destroy();
        break;
    case SCREEN_FILE_SELECT:
        MeshScene_Destroy();
        gMenuWork->callback(MENU_CMD_PLAY_TITLE_MUSIC);
        break;
    default:
        gMenuWork->settings->minigamesFailed = gMenuWork->callback(MENU_CMD_READ_MINIGAME_DATA);
        gMenuWork->settings->filesFailed = gMenuWork->callback(MENU_CMD_READ_FILES);
        gMenuWork->settings->dialogKind = 0;
        break;
    }

    Menu_ResetVisit();
    Menu_LoadScreenSet(MENU_SET_TITLE);
    Menu_ShowBgLayerSet(MENU_BGSET_TITLE);

    {
        Ov007Work *work = gMenuWork;
        if ((unsigned short)(short)(work->states[STATES_SCREEN]->previousState - SCREEN_PICKER_EXIT) <= SCREEN_TITLE_RESTART - SCREEN_PICKER_EXIT) {
            work->states[STATES_STEP]->requestedState = TITLE_RETURN;
        } else {
            switch (work->settings->bootArgs->status) {
            case BOOT_STATUS_POWER_ON:
            case BOOT_STATUS_RETURNED:
                work->states[STATES_STEP]->requestedState = TITLE_OPENING;
                break;
            case BOOT_STATUS_SOFT_RESET:
                work->states[STATES_STEP]->requestedState = TITLE_SHORT_OPENING;
                RequestScreenFade(SCREEN_FADE_FROM_BLACK_NO_OBJ, SCREEN_FADE_FORWARD | SCREEN_FADE_SUB_ONLY, 0);
                break;
            }
        }
    }

    gMenuWork->states[STATES_BUTTONS]->requestedState = BUTTONS_HIDDEN;

    gMenuWork->figureIndex = gMenuWork->nextFigureIndex;

    if (gMenuWork->nextFigureIndex == 0)
        gMenuWork->nextFigureIndex = 1;
    else
        gMenuWork->nextFigureIndex = 0;

    Menu_SetupScene3D(SCENE3D_TITLE_FACE);

    gMenuWork->model->visible = 0;
    gMenuWork->figure->model->visible = 0;
    gMenuWork->altFigure->model->visible = 0;
    Title_ResetPanels();
}
