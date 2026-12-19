#include "menu/gfx2d/menu_sprite.h"
#include "game/game_common.h"
#include "nitro/gx/gx_3d_immediate_commands.h"

void MenuSprite::draw_self()
{
    Vector316 v;
    int shadow_alpha;
    v.x = v.y = v.z = 0;
    G3_PushMtx();
    load_transform();
    draw_quad(color, (alpha >> 12) & POLYGON_ALPHA_MASK, polygon_id, draw_flags, &v.x);
    if (draw_flags & SPRITE_DRAW_SHADOW) {
        shadow_alpha = (alpha >> 12) - shadow_alpha_drop;
        if (shadow_alpha < 0) {
            shadow_alpha = 0;
        }
        G3_Scale(shadow_scale_x, shadow_scale_y, FX32_ONE);
        draw_quad(0, shadow_alpha & POLYGON_ALPHA_MASK, shadow_polygon_id, 0, &shadow_offset.x);
    }
    G3_PopMtx(1);
}
