#ifndef DSMT_PICKER_SCENE_H
#define DSMT_PICKER_SCENE_H

#include "base_types.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/core/menu_state.h"
#include "menu/doodle/picker.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const Ov007PickerParams gPickerParams;
extern const u16 gPickerScaleAnimPeriods[6];
extern const unsigned char gPickerSpringSets[168];
extern s16 gPickerAllSnappedFrames[];

Ov007MenuState *PickerScene_GetDisplayState(void);
Ov007MenuState *PickerScene_GetMainState(void);
void PickerScene_Create(int mode, int drawingIndex);
void PickerScene_Destroy(void);
void PickerScene_Update(void);

#ifdef __cplusplus
}
#endif

Ov007MenuState *PickerScene_GetMoveAnimState(void);
Ov007MenuState *PickerScene_GetScaleAnimState(void);
int PickerScene_FadeToEdit(void);
int PickerScene_IsAwaitingTap(void);
int PickerScene_IsIdle(void);
int PickerScene_UpdateDrawing(void);
int PickerScene_UpdateIntro(int t);
int PickerScene_UpdateReplay(int param);
void PickerScene_BeginEdit(void);
void PickerScene_DrawSprites(Ov007Camera *camera);
void PickerScene_HandleDrawingKeys(void);
void PickerScene_HandleEditKeys(void);
void PickerScene_SetDeform(int mode, int percent, int range);
void PickerScene_StartDrawing(void);
void PickerScene_UpdateDisplay(void);
void PickerScene_UpdateEdit(void);
void PickerScene_UpdateMoveAnim(void);
void PickerScene_UpdatePicker(void);
void PickerScene_UpdateScaleAnim(void);

#endif
