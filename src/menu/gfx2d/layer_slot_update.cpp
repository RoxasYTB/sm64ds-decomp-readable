#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/transition_state.h"
#include "menu/gfx2d/bg_layer.h"
#include "menu/item/item_state.h"
#include "menu/gfx3d/menu_model.h"
#include "menu/gfx2d/layer_slot.h"
#include "menu/gfx3d/figure_model.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/progress_fraction.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu_input_lock.h"
#include "menu/core/menu.h"
#include "menu/core/menu_screen_fade.h"

#define LAYER_SLOT_FOLLOW_A        1
#define LAYER_SLOT_FOLLOW_B        6
#define LAYER_FOLLOWED_ITEM_VIEW   8
#define LAYER_SHAKE_LONG  1
#define LAYER_SHAKE_SHORT 2
#define LAYER_SHAKE_TURNS 10
#define LAYER_PRIORITY_OPENING     3
#define LAYER_PRIORITY_NORMAL      2
#define LAYER_SHAKE_LONG_FRAMES    80
#define LAYER_SHAKE_SHORT_FRAMES   8
#define LAYER_SHAKE_MIN_AMPLITUDE  0x50
#define LAYER_SHAKE_PIXELS         25

void MenuLayerSlot::refresh_frame()
{
    MenuMenuState* main_state;
    MenuMenuState* menu_state;
    int ticks;

    main_state = g_menu_work->states[STATES_SCREEN];
    menu_state = g_menu_work->states[STATES_STEP];

    if (layer->visible == 0) {
        return;
    }

    menu_state_update(state);

    ticks = state->state_ticks;

    switch (kind) {
        case LAYER_SLOT_FOLLOW_A:
        case LAYER_SLOT_FOLLOW_B: {
            MenuItem* item = g_menu_work->item_views[LAYER_FOLLOWED_ITEM_VIEW]->item;
            s16 item_state = item->state->current_state;
            if (item_state == ITEM_SLIDE_IN || item_state == ITEM_SLIDE_OUT) {
                layer->scroll(0, (item->pos_y >> 12) - item->layout->home_y, 0);
            }
            return;
        }
        case LAYER_SLOT_FILE_BACKDROP:
            if (main_state->current_state != SCREEN_FILE_SELECT) {
                return;
            }
            if (main_state->state_ticks == 0) {
                bg_screen_fill(layer->screen, LAYER_FILL_ROWS, LAYER_FILL_TILE);
            }
            if (g_menu_work->palette_state->state_ticks != 0) {
                return;
            }
            request_screen_fade(SCREEN_FADE_CROSSFADE, 0, layer_slot_load_theme_palette);
            bg_screen_fill(layer->screen, LAYER_FILL_ROWS, LAYER_FILL_TILE + 1);
            layer->dirty = 1;
            input_lock_set(0);
            return;
        case LAYER_SLOT_TITLE_SHAKE:
            switch (state->current_state) {
                case 0: {
                    s16 title_step;
                    if (main_state->current_state != SCREEN_TITLE) {
                        return;
                    }
                    title_step = menu_state->current_state;
                    if (title_step == TITLE_OPENING && menu_state->state_ticks == 0) {
                        layer->priority = LAYER_PRIORITY_OPENING;
                    } else if (title_step == TITLE_SHORT_OPENING && menu_state->state_ticks == 0) {
                        layer->priority = LAYER_PRIORITY_NORMAL;
                        state->requested_state = LAYER_SHAKE_LONG;
                    }
                    if (g_menu_work->figure_index != 1) {
                        return;
                    }
                    if (g_menu_work->model->bone_anim->anim != 0) {
                        return;
                    }
                    {
                        u16 frame = g_menu_work->alt_figure->model->bone_anim->frame;
                        if (frame == 0x11d || frame == 0x12c || frame == 0x13d || frame == 0x163
                            || frame == 0x178 || frame == 0x18f) {
                            state->requested_state = LAYER_SHAKE_SHORT;
                        }
                    }
                    return;
                }
                case LAYER_SHAKE_LONG: {
                    int progress = progress_ratio(ticks, LAYER_SHAKE_LONG_FRAMES);
                    u16 angle = FX_DivS32(
                            FX_MUL(progress, DEGREES_PER_TURN * LAYER_SHAKE_TURNS) << 16, DEGREES_PER_TURN
                    );
                    int remaining = FX32_ONE - progress;
                    int amplitude = (fx32)(((fx64)remaining * remaining) >> FX32_SHIFT);
                    amplitude = (fx32)(((fx64)amplitude * amplitude) >> FX32_SHIFT);
                    if (amplitude < LAYER_SHAKE_MIN_AMPLITUDE) {
                        amplitude = 0;
                    }
                    layer->scroll_y = FX_MUL(amplitude, FX_SinIdx(angle >> 4) * LAYER_SHAKE_PIXELS);
                    if (progress >= FX32_ONE) {
                        state->requested_state = 0;
                    }
                    return;
                }
                case LAYER_SHAKE_SHORT: {
                    int progress = progress_ratio(ticks, LAYER_SHAKE_SHORT_FRAMES);
                    int remaining = FX32_ONE - progress;
                    int remaining_squared = (fx32)(((fx64)remaining * remaining) >> FX32_SHIFT);
                    u16 angle = (u32)(progress * (DEG(360) - 1)) >> FX32_SHIFT;
                    layer->scroll_y = -FX_MUL(remaining_squared / 2 + FX32_CONST(0.5), FX_SinIdx(angle >> 4));
                    if (progress >= FX32_ONE) {
                        state->requested_state = 0;
                    }
                    return;
                }
                default:
                    return;
            }
        default:
            return;
    }
}
