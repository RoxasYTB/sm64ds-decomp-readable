#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "menu/core/menu_state.h"
#include "menu/gfx2d/menu_sprite.h"
#include "menu/core/menu_work.h"
#include "menu/core/settings_screen.h"
#include "menu/item/item_state.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/progress_fraction.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/item/menu_item.h"
#include "menu/util/menu_math.h"

#define TITLE_WIGGLE_DEGREES_PER_FRAME 72
#define WIGGLE_TILT_FILE_SELECT 4
#define WIGGLE_TILT_OTHER 8
#define ITEM_DIM_COLOR 0x4210
#define ITEM_LIT_COLOR 0x7fff
#define ITEM_FULL_ALPHA (31 << FX32_SHIFT)

void Ov007ItemView::update_look()
{
    Ov007Item* item = this->item;
    int dims = 0;
    int fades = 0;
    int slides = 0;

    if (item->layout->kind == 0) {
        if (item->wiggle_timer > 0) {
            int timer = item->wiggle_timer;
            int elapsed = item->wiggle_frames - timer;
            int progress;
            progress = progress_ratio(elapsed, item->wiggle_frames);
            {
                int degrees = (progress * (item->wiggle_frames * TITLE_WIGGLE_DEGREES_PER_FRAME)) >> 0xc;
                int angle = FX_DivS32(degrees << 0x10, DEGREES_PER_TURN);
                fx16 sine;
                int decay;
                u16 id;
                int wave;
                int amplitude;
                int tilt;

                sine = FX_SinIdx((u16)angle >> 4);
                decay = FX32_ONE - progress;
                id = item->id;
                wave = FX_MUL(sine, decay);
                amplitude = (id == BUTTON_FILE_SELECT) ? WIGGLE_TILT_FILE_SELECT : WIGGLE_TILT_OTHER;
                tilt = (wave * amplitude) >> 0xc;
                this->sprite->rot_z = FX_DivS32(tilt << 0x10, DEGREES_PER_TURN);
            }
        } else {
            this->sprite->rot_z = 0;
        }
    }

    {
        u16 kind = item->layout->kind;
        int level;

        switch (kind) {
            case ITEM_VIEW_KIND_TITLE:
            case ITEM_VIEW_KIND_PICKER:
            case ITEM_VIEW_KIND_TITLE_FADE:
                fades = 1;
                break;
            case ITEM_VIEW_KIND_FILE_PAGE: {
                s16 item_state = this->item->state->current_state;
                if (item_state == ITEM_SLIDE_IN || item_state == ITEM_SLIDE_OUT) {
                    slides = 1;
                } else {
                    fades = 1;
                }
                break;
            }
            case ITEM_VIEW_KIND_SLIDER:
                slides = 1;
                break;
            case ITEM_VIEW_KIND_SETTINGS: {
                u16 id = item->id;
                Ov007BootArgs* boot_args = g_menu_work->settings->boot_args;
                s16 item_state = item->state->current_state;

                if ((item_state == ITEM_PRESSED
                     && (id == BUTTON_SOUND_MODE
                         || (id == BUTTON_BACKLIGHT_ON && boot_args->backlight_on != 0)
                         || (id == BUTTON_BACKLIGHT_OFF && boot_args->backlight_on == 0)))
                    || (id == BUTTON_BACKLIGHT_ON && boot_args->backlight_on == 0)
                    || (id == BUTTON_BACKLIGHT_OFF && boot_args->backlight_on != 0)) {
                    Ov007Sprite* sprite = this->sprite;
                    sprite->tex_s = sprite->width;
                } else if (item_state != ITEM_PRESSED
                           && (id == BUTTON_SOUND_MODE
                               || (id == BUTTON_BACKLIGHT_ON && boot_args->backlight_on != 0)
                               || (id == BUTTON_BACKLIGHT_OFF && boot_args->backlight_on == 0))) {
                    this->sprite->tex_s = 0;
                }
                break;
            }
            case ITEM_VIEW_KIND_FILE_ACTION: {
                s16 item_state = this->item->state->current_state;
                if (item_state == ITEM_SLIDE_IN || item_state == ITEM_SLIDE_OUT) {
                    slides = 1;
                } else {
                    dims = 1;
                }
                break;
            }
            default:
                break;
        }

        level = (slides != 0) ? (FX32_ONE - item->slide_out) : item->fade;

        if (fades != 0 || slides != 0) {
            if (level >= FX32_ONE) {
                this->sprite->alpha = ITEM_FULL_ALPHA;
            } else if (level <= 0) {
                this->sprite->alpha = 0;
            } else {
                this->sprite->alpha = FX_MUL(level, ITEM_FULL_ALPHA);
            }
        }

        if (dims != 0) {
            if (level >= FX32_ONE) {
                this->sprite->color = ITEM_LIT_COLOR;
            } else if (level <= 0) {
                this->sprite->color = ITEM_DIM_COLOR;
            } else {
                this->sprite->color = color_blend(level, ITEM_DIM_COLOR, ITEM_LIT_COLOR);
            }
        }
    }

    if ((u32)(u16)(item->id + 0xfff2) <= MENU_NUM_FILES - 1u) {
        update_file_slot();
    }
    tween_update(slide_tween);
}
