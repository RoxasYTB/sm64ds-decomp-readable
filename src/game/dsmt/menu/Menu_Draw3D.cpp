//cpp
#include "nitro/gx/g3x.h"
#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"
#include "Ov007Camera.h"

extern "C" void PaletteBuf_LoadToonTable(struct Ov007PaletteBuf *buf);
extern void Camera_Load(int screen);
extern void PickerScene_DrawSprites(struct Ov007Camera *camera);
extern void ItemView_DrawNumber(struct Ov007ItemView *view, int number);
extern "C" void Title_DrawScreenSprites(void);
extern int MessageWindow_GetKind(void);
extern void MessageWindow_Draw(void);
extern void ItemView_Draw(struct Ov007ItemView *view, struct Ov007Camera *camera);
extern void Cursor_Draw(void);
extern "C" void Light_UpdateDirection(struct Ov007Light *light);
extern "C" void Light_Load(struct Ov007Light *light);
extern void PickerScene_UpdateDisplay(void);
extern void MeshScene_Draw(void);
extern void MenuEffect_UpdateAndDraw(Matrix4x3 *viewMatrix, int update);
extern void Title_DrawModels(void);
extern void ScreenFade_Draw(struct Ov007Camera *camera);

/* The menu's per-frame 3D draw. The title's screen sprites and models are
 * drawn only on the title screen and on the first step of the picker entry.
 * The picker is drawn on the picker screens (the entry from its third step);
 * the file select draws each file's star total on its button; the second
 * light is set only on the title screen. */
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
    PaletteBuf_LoadToonTable(gMenuWork->paletteBufs[0]);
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
            ItemView_DrawNumber(gMenuWork->itemViews[i], *total);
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
        ItemView_Draw(gMenuWork->itemViews[j], gMenuWork->cameras[1]);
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
