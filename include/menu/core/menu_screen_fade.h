#ifndef DSMT_SCREEN_FADE_H
#define DSMT_SCREEN_FADE_H

#include "base_types.h"
#include "menu/gfx3d/menu_camera.h"

#ifdef __cplusplus
extern "C" {
#endif

void request_screen_fade(int kind, int flags, void (*on_end)(void));

#ifdef __cplusplus
}
#endif

void screen_fade_create(void);
void screen_fade_destroy(void);
void screen_fade_draw(Ov007Camera *cam);
void screen_fade_start(void);
void screen_fade_update(void);

#endif
