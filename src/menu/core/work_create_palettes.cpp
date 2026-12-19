#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/gfx2d/palette_buffer.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu.h"

void work_create_palettes(void) {
    int i;

    g_menu_work->model = 0;
    g_menu_work->figure = 0;
    g_menu_work->alt_figure = 0;
    g_menu_work->figure_index = g_menu_work->next_figure_index = 0;

    for (i = 0; i < MENU_NUM_FIGURES; i++) {
        g_menu_work->strokeStage[i] = 0;
    }

    g_menu_work->palette_state = (Ov007MenuState *)Ov007MenuState::create(0);

    for (i = 0; i < MENU_PALETTE_BUF_COUNT; i++) {
        g_menu_work->palette_bufs[i] = Ov007PaletteBuf::create(0);
    }

    g_menu_work->palette_bufs[0]->source = g_menu_work->palette_bufs[2]->colors;
    g_menu_work->palette_bufs[1]->source = g_menu_work->palette_bufs[0]->colors;
}
