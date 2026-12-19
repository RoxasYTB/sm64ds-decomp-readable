#ifndef DSMT_G2D_H
#define DSMT_G2D_H

#include "base_types.h"
#include "engine/model/model_file.h"
#include "menu/gfx2d/bg_layer.h"
#include "menu/core/menu_display.h"
#include "menu/gfx2d/layer_slot.h"
#include "menu/gfx2d/oam_node.h"
#include "menu/gfx2d/palette_buffer.h"
#include "menu/gfx2d/sprite_bank.h"
#include "menu/gfx2d/sprite_group.h"
#include "menu/gfx2d/menu_texture.h"
#include "menu/core/transition_state.h"
#include "nitro/gx/gx_shared.h"

#ifdef __cplusplus
extern "C" {
#endif

extern int g_bg_mask_bits[];
extern int g_sprite_quad_scale;
extern unsigned short g_obj_height_table[][4];
extern unsigned short g_obj_width_table[][4];

void sprite_set_animation(Ov007OamNode* node, int anim_index, int mode, int rev, int frame);
Ov007BgLayer* bg_layer_create_from_file(int screen_file, int bg, int priority);
Ov007BgLayer* bg_layer_create(void* screen, int bg, int priority, u16 width, u16 height);
void bg_layer_free(void* block);
void bg_list_free(void* block);
void bg_screen_fill(void* screen, int rows, unsigned short tile);
void bg_screen_set_palette(unsigned short* entries, int count, int palette);
void char_record_free(void* block);
unsigned short color_blend(int fraction, int from, int to);
void layer_slot_uncover_sub_screen(void);
void oam_list_free(void* block);
int oam_list_draw(Ov007OamList* list, GXOamAttr* oam, int slot);
void oam_node_add_child(Ov007OamNode* parent, Ov007OamNode* child);
int oam_node_draw(
        GXOamAttr* oam,
        Ov007OamNode* node,
        int x,
        int y,
        int shown_in,
        unsigned char priority_in,
        int mosaic_in,
        int slot
);
void oam_clear_entries(int (*words)[2], unsigned count);
void oam_write_cell_entry(
        GXOamAttr* dst,
        const Ov007CellEntry* src,
        int xoff,
        int yoff,
        unsigned char prio,
        int flip,
        int mosaic,
        int affine_idx
);
void palette_buf_blend(int fraction, Ov007PaletteBuf* from, Ov007PaletteBuf* to, Ov007PaletteBuf* out);
void palette_buf_free(void* block);
void palette_free(void* block);
void sprite_emit_cells(
        int width, int height, fx32 tex_s, fx32 tex_t, int repeat_u, int repeat_v, u16* tilemap, int tex_width
);

#ifdef __cplusplus
}
#endif

void bg_screen_fill_tile_sequence(u16* screen, int rows, int palette);
void layer_slot_load_theme_palette(void);

#endif
