#include "Ov007Spring.h"
#include "math/CalcLib.h"
#include "dsmt/picker.h"

void Link_Connect(Ov007Link *link, Ov007Follower *from, Ov007Follower *to) {
    link->from = from;
    link->to = to;
    if (from->target == 0)
        return;
    if (to->target == 0)
        return;
    VEC_Subtract(link->from->target, link->to->target, &link->dir);
    link->length = VEC_Mag(&link->dir);
}
