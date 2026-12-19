#include "nitro/fx/fx_types.h"
#include "menu/doodle/spring.h"
#include "menu/doodle/doodle.h"

void link_spring_xy(MenuLink* link, int stiffness, int damping)
{
    int delta_x;
    int delta_y;
    int fx;
    int fy;

    delta_x = link->from->target->x - link->to->target->x - link->dir.x;
    delta_y = link->from->target->y - link->to->target->y - link->dir.y;
    fx = -FX_MUL(stiffness, delta_x);
    fy = -FX_MUL(stiffness, delta_y);
    link->from->force.x += fx - FX_MUL(damping, link->from->velocity.x);
    link->from->force.y += fy - FX_MUL(damping, link->from->velocity.y);
    link->to->force.x -= fx + FX_MUL(damping, link->to->velocity.x);
    link->to->force.y -= fy + FX_MUL(damping, link->to->velocity.y);
}
