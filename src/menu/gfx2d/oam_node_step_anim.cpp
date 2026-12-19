#include "menu/gfx2d/oam_node.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007OamNode::step_anim(Ov007CellAnim *anim) {
    int loop;
    int step;
    short m;
    int dur;

    if (mode == 0)
        return;
    if (paused != 0)
        return;

    step = 1;
    loop = (mode == 1);
    paused = 0;
    changed = 0;
    if (rev == 1) {
        m = -1;
        step = step * m;
    }

    tick += step;

    dur = anim->durations[frame];
    if (tick >= dur) {
        tick = 0;
        frame += 1;
        if (frame < anim->frameCount)
            return;
        frame = loop ? 0 : anim->frameCount - 1;
        changed = 1;
    } else if (tick < 0) {
        tick = dur - 1;
        frame -= 1;
        if (frame >= 0)
            return;
        frame = loop ? anim->frameCount - 1 : 0;
        changed = 1;
    }
}
