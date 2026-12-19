#include "menu/core/menu_pad.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu.h"

Ov007Pad *Ov007Pad::create(void) {
    Ov007Pad *pad = (Ov007Pad *)menu_mem_alloc(g_pad_heap_name, sizeof(Ov007Pad));
    pad->clear();
    return pad;
}

#pragma long_calls on
void pad_free(void *block) {
    menu_mem_free(block);
}
#pragma long_calls off

void Ov007Pad::clear() {
    int i;
    prev_keys = 0;
    keys = prev_keys;
    prev_dir_x = 0;
    dir_x = prev_dir_x;
    prev_dir_y = 0;
    dir_y = prev_dir_y;
    prev_shoulder = 0;
    shoulder = prev_shoulder;
    for (i = 0; i < PAD_NUM_BUTTONS; i++) {
        held_frames[i] = 0;
        released_frames[i] = 0;
    }
    input_lock = 0;
}
