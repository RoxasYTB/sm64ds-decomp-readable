#include "base_types.h"
#include "menu/gfx2d/menu_sprite.h"
#include "menu/core/menu_memory.h"

MenuSprite* sprite_create(int count)
{
    MenuSprite* sprite = (MenuSprite*)menu_mem_alloc(0, sizeof(MenuSprite));
    int i;

    sprite->frame = 0;
    sprite->frameCount = count;
    sprite->frames = (void**)menu_mem_alloc(0, count << 2);
    for (i = 0; i < count; i++) {
        sprite->frames[i] = 0;
    }

    sprite->draw_flags = 0;
    sprite->repeat_v = 1;
    sprite->repeat_u = sprite->repeat_v;
    sprite->screen_y = 0;
    sprite->screen_x = sprite->screen_y;
    sprite->height = 0;
    sprite->width = sprite->height;

    {
        VecFx32 z3 = { 0, 0, 0 };
        sprite->pos = z3;

        sprite->world_height = 0;
        sprite->world_width = sprite->world_height;
        sprite->scale_y = FX32_CONST(1.0);
        sprite->scale_x = sprite->scale_y;
        sprite->rot_z = 0;
        sprite->rot_y = sprite->rot_z;
        sprite->rot_x = sprite->rot_y;

        {
            VecFx32 zero_offset = { 0, 0, 0 };
            sprite->pos_offset = zero_offset;
        }
    }

    sprite->corner_colors[3] = GX_RGB(31, 31, 31);
    sprite->corner_colors[2] = sprite->corner_colors[3];
    sprite->corner_colors[1] = sprite->corner_colors[2];
    sprite->corner_colors[0] = sprite->corner_colors[1];
    sprite->color = GX_RGB(31, 31, 31);
    sprite->polygon_id = SPRITE_DEFAULT_POLYGON_ID;
    sprite->alpha = FX32_CONST(31);
    sprite->tex_repeat = SPRITE_TEX_REPEAT_BOTH;
    sprite->tex_flip = 0;
    sprite->tex_color0 = 0;
    sprite->tex_t = 0;
    sprite->tex_s = sprite->tex_t;
    sprite->polygon_attr = 0;
    sprite->shadow_scale_y = FX32_CONST(1.0);
    sprite->shadow_scale_x = sprite->shadow_scale_y;
    sprite->shadow_alpha_drop = SPRITE_SHADOW_ALPHA_DROP;
    sprite->shadow_polygon_id = SPRITE_SHADOW_POLYGON_ID;

    {
        VecFx16 zero = { 0, 0, 0 };
        sprite->shadow_offset = zero;
    }
    sprite->tilemap = 0;
    return sprite;
}
