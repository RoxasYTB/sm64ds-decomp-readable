#include "menu/doodle/spring.h"
#include "engine/math/calc.h"
#include "menu/doodle/doodle.h"

void link_connect(Ov007Link *link, Ov007Follower *from, Ov007Follower *to) {
    link->from = from;
    link->to = to;
    if (from->target == 0)
        return;
    if (to->target == 0)
        return;
    VEC_Subtract(link->from->target, link->to->target, &link->dir);
    link->length = VEC_Mag(&link->dir);
}
