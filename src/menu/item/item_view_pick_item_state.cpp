#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/gfx2d/menu_sprite.h"
#include "menu/core/menu_work.h"
#include "menu/item/item_state.h"
#include "menu/item/menu_item.h"

typedef char Ov007WorkTransitionModeMustBeAt0x20[(int)&((Ov007Work*)0)->transition_mode == 0x20 ? 1 : -1];

#define PICKER_TEX_S_OFFSET 40

inline Ov007Item* view_item(Ov007ItemView* view)
{
    return view->item;
}

int Ov007ItemView::pick_item_state()
{
    Ov007Work* work = g_menu_work;
    Ov007MenuState* buttons = g_menu_work->states[STATES_BUTTONS];
    int button_ticks = buttons->state_ticks;
    Ov007Item* item = view_item(this);
    int layout = buttons->current_state;
    Ov007ItemLayout* item_layout = item->layout;
    int entering = button_ticks == 0;
    Ov007MenuState* item_state = item->state;
    int kind = item_layout->kind;
    int id = item->id;
    int next_state = item_state->requested_state;
    switch (layout) {
        case BUTTONS_HIDDEN:
            if (entering) {
                next_state = ITEM_HIDDEN;
            }
            break;

        case BUTTONS_INITIAL:
            if (entering) {
                int previous = buttons->previous_state;
                if (previous == BUTTONS_SETTINGS) {
                    if (kind == ITEM_VIEW_KIND_TITLE) {
                        next_state = ITEM_SLIDE_IN;
                    } else if (kind == ITEM_VIEW_KIND_SETTINGS) {
                        next_state = ITEM_SLIDE_OUT;
                    } else if (kind == ITEM_VIEW_KIND_TITLE_FADE) {
                        next_state = ITEM_FADE_IN;
                    }
                } else if ((kind == ITEM_VIEW_KIND_TITLE) || (kind == ITEM_VIEW_KIND_TITLE_FADE)) {
                    next_state = ITEM_SHOWN;
                } else {
                    next_state = ITEM_HIDDEN;
                }
            }
            break;

        case BUTTONS_TITLE:
            if (entering) {
                if (kind == ITEM_VIEW_KIND_TITLE) {
                    next_state = ITEM_SLIDE_IN;
                } else if (kind == ITEM_VIEW_KIND_TITLE_FADE) {
                    item->fade = 0;
                    next_state = ITEM_FADE_IN;
                } else if (kind == ITEM_VIEW_KIND_SETTINGS) {
                    next_state = ITEM_SLIDE_OUT;
                }
            }
            break;

        case BUTTONS_TITLE_LEAVE:
            if (entering) {
                if ((kind == ITEM_VIEW_KIND_TITLE) || (kind == ITEM_VIEW_KIND_TITLE_FADE)) {
                    next_state = ITEM_SLIDE_OUT;
                }
            }
            break;

        case BUTTONS_PICKER_ENTRY:
            if (entering) {
                if (kind == ITEM_VIEW_KIND_PICKER) {
                    int mode = g_menu_work->transition_mode;
                    if (((mode == 1) && (id == BUTTON_PICKER_DRAW))
                        || ((mode == 0) && ((id == BUTTON_PICKER_SHOW) || (id == BUTTON_PICKER_5)))) {
                        next_state = ITEM_SLIDE_IN;
                    }
                    if (id == BUTTON_PICKER_EXIT) {
                        int next_figure = work->next_figure_index;
                        next_state = ITEM_SLIDE_IN;
                        if (next_figure == 1) {
                            sprite->tex_s = 0;
                        } else {
                            sprite->tex_s = PICKER_TEX_S_OFFSET;
                        }
                    }
                }
            }
            break;

        case BUTTONS_PICKER_DRAW:
            if (entering) {
                if (id == BUTTON_PICKER_SHOW) {
                    next_state = ITEM_SHOWN;
                } else if (id == BUTTON_PICKER_5) {
                    next_state = ITEM_SLIDE_IN;
                }
            }
            break;

        case BUTTONS_PICKER_SHOW:
            if (entering) {
                if (id == BUTTON_PICKER_DRAW) {
                    next_state = ITEM_SHOWN;
                } else if (id == BUTTON_PICKER_5) {
                    next_state = ITEM_SLIDE_OUT;
                }
            }
            break;

        case BUTTONS_PICKER_6:
            if (entering) {
                if (kind == ITEM_VIEW_KIND_PICKER) {
                    next_state = ITEM_SLIDE_OUT;
                }
            }
            break;

        case BUTTONS_SETTINGS:
            if (entering) {
                if (kind == ITEM_VIEW_KIND_TITLE) {
                    next_state = ITEM_SLIDE_OUT;
                } else if (kind == ITEM_VIEW_KIND_SETTINGS) {
                    next_state = ITEM_SLIDE_IN;
                }
            }
            break;

        case BUTTONS_FILE_ACTIONS:
            if (entering) {
                int previous_step = g_menu_work->states[STATES_STEP]->previous_state;
                if (previous_step < 0) {
                    if (kind == ITEM_VIEW_KIND_FILE_ACTION) {
                        next_state = ITEM_SHOWN;
                    } else {
                        next_state = ITEM_HIDDEN;
                    }
                } else if (kind == ITEM_VIEW_KIND_FILE_ACTION) {
                    next_state = (id != BUTTON_FILE_MENU) ? (ITEM_FADE_IN) : (ITEM_SLIDE_IN);
                } else if (kind == ITEM_VIEW_KIND_FILE_PAGE) {
                    next_state = ITEM_SLIDE_OUT;
                }
            }
            break;

        case BUTTONS_FILE_SLOTS:
            if (entering) {
                if (((u32)(id - BUTTON_FILE_A)) <= BUTTON_FILE_C - BUTTON_FILE_A) {
                    next_state = ITEM_FADE_OUT;
                } else if (id == BUTTON_FILE_MENU) {
                    next_state = ITEM_SLIDE_OUT;
                }
            } else if (button_ticks == 1) {
                if (kind == ITEM_VIEW_KIND_FILE_PAGE) {
                    int previous_buttons = buttons->previous_state;
                    if (previous_buttons == BUTTONS_FILE_ACTIONS) {
                        next_state = ITEM_SLIDE_IN;
                    } else {
                        item->fade = 0;
                        next_state = ITEM_FADE_IN;
                    }
                }
            }
            break;

        case BUTTONS_RECORDS_PICK:

        case BUTTONS_COPY:

        case BUTTONS_ERASE:
            if (entering) {
                if (kind == ITEM_VIEW_KIND_FILE_PAGE) {
                    next_state = ITEM_SLIDE_OUT;
                } else if (((u32)(id - BUTTON_FILE_A)) <= BUTTON_FILE_C - BUTTON_FILE_A) {
                    next_state = ITEM_FADE_IN;
                }
            }
            break;

        case BUTTONS_RECORDS:
            if (entering) {
                if (((u32)(id - BUTTON_FILE_A)) <= BUTTON_FILE_C - BUTTON_FILE_A) {
                    next_state = ITEM_FADE_OUT;
                }
            }
            break;
    }

    return next_state;
}
