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

extern char g_pad_heap_name[];
extern int g_data_magic_word[];
extern const int *g_mario_drawing1_stroke_progress[30];
extern const int *g_mario_drawing2_stroke_progress[34];
extern const int *g_mario_drawing3_stroke_progress[37];
extern const int *g_yoshi_drawing1_stroke_progress[20];
extern const int *g_yoshi_drawing2_stroke_progress[32];
extern const int *g_yoshi_drawing3_stroke_progress[32];
extern const int g_mario_drawing1_point_counts[30];
extern const int g_mario_drawing2_point_counts[34];
extern const int g_mario_drawing3_point_counts[37];
extern const int g_yoshi_drawing1_point_counts[20];
extern const int g_yoshi_drawing2_point_counts[32];
extern const int g_yoshi_drawing3_point_counts[32];
extern const unsigned char *g_mario_drawing1_stroke_xs[30];
extern const unsigned char *g_mario_drawing1_stroke_ys[30];
extern const unsigned char *g_mario_drawing2_stroke_xs[34];
extern const unsigned char *g_mario_drawing2_stroke_ys[34];
extern const unsigned char *g_mario_drawing3_stroke_xs[37];
extern const unsigned char *g_mario_drawing3_stroke_ys[37];
extern const unsigned char *g_yoshi_drawing1_stroke_xs[20];
extern const unsigned char *g_yoshi_drawing1_stroke_ys[20];
extern const unsigned char *g_yoshi_drawing2_stroke_xs[32];
extern const unsigned char *g_yoshi_drawing2_stroke_ys[32];
extern const unsigned char *g_yoshi_drawing3_stroke_xs[32];
extern const unsigned char *g_yoshi_drawing3_stroke_ys[32];
extern Ov007PickerScene *s_picker_scene;
extern VecFx32 g_scene_light0_sources[];
extern VecFx32 g_title_light1_source;
extern char g_toon_palettes[];
extern char g_work_heap_name[];
extern int g_menu_cell_files[];
extern int g_menu_character_files[];
extern int g_menu_palette_files[];
extern int g_menu_screen_files[];
extern u8 g_menu_bg_layer_placement[][2];
extern u8 s_settings_row_palettes[];

void display_upload(void);
void work_create(void);
void menu_state_free(void *state);
void menu_state_update(Ov007MenuState *state);
void menu_choose(int choice);
void menu_fade_toon_palette(short palette, int frames);
void menu_init_vram_allocators(int phase);
int menu_is_first_boot_with_no_save(void);
void menu_load_screen_set(int idx);
void menu_open_file_select(void);
void menu_reset_visit(void);
void menu_return_to_title(void);
void menu_setup_scene3_d(int scene);
void menu_show_bg_layer_set(int sel);
void pad_free(void *block);
void portrait_load_next_drawing(int idx);
void settings_highlight_row(int mode);
void settings_open(void);
void settings_step_sound_mode(int step);
void settings_update_cursor(void);
void work_create_display(void);
void work_create_item_views(void);
void work_create_palettes(void);
void work_create_systems(void);
void work_create_textures(void);
void work_destroy(void);
void work_destroy_display(void);

#ifdef __cplusplus
}
#endif

void menu_draw3_d(void);
void menu_init3_d_engine(void);
void menu_load_sub_obj_chars(int idx);
void menu_stamp_data_magic(void);
void menu_update_screens(void);
void display_draw_oam(Ov007Display *d);

#endif
