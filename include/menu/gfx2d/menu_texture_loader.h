#ifndef DSMT_TEXTURE_H
#define DSMT_TEXTURE_H

#include "base_types.h"
#include "menu/gfx2d/menu_texture.h"

#ifdef __cplusplus
extern "C" {
#endif


#ifdef __cplusplus
}
#endif

int texture_get_next_palette_slot(void);
int texture_get_next_texture_slot(void);
void texture_get_sizes(int fmt, int width, int height, int color_count, u32 *tex_size, u32 *pltt_size);
void texture_init_regions(int texture_offset, int palette_offset);
void texture_reset_regions(void);

#endif
