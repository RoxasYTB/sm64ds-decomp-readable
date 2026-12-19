#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/progress_fraction.h"
#include "menu/title/title_screen.h"

#define TITLE_GROW_RISE_FRAMES 10
#define TITLE_GROW_END_FRAME 30
#define TITLE_GROW_OVERSHOOT 0x7d0

void title_update_grow(void)
{
    int ticks = g_menu_work->states[STATES_STEP]->state_ticks;
    if (ticks == 0)
        title_start_model_anim(0, 0, -1);

    if (ticks == TITLE_GROW_RISE_FRAMES)
        g_menu_work->states[STATES_BUTTONS]->requested_state = BUTTONS_TITLE;

    if (ticks >= 0 && ticks <= TITLE_GROW_RISE_FRAMES) {
        int rise = progress_ratio(ticks, TITLE_GROW_RISE_FRAMES);
        int rise_squared = (fx32)(((fx64)rise * rise) >> FX32_SHIFT);
        g_menu_work->model_growth = FX_MUL(rise_squared, FX32_ONE + TITLE_GROW_OVERSHOOT);
    } else if (ticks <= TITLE_GROW_END_FRAME) {
        int fall = FX32_CONST(1.0) - range_ratio(ticks, TITLE_GROW_RISE_FRAMES, TITLE_GROW_END_FRAME);
        int fall_squared = (fx32)(((fx64)fall * fall) >> FX32_SHIFT);
        g_menu_work->model_growth = FX_MUL(fall_squared, TITLE_GROW_OVERSHOOT) + FX32_ONE;
    } else {
        g_menu_work->states[STATES_STEP]->requested_state = TITLE_IDLE;
    }

    if (g_menu_work->figure_index == 1)
        g_menu_work->model_growth = FX32_ONE;
}
