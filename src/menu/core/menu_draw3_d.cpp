#include "nitro/gx/gx_3d_engine.h"
#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/settings_screen.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/core/menu_cursor.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/item/item_viewer.h"
#include "menu/core/menu.h"
#include "menu/core/menu_effects.h"
#include "menu/gfx3d/mesh_stage.h"
#include "menu/core/menu_message_window.h"
#include "menu/doodle/doodle_stage.h"
#include "menu/core/menu_screen_fade.h"
#include "menu/title/title_screen.h"

void Menu_Draw3D(void) {
    Ov007MenuState *screen;
    Ov007MenuState *step;
    int i;
    int j;
    int drawModel = 1;
    screen = gMenuWork->states[STATES_SCREEN];
    step = gMenuWork->states[STATES_STEP];
    if (screen->currentState != SCREEN_TITLE &&
        (screen->currentState != SCREEN_PICKER_ENTRY || step->currentState != 0)) {
        drawModel = 0;
    }
    gMenuWork->paletteBufs[0]->LoadToonTable();
    G3X_Reset();
    G3X_ResetMtxStack();
    G3X_SetClearColor(GX_RGB(31, 31, 31), 0, GX_RGB(31, 31, 31), GX_RGB(31, 1, 0), true);
    Camera_Load(1);
    switch (screen->currentState) {
    case 0:
        break;
    case 1:
        if (step->currentState == PICKER_ENTRY_RUN) {
            PickerScene_DrawSprites(gMenuWork->cameras[1]);
        }
        break;
    case SCREEN_PICKER_SHOW:
    case SCREEN_PICKER_DRAW:
    case SCREEN_PICKER_EXIT:
        PickerScene_DrawSprites(gMenuWork->cameras[1]);
        break;
    case SCREEN_FILE_SELECT:
        for (i = BUTTON_FILE_A; i <= BUTTON_FILE_C; i++) {
            s16 *total = &gMenuWork->settings->starCounts[i - BUTTON_FILE_A];
            gMenuWork->itemViews[i]->DrawNumber(*total);
        }
        break;
    case SCREEN_TITLE_RESTART:
        break;
    }

    if (drawModel != 0) {
        Title_DrawScreenSprites();
    }
    if (MessageWindow_GetKind() != 0) {
        MessageWindow_Draw();
    }
    for (j = 0; j < MENU_ITEM_VIEW_COUNT; j++) {
        gMenuWork->itemViews[j]->Draw(gMenuWork->cameras[1]);
    }

    Cursor_Draw();
    Camera_Load(0);
    Light_UpdateDirection(gMenuWork->lights[0]);
    Light_Load(gMenuWork->lights[0]);
    switch (screen->currentState) {
    case 0:
        Light_UpdateDirection(gMenuWork->lights[1]);
        Light_Load(gMenuWork->lights[1]);
        break;
    case 1:
        if (step->currentState == PICKER_ENTRY_RUN) {
            PickerScene_UpdateDisplay();
        }
        break;
    case SCREEN_PICKER_SHOW:
    case SCREEN_PICKER_DRAW:
    case SCREEN_PICKER_EXIT:
        PickerScene_UpdateDisplay();
        break;
    case SCREEN_FILE_SELECT:
        MeshScene_Draw();
        break;
    case SCREEN_TITLE_RESTART:
        break;
    }

    MenuEffect_UpdateAndDraw(&gMenuWork->cameras[0]->viewMatrix, 1);
    if (drawModel != 0) {
        Title_DrawModels();
    }
    ScreenFade_Draw(gMenuWork->cameras[0]);
}
