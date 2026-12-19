#ifndef DSMT_TITLE_H
#define DSMT_TITLE_H

#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "menu/gfx3d/figure_model.h"

#ifdef __cplusplus
extern "C" {
#endif

extern int g_opening_touch_tick;
extern int g_opening_rise_tick;

void title_restart_enter(void);
void title_restart_update(void);
void title_draw_screen_sprites(void);
int title_get_growth_ease(int frame, int *out);
void title_get_zoom_target(VecFx32 *out, fx32 *distance);
void title_hold_anims(void);
void title_on_faded_in(void);
void title_on_leave_faded(void);
void title_opening_figure_hook(Ov007Figure *figure);
void title_reset_panels(void);
void title_start_model_anim(int anim, int start_frame, int fade_frames);
void title_update(void);
void title_update_dialog(void);
void title_update_grow(void);
int title_update_growth_ease(void);
void title_update_idle(void);
void title_update_leave(void);
void title_update_opening(void);
void title_update_return(void);
void title_update_settings(void);
void title_update_short_opening(void);
void title_update_wait(void);
void title_update_zoom(void);

#ifdef __cplusplus
}
#endif

void title_draw_models(void);
void title_enter(void);

#endif
