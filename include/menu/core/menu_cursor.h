#ifndef DSMT_CURSOR_H
#define DSMT_CURSOR_H

#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/gfx2d/menu_sprite.h"
#include "nitro/spi/spi_touch_panel.h"

#ifdef __cplusplus
extern "C" {
#endif

extern short g_cursor_mode_shadow_offsets[12];
extern unsigned char g_cursor_mode_shadow_polygon_ids[8];
extern unsigned char g_cursor_mode_sizes[12];
extern unsigned char g_cursor_mode_tex_coords[12];
extern unsigned char g_cursor_mode_textures[8];
extern short g_cursor_mode_shadow_offsets_y[];
extern unsigned char g_cursor_mode_sizes_height[];
extern unsigned char g_cursor_mode_tex_coords_t[];

Ov007MenuState *cursor_get_state(void);

#ifdef __cplusplus
}
#endif

int cursor_next_state(void);
void cursor_create(void);
void cursor_destroy(void);
void cursor_draw(void);
void cursor_get_mode_offset(int mode, s16 *dx, s16 *dy);
void cursor_set_sprite_mode(Ov007Sprite *sprite, int idx);
void cursor_touch_item(TPData *sample);
void cursor_update(TPData *sample);
void cursor_update_mode(void);
void cursor_update_parked(void);
void cursor_update_state(void);

#endif
