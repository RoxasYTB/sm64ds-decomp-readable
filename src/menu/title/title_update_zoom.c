#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "menu/core/menu_state.h"
#include "menu/util/tween.h"
#include "menu/core/menu_work.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/menu_light.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/progress_fraction.h"
#include "menu/core/menu_sound_ids.h"
#include "menu/core/figure_stage.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu.h"
#include "menu/core/menu_sounds.h"
#include "menu/title/title_screen.h"

#define TITLE_ZOOM_BOUNCE_FRAMES            12
#define TITLE_ZOOM_TAP_BLEND_FRAMES         30
#define TITLE_ZOOM_PALETTE_LEAD_FRAMES      0x12
#define TITLE_ZOOM_TAP_END_MARGIN           2
#define TITLE_ZOOM_GLIDE_EASE_FRAMES        30
#define TITLE_ZOOM_GLIDE_FRAMES             40
#define TITLE_ZOOM_PALETTE_FADE_START_TICK  2
#define TITLE_ZOOM_FADE_PALETTE             2
#define TITLE_ZOOM_FADE_FRAMES              15

void title_update_zoom(void)
{
    Ov007Model* model = g_menu_work->model;
    int palette_fade_frame;
    int ticks;
    int done = 0;
    int blend_frames;
    int mode;

    ticks = g_menu_work->states[STATES_STEP]->state_ticks;

    if (ticks == 0)
        g_menu_work->states[STATES_BUTTONS]->requested_state = BUTTONS_TITLE_LEAVE;

    if (ticks == 0 && g_menu_work->figure_index == 0)
        menu_sound_play(MENU_SOUND_FACE_MARIO);
    else if (ticks == 0 && g_menu_work->figure_index == 1)
        menu_sound_play(MENU_SOUND_FACE_YOSSY);

    mode = g_menu_work->transition_mode;
    switch (mode) {
        case 1: {
            Ov007AnimPlayer* bone_anim = model->bone_anim;
            int progress, curve, bounce;
            Ov007AnimPlayer* tap_anim;

            blend_frames = TITLE_ZOOM_TAP_BLEND_FRAMES;
            palette_fade_frame = bone_anim->frame - (bone_anim->frameCount - TITLE_ZOOM_PALETTE_LEAD_FRAMES);

            if (ticks < TITLE_ZOOM_BOUNCE_FRAMES) {
                progress = progress_ratio(ticks, TITLE_ZOOM_BOUNCE_FRAMES);
                curve = progress << 2;

                if (curve <= FX32_CONST(1.0))
                    bounce = FX_MUL(curve, FX32_CONST(1.0));
                else if (curve <= FX32_CONST(3.0))
                    bounce = FX_MUL((curve - FX32_CONST(1.0)), (-FX32_CONST(0.25))) + FX32_CONST(1.0);
                else
                    bounce = (int)((((s64)1 - (curve - FX32_CONST(3.0))) * FX32_CONST(0.5)) >> 12)
                            + FX32_CONST(0.5);

                g_menu_work->model_growth = FX32_CONST(1.0) - (bounce >> 2);
            } else {
                g_menu_work->model_growth = FX32_CONST(1.0);
            }

            tap_anim = model->bone_anim;
            if (tap_anim->anim != -1) {
                if (tap_anim->frame == tap_anim->frameCount - TITLE_ZOOM_TAP_END_MARGIN) {
                    if (tap_anim->state == 0)
                        tap_anim->state = 1;
                    done = 1;
                }
            }
            break;
        }
        case 0: {
            Ov007Camera* camera = g_menu_work->cameras[0];
            int progress, ease, glide_squared, curve, glide;

            if (ticks == 0) {
                Ov007VecTween* target_tween;
                Ov007Tween* distance_tween;
                title_hold_anims();
                target_tween = camera->target_tween;
                target_tween->to = camera->target;
                target_tween = camera->target_tween;
                target_tween->from = target_tween->to;
                camera->distance_tween->to = camera->distance;
                distance_tween = camera->distance_tween;
                distance_tween->from = distance_tween->to;
                title_get_zoom_target(&camera->target_tween->to, &camera->distance_tween->to);
            }

            progress = progress_ratio(ticks, TITLE_ZOOM_GLIDE_EASE_FRAMES);
            ease = (int)(((s64)progress * (FX32_CONST(2.0) - progress)) >> 12);
            glide = (int)(((s64)ease * (FX32_CONST(2.0) - ease)) >> 12);
            glide_squared = (int)(((s64)glide * glide) >> 12);
            if (glide_squared >= FX32_CONST(0.5))
                curve = FX32_CONST(1.0) - ((glide_squared - FX32_CONST(0.5)) << 1);
            else
                curve = glide_squared << 1;

            palette_fade_frame = ticks - TITLE_ZOOM_PALETTE_FADE_START_TICK;
            blend_frames = TITLE_ZOOM_GLIDE_FRAMES;
            {
                int eased = (unsigned int)glide;
                camera->target.x = (int)(((s64)(FX32_CONST(1.0) - glide) * camera->target_tween->from.x
                                          + (s64)eased * camera->target_tween->to.x)
                                         >> FX32_SHIFT);
                {
                    Ov007VecTween* tween = camera->target_tween;
                    curve = glide - (int)(((s64)curve * (FX32_CONST(2.0) - curve)) >> 12);
                    camera->target.y = (int)(((s64)(FX32_CONST(1.0) - curve) * tween->from.y
                                              + (s64)curve * tween->to.y)
                                             >> 12);
                }
                progress = (int)(((s64)glide * (FX32_CONST(2.0) - glide)) >> 12);
                camera->distance = (int)(((s64)(FX32_CONST(1.0) - progress) * camera->distance_tween->from
                                          + (s64)progress * camera->distance_tween->to)
                                         >> FX32_SHIFT);
            }
            if (ticks >= TITLE_ZOOM_GLIDE_FRAMES)
                done = 1;
            break;
        }
    }

    if (done != 0) {
        g_menu_work->pending_bg_mode = 2;
        g_menu_work->states[STATES_SCREEN]->requested_state = SCREEN_PICKER_ENTRY;
    }

    if (ticks >= TITLE_ZOOM_PALETTE_FADE_START_TICK && palette_fade_frame >= 0) {
        int palette_ticks;
        int fade_progress;
        menu_fade_toon_palette(TITLE_ZOOM_FADE_PALETTE, TITLE_ZOOM_FADE_FRAMES);
        palette_ticks = g_menu_work->palette_state->state_ticks;
        fade_progress = progress_ratio(palette_ticks, TITLE_ZOOM_FADE_FRAMES);
        g_menu_work->lights[1]->color = color_blend(fade_progress, g_menu_work->lights[1]->color, 0);
    }

    {
        int blend_progress;
        blend_progress = progress_ratio(ticks, blend_frames);
        figure_scene_set_screen_blend(FX32_CONST(1.0) - blend_progress);
    }
}
