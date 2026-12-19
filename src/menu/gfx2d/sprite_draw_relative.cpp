#include "menu/gfx2d/menu_sprite.h"
#include "nitro/fx/fx_vector.h"

void MenuSprite::draw_relative(MenuSprite* child, struct MenuCamera* camera)
{
    int saved_depth, saved_x, saved_y;

    child->scale_x = scale_x;
    child->scale_y = scale_y;
    child->color = color;
    child->alpha = alpha;

    saved_depth = child->depth;
    saved_x = child->screen_x;
    saved_y = child->screen_y;

    child->screen_x += screen_x;
    child->screen_y += screen_y;
    child->depth += depth;

    child->place_in_world(camera);
    VEC_Subtract(&child->pos, &pos, &child->pos);
    child->draw_self();

    child->screen_x = saved_x;
    child->screen_y = saved_y;
    child->depth = saved_depth;
}
