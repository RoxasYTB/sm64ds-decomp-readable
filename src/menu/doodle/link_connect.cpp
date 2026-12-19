#include "menu/doodle/spring.h"
#include "engine/math/calc.h"
#include "menu/doodle/doodle.h"

void link_connect(MenuLink* spring_link, MenuFollower* src, MenuFollower* dst)
{
    spring_link->from = src;
    spring_link->to = dst;
    if (src->target == 0)
        return;
    if (dst->target == 0)
        return;
    VEC_Subtract(spring_link->from->target, spring_link->to->target, &spring_link->dir);
    spring_link->length = VEC_Mag(&spring_link->dir);
}
