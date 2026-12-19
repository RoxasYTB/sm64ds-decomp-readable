#include "menu/gfx2d/bg_layer.h"
#include "nitro/mi/mi_memory_ops.h"
#include "menu/gfx2d/gfx2d.h"

void MenuBgLayer::scroll(int x, int y, u16 tile)
{
    int ty;
    char* dst;
    char* src;
    int sy;
    int scroll_h;
    int tx;
    int rx;
    int ry;
    int scroll_w;
    int sx;
    volatile u16 v;

    tx = x >> 3;
    ty = y >> 3;
    rx = x - (tx << 3);
    ry = y - (ty << 3);
    scroll_w = width;
    scroll_h = height;
    sx = 0;
    sy = 0;
    dst = (char*)screen;
    src = (char*)source;
    if (tx < 0) {
        scroll_w += tx;
        sx = -tx;
        tx = 0;
    } else if (tx > 0) {
        scroll_w -= tx;
    }
    if (ty < 0) {
        scroll_h += ty;
        sy = -ty;
        ty = 0;
    } else if (ty > 0) {
        scroll_h -= ty;
    }
    v = tile;
    MI_CpuFill16(dst, v, width * height * 2);
    fine_scroll_x = -rx << 12;
    fine_scroll_y = -ry << 12;
    if (scroll_w > 0 && scroll_h > 0) {
        for (rx = ty + scroll_h; ty < rx; ty++, sy++) {
            MI_CpuCopy16(src + sy * width * 2 + sx * 2, dst + ty * width * 2 + tx * 2, scroll_w * 2);
        }
    }
    dirty = 1;
}
