#include "menu/core/menu_display.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu.h"

void Ov007Display::alloc_bg_layers(int n) {
    bg_layer_count = n;
    bg_layers = (Ov007BgLayer **)menu_mem_alloc_clear(0, n * sizeof(Ov007BgLayer *));
}
