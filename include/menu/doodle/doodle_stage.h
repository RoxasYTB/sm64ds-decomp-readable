#ifndef DSMT_PICKER_SCENE_H
#define DSMT_PICKER_SCENE_H

#include "base_types.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/core/menu_state.h"
#include "menu/doodle/picker.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const Ov007PickerParams g_picker_params;
extern const u16 g_picker_scale_anim_periods[6];
extern const unsigned char g_picker_spring_sets[168];
extern s16 g_picker_all_snapped_frames[];

Ov007MenuState* picker_scene_get_display_state(void);
Ov007MenuState* picker_scene_get_main_state(void);
void picker_scene_create(int mode, int drawing_index);
void picker_scene_destroy(void);
void picker_scene_update(void);

#ifdef __cplusplus
}
#endif

Ov007MenuState* picker_scene_get_move_anim_state(void);
Ov007MenuState* picker_scene_get_scale_anim_state(void);
int picker_scene_fade_to_edit(void);
int picker_scene_is_awaiting_tap(void);
int picker_scene_is_idle(void);
int picker_scene_update_drawing(void);
int picker_scene_update_intro(int t);
int picker_scene_update_replay(int param);
void picker_scene_begin_edit(void);
void picker_scene_draw_sprites(Ov007Camera* camera);
void picker_scene_handle_drawing_keys(void);
void picker_scene_handle_edit_keys(void);
void picker_scene_set_deform(int mode, int percent, int range);
void picker_scene_start_drawing(void);
void picker_scene_update_display(void);
void picker_scene_update_edit(void);
void picker_scene_update_move_anim(void);
void picker_scene_update_picker(void);
void picker_scene_update_scale_anim(void);

#endif
