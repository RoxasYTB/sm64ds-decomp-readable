#ifndef DSMT_SCREEN_FADE_H
#define DSMT_SCREEN_FADE_H

#include "base_types.h"
#include "menu/gfx3d/menu_camera.h"

#ifdef __cplusplus
extern "C" {
#endif

void RequestScreenFade(int kind, int flags, void (*onEnd)(void));

#ifdef __cplusplus
}
#endif

void ScreenFade_Create(void);
void ScreenFade_Destroy(void);
void ScreenFade_Draw(Ov007Camera *cam);
void ScreenFade_Start(void);
void ScreenFade_Update(void);

#endif
