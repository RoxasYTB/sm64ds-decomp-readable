#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/gfx2d/palette_buffer.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/progress_fraction.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu.h"

void menu_fade_toon_palette(short palette, int frames)
{
    int ticks;

    g_menu_work->palette_state->requested_state = palette;
    menu_state_update(g_menu_work->palette_state);

    ticks = g_menu_work->palette_state->state_ticks;
    if (ticks == 0) {
        g_menu_work->palette_bufs[2]->source = g_toon_palettes + (palette << 6);
        g_menu_work->palette_bufs[2]->reload();
        if (frames == 0) {
            ticks = frames + 1;
            g_menu_work->palette_bufs[0]->reload();
        } else {
            g_menu_work->palette_bufs[1]->reload();
        }
    }

    if (ticks >= 0 && ticks <= frames) {
        int ratio;
        ratio = progress_ratio(ticks, frames);
        palette_buf_blend(
                ratio,
                g_menu_work->palette_bufs[1],
                g_menu_work->palette_bufs[2],
                g_menu_work->palette_bufs[0]
        );
        g_menu_work->palette_state->state_work = 1;
    } else {
        if (g_menu_work->palette_state->state_work != 0)
            g_menu_work->palette_state->state_work = 0;
    }
}
