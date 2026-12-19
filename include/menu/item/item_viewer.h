#ifndef DSMT_ITEM_VIEW_H
#define DSMT_ITEM_VIEW_H

#include "base_types.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/item/item_state.h"
#include "menu/gfx2d/menu_sprite.h"

typedef struct Ov007ItemRow {
    s32 hit_box_index;
    u32 flags;
    u8 sprite_mode;
    u8 depth_index;
    char pad_0a[2];
} Ov007ItemRow;

#ifdef __cplusplus
extern "C" {
#endif

extern const Ov007HitBox g_item8_hit_box_de;
extern const Ov007HitBox g_item8_hit_box_it;
extern const Ov007HitBox g_item_hit_boxes_es[2];
extern const Ov007HitBox g_item_hit_boxes[15];
extern const Ov007ItemLayout g_item_layouts_es[3];
extern const Ov007ItemLayout g_item_layouts[24];
extern const Ov007ItemRow g_item_rows[24];
extern const s16 g_number_sprite_positions[3][2];
extern const s32 g_item_depths[4];
extern const u16 g_item_tex_s_files[4];
extern const u16 g_item_tex_s_modes[4];
extern const u16 g_item_tex_s_panel[8];
extern const u16 g_item_tex_t_files[4];
extern const u16 g_item_tex_t_modes[4];
extern const u16 g_item_tex_t_panel[8];
extern const u8 g_item_sprite_sizes[16][2];
extern const u8 g_number_sprite_sizes[4][2];
extern const u8 g_number_sprite_tex_s[4];
extern const u8 g_number_sprite_tex_t[4];
extern const unsigned char g_digit_widths[12];

int choice_get_result(void);
void choice_open(int kind);

#ifdef __cplusplus
}
#endif

Ov007Sprite* number_sprite_create(int index);

#endif
