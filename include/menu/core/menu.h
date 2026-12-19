#ifndef DSMT_MENU_H
#define DSMT_MENU_H

#include "base_types.h"
#include "menu/core/menu_display.h"
#include "menu/core/menu_state.h"
#include "menu/core/menu_pad.h"
#include "nitro/fx/fx_types.h"
#include "menu/doodle/doodle_stage_view.h"

#ifdef __cplusplus
extern "C" {
#endif

extern char gPadHeapName[];
extern int gDataMagicWord[];
extern const int *gMarioDrawing1StrokeProgress[30];
extern const int *gMarioDrawing2StrokeProgress[34];
extern const int *gMarioDrawing3StrokeProgress[37];
extern const int *gYoshiDrawing1StrokeProgress[20];
extern const int *gYoshiDrawing2StrokeProgress[32];
extern const int *gYoshiDrawing3StrokeProgress[32];
extern const int gMarioDrawing1PointCounts[30];
extern const int gMarioDrawing2PointCounts[34];
extern const int gMarioDrawing3PointCounts[37];
extern const int gYoshiDrawing1PointCounts[20];
extern const int gYoshiDrawing2PointCounts[32];
extern const int gYoshiDrawing3PointCounts[32];
extern const unsigned char *gMarioDrawing1StrokeXs[30];
extern const unsigned char *gMarioDrawing1StrokeYs[30];
extern const unsigned char *gMarioDrawing2StrokeXs[34];
extern const unsigned char *gMarioDrawing2StrokeYs[34];
extern const unsigned char *gMarioDrawing3StrokeXs[37];
extern const unsigned char *gMarioDrawing3StrokeYs[37];
extern const unsigned char *gYoshiDrawing1StrokeXs[20];
extern const unsigned char *gYoshiDrawing1StrokeYs[20];
extern const unsigned char *gYoshiDrawing2StrokeXs[32];
extern const unsigned char *gYoshiDrawing2StrokeYs[32];
extern const unsigned char *gYoshiDrawing3StrokeXs[32];
extern const unsigned char *gYoshiDrawing3StrokeYs[32];
extern Ov007PickerScene *sPickerScene;
extern VecFx32 gSceneLight0Sources[];
extern VecFx32 gTitleLight1Source;
extern char gToonPalettes[];
extern char gWorkHeapName[];
extern int gMenuCellFiles[];
extern int gMenuCharacterFiles[];
extern int gMenuPaletteFiles[];
extern int gMenuScreenFiles[];
extern u8 gMenuBgLayerPlacement[][2];
extern u8 sSettingsRowPalettes[];

void Display_Upload(void);
void Work_Create(void);
void MenuState_Free(void *state);
void MenuState_Update(Ov007MenuState *state);
void Menu_Choose(int choice);
void Menu_FadeToonPalette(short palette, int frames);
void Menu_InitVramAllocators(int phase);
int Menu_IsFirstBootWithNoSave(void);
void Menu_LoadScreenSet(int idx);
void Menu_OpenFileSelect(void);
void Menu_ResetVisit(void);
void Menu_ReturnToTitle(void);
void Menu_SetupScene3D(int scene);
void Menu_ShowBgLayerSet(int sel);
void Pad_Free(void *block);
void Portrait_LoadNextDrawing(int idx);
void Settings_HighlightRow(int mode);
void Settings_Open(void);
void Settings_StepSoundMode(int step);
void Settings_UpdateCursor(void);
void Work_CreateDisplay(void);
void Work_CreateItemViews(void);
void Work_CreatePalettes(void);
void Work_CreateSystems(void);
void Work_CreateTextures(void);
void Work_Destroy(void);
void Work_DestroyDisplay(void);

#ifdef __cplusplus
}
#endif

void Menu_Draw3D(void);
void Menu_Init3DEngine(void);
void Menu_LoadSubObjChars(int idx);
void Menu_StampDataMagic(void);
void Menu_UpdateScreens(void);
void Display_DrawOam(Ov007Display *d);

#endif
