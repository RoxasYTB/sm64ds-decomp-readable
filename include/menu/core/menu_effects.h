#ifndef DSMT_MENU_EFFECT_H
#define DSMT_MENU_EFFECT_H

#include "base_types.h"
#include "engine/math/matrix_types.h"

#ifdef __cplusplus
extern "C" {
#endif

extern char g_menu_effect_heap_name[];

void menu_effect_remove_all();
void menu_effect_upload_vram(void);

#ifdef __cplusplus
}
#endif

char *menu_effect_alloc(int x);
u32 menu_effect_alloc_palette_vram(u32 size, u32 from_low_address);
u32 menu_effect_alloc_texture_vram(u32 size, u32 is_texel4_x4);
void *menu_effect_get_system(int i);
void menu_effect_create(void);
void menu_effect_destroy(void);
void menu_effect_remove(int c);
void menu_effect_spawn(int idx, void *pos);
void menu_effect_update_and_draw(Matrix4x3 *view_matrix, int update);

#endif
