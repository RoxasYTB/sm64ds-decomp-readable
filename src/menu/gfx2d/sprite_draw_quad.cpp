#include "base_types.h"
#include "menu/gfx2d/menu_sprite.h"
#include "menu/gfx2d/menu_texture.h"
#include "nitro/fx/fx_types.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/gfx2d/menu_texture_loader.h"

void MenuSprite::draw_quad(u16 color, int alpha, int polygon_id, int flags, s16* offset)
{
    int texel_width = 0;
    u16* tilemap;
    u16 repeat_u = this->repeat_u;
    u16 repeat_v = this->repeat_v;
    int tex_s = this->tex_s << 12;
    int texel_height = 0;
    int tex_t = this->tex_t << 12;
    MenuTexture* texture;
    int texture_width;
    int quad_width;
    int quad_height;
    int use_colors;

    if (flags & 8) {
        tilemap = this->tilemap;
    } else {
        tilemap = 0;
    }
    if (alpha == 0) {
        return;
    }
    texture = (MenuTexture*)frames[frame];
    G3_Color(color);
    if (texture != 0) {
        texel_width = 8 << texture->tex_size_s;
        texel_height = 8 << texture->tex_size_t;
    }
    texture->bind_tex_image_param(1, tex_repeat, tex_flip, tex_color0);
    texture->bind_palette();
    texture_width = texel_width;
    REG_POLYGON_ATTR = polygon_attr | 0x80 | (polygon_id << 24) | (alpha << 16);
    if (texture != 0) {
        if (repeat_u == 1) {
            texel_width = width;
        }
        if (repeat_v == 1) {
            texel_height = height;
        }
    }
    G3_PushMtx();
    quad_width = world_width;
    quad_height = world_height;
    G3_Translate(offset[0] + -quad_width / 2, offset[1] + -quad_height / 2, offset[2]);
    G3_Scale(FX_MUL(quad_width, g_sprite_quad_scale), FX_MUL(quad_height, g_sprite_quad_scale), FX32_ONE);
    if (((flags & 1) == 0) && ((flags & 2) == 0)) {
        sprite_emit_cells(
                texel_width, texel_height, tex_s, tex_t, repeat_u, repeat_v, tilemap, texture_width
        );
    } else {
        use_colors = draw_flags & 2;
        G3_Begin(GX_BEGIN_QUADS);
        if (use_colors) {
            G3_Color(corner_colors[0]);
        }
        G3_TexCoord(tex_s, tex_t);
        G3_Vtx(0, FX32_ONE, 0);
        if (use_colors) {
            G3_Color(corner_colors[1]);
        }
        G3_TexCoord(tex_s, (texel_height << 12) * repeat_v + tex_t);
        G3_VtxYZ(0, 0);
        if (use_colors) {
            G3_Color(corner_colors[2]);
        }
        G3_TexCoord((texel_width << 12) * repeat_u + tex_s, (texel_height << 12) * repeat_v + tex_t);
        G3_VtxXZ(FX32_ONE, 0);
        if (use_colors) {
            G3_Color(corner_colors[3]);
        }
        G3_TexCoord((texel_width << 12) * repeat_u + tex_s, tex_t);
        G3_VtxYZ(FX32_ONE, 0);
        G3_End();
    }
    G3_PopMtx(1);
}
