#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "menu/core/menu_work.h"
#include "menu/gfx2d/menu_sprite.h"
#include "menu/core/menu_state.h"
#include "menu/util/tween.h"
#include "menu/doodle/stroke_path.h"
#include "menu/core/touch_state.h"
#include "menu/doodle/picker.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/item/item_state.h"
#include "menu/core/menu_pad.h"
#include "menu/doodle/doodle_stage_view.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/progress_fraction.h"
#include "engine/math/matrix_2d.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu_sound_ids.h"
#include "menu/core/menu_pad_ids.h"
#include "nitro/pad/pad_input.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/core/menu_input_lock.h"
#include "menu/util/menu_math.h"
#include "menu/core/menu.h"
#include "menu/core/menu_sounds.h"
#include "menu/doodle/doodle.h"
#include "menu/doodle/doodle_stage.h"

#define PICKER_ALPHA_MAX 31
#define PICKER_IDLE_FRAMES 240
#define PICKER_REPLAY_FRAMES 360
#define PICKER_DEFORM_RESET          0
#define PICKER_DEFORM_RESET_RECENTER 1
#define PICKER_DEFORM_JITTER_HALF    2
#define PICKER_DEFORM_JITTER         3
#define PICKER_SIN_IDX(ratio) ((u16)(((ratio) * 0xffff) >> 12) >> 4)

#define PICKER_MACHINE_MAIN       0
#define PICKER_MACHINE_DISPLAY    1
#define PICKER_MACHINE_SCALE_ANIM 2
#define PICKER_MACHINE_MOVE_ANIM  3

#define MAIN_INTRO        1
#define MAIN_DRAW         2
#define MAIN_DRAWN        3
#define MAIN_EDIT         4
#define MAIN_FADE_TO_EDIT 5

#define DISPLAY_REPLAY       0
#define DISPLAY_REPLAY_AGAIN 1
#define DISPLAY_FADE_IN      2
#define DISPLAY_DIM          3
#define DISPLAY_UNDIM        4
#define DISPLAY_SHOW         5
#define DISPLAY_UNDO         6
#define DISPLAY_REDO         7
#define DISPLAY_IDLE         8

#define PICKER_SPRINGS_DEFAULT      0
#define PICKER_SPRINGS_INTRO        1
#define PICKER_SPRINGS_WOBBLE       2
#define PICKER_SPRINGS_SNAPPED      3
#define PICKER_SPRINGS_SWELL        4
#define PICKER_SPRINGS_INTRO_SETTLE 5
#define PICKER_SPRINGS_INTRO_PULL   6
#define PICKER_SPRING_SET_SIZE      0x18

#define PICKER_JITTER_ADD        1
#define PICKER_JITTER_FROM_REST  2
#define PICKER_JITTER_SCALE_HALF 8
#define PICKER_JITTER_SCALE      6

#define EDIT_JITTER_PERIOD 5

#define STRETCH_RAMP_FRAMES  100
#define STRETCH_WIDEN_START  80
#define STRETCH_SHAKE_START  160
#define STRETCH_SHAKE_END    200
#define STRETCH_SHAKE_PERIOD 5
#define STRETCH_SHAKE_GAIN   10

#define TWIST_BATCH_PERIOD 5
#define TWIST_BATCHES      4
#define TWIST_RAMP_FRAMES  100
#define TWIST_FULL_FRAME   300

#define TWEEN_STOP_STEP FX32_CONST(0.0625)

#define SCALE_ANIM_RESET         0
#define SCALE_ANIM_JITTER        1
#define SCALE_ANIM_SWELL         2
#define SCALE_ANIM_WOBBLE        3
#define SCALE_ANIM_JITTER_BURSTS 4
#define SCALE_ANIM_NONE          5
#define SCALE_JITTER_STEP_FRAMES 6
#define SCALE_JITTER_PERCENT     10
#define SCALE_WOBBLE_DELAY       20
#define SCALE_WOBBLE_CYCLES      3
#define SCALE_WOBBLE_AMPLITUDE   0x258
#define SCALE_BURST_PERIOD       60
#define SCALE_BURST_FRAME        30
#define SCALE_BURST_PERCENT      30
#define SCALE_BURST_RANGE_SWING  0x7d0
#define SCALE_BURST_RANGE_MIN    0xc8

#define MOVE_ANIM_STILL       0
#define MOVE_ANIM_SWAY_X      1
#define MOVE_ANIM_SWAY_Y      2
#define MOVE_ANIM_CIRCLE      3
#define MOVE_ANIM_CIRCLE_BACK 4
#define MOVE_ANIM_HOME        5
#define MOVE_ANIM_SCATTER     6
#define MOVE_ANIM_PERIOD      60
#define MOVE_SWAY_TREMBLE_DIV   48
#define MOVE_SWAY_Y_TREMBLE_DIV 32
#define MOVE_SWAY_X_DIV       3
#define MOVE_SCATTER_SCALE    0x5dc

#define PICKER_INTRO_SLIDE_X   0
#define PICKER_INTRO_PULL      1
#define PICKER_INTRO_SWELL     2
#define PICKER_INTRO_SLIDE_Y   3
#define PICKER_INTRO_PULL_FAST 4
#define PICKER_NUM_INTRO_VARIANTS 5
#define PICKER_INTRO_FADE_FRAMES  30
#define PICKER_INTRO_SLIDE_FRAMES 40
#define PICKER_INTRO_PULL_FRAMES  120
#define PICKER_INTRO_LATE_FRAME   150
#define PICKER_INTRO_RAMP_START   200
#define PICKER_INTRO_RAMP_END     600
#define PICKER_INTRO_SNAPPED_FRAMES 30

#define PICKER_INTRO_FAST_FIRST_END    100
#define PICKER_INTRO_FAST_FIRST_GAIN   0x258
#define PICKER_INTRO_FAST_FIRST_EASE   0xa
#define PICKER_INTRO_FAST_SECOND_GAIN  0x320
#define PICKER_INTRO_FAST_SECOND_EASE  0x32
#define PICKER_INTRO_FAST_THIRD_END    300
#define PICKER_INTRO_FAST_THIRD_GAIN   0xa
#define PICKER_PULL_STRENGTH 0xc8
#define PICKER_PULL_REACH    0x12c

#define PICKER_INTRO_SWELL_FRAMES      80
#define PICKER_INTRO_SWELL_END         100
#define PICKER_INTRO_SHAKE_PERIOD      6
#define PICKER_INTRO_SHAKE_START       20
#define PICKER_INTRO_SHAKE_END         60
#define PICKER_INTRO_SHAKE_LAST        77
#define PICKER_INTRO_SHAKE_GAIN        0x3e8
#define PICKER_INTRO_SWELL_GAIN        0x4b0
#define PICKER_INTRO_SWELL_SOUND_FRAME 81

#define PICKER_APPEND_CLIPPED 1
#define PICKER_APPEND_FULL    2
#define PICKER_COMMIT_FULL    2

#define STROKE_MIN_MOVE_SQ        0x100
#define STROKE_DUPLICATE_DIST_SQ  4

#define PICKER_TOUCH_FLAGS_WORD 11
#define PICKER_TOUCH_FORCE_UP   1

#define GRAB_TAP_FRAMES        5
#define GRAB_BLEND_FULL_FRAMES 300
#define GRAB_BOUND_EVERY       3
#define GRAB_BOUND_SOUNDS      3

#define PICKER_MIN_REST_GROUPS 2
#define PICKER_LIMIT_PAST_END  2
#define STROKE_SEGMENT_POINTS  2

#define PICKER_POLY_TRACE    0x17
#define PICKER_POLY_BOARD    0x18
#define PICKER_POLY_BAR      0x19
#define PICKER_POLY_BAR_BACK 0x1a
#define PICKER_BAR_WIDTH     72
#define PICKER_BAR_HEIGHT    8
#define PICKER_TEXTURE_BOARD 3
#define PICKER_TEXTURE_TRACE 4
#define PICKER_BOARD_SIZE    256
#define PICKER_BOARD_REPEAT  8
#define PICKER_POINT_ITEM    5
#define PICKER_BRIGHTNESS_DARK   0xc0
#define PICKER_BRIGHTNESS_LIGHT  0x200
#define PICKER_BAR_ALPHA_STEP    0xc
#define PICKER_FADE_IN_FRAMES    40
#define PICKER_UNDO_FLASH_FRAMES 15
#define PICKER_POINT_BUDGET      500
#define PICKER_GROUP_BUDGET      200
#define PICKER_MAX_GROUPS        200
#define PICKER_MAX_POINTS        500
#define PICKER_PATH_CAPACITY     500

typedef struct Ov007PickerSprites {
    s32 slide_progress;

    MenuSprite* sprites[4];
} Ov007PickerSprites;

typedef struct Vec3Words {
    fx32 w[3];
} Vec3Words;

Ov007PickerSprites* s_picker_sprites;

int picker_scene_update_replay(int param)
{
    int replay_step;
    int limit_result;

    if (param == 0)
        replay_step = s_picker_scene->replay_frames;
    else
        replay_step = PICKER_REPLAY_FRAMES;

    replay_step = FX_DivS32(s_picker_scene->total_stroke_time << 0xc, replay_step);
    if (replay_step < FX32_ONE)
        replay_step = FX32_ONE;

    limit_result = s_picker_scene->picker->advance_draw_limit(s_picker_scene->strokeTime >> 0xc);
    if (limit_result == 1) {
        s_picker_scene->strokeTime = 0;
    } else if (limit_result == 0) {
        int* fp = (int*)(((int)&s_picker_scene->strokeTime));
        *fp += replay_step;
    }

    menu_sound_update_speed_loop(4, 4);

    switch (param) {
        case 0: {
            int* q = (int*)(((int)&s_picker_sprites->sprites[0]->alpha));
            int v = *q;
            if (v <= FX32_CONST(5)) {
                *q = v + 0x7d0;
                break;
            }
            if (v <= FX32_CONST(20)) {
                *q = v + 0x190;
                break;
            }
            if (v <= FX32_CONST(31)) {
                *q = v + 0xbb8;
                break;
            }
            *q = FX32_CONST(PICKER_ALPHA_MAX);
            return limit_result == PICKER_LIMIT_PAST_END;
        }
        case 1:
            return limit_result == PICKER_LIMIT_PAST_END;
    }
    return 0;
}

void picker_scene_set_deform(int mode, int percent, int range)
{
    MenuPicker* p;

    switch (mode) {
        case 0:
        case 1:
            if (mode == 1) {
                picker_get_center(s_picker_scene->picker, &s_picker_scene->picker->pos);
            }
            p = s_picker_scene->picker;
            picker_measure_all_rest_links(p, 0);
            picker_measure_all_links(p, 1);
            picker_scale_link_dirs(s_picker_scene->picker, FX32_CONST(1.0), FX32_CONST(1.0));
            s_picker_scene->picker->pos_offset.y = 0;
            s_picker_scene->picker->pos_offset.x = s_picker_scene->picker->pos_offset.y;
            break;

        case PICKER_DEFORM_JITTER_HALF:
            picker_jitter_links(
                    s_picker_scene->picker,
                    PICKER_JITTER_ADD,
                    percent,
                    range / 2,
                    range / 2,
                    PICKER_JITTER_SCALE_HALF
            );
            break;

        case PICKER_DEFORM_JITTER:
            picker_jitter_links(
                    s_picker_scene->picker,
                    PICKER_JITTER_FROM_REST,
                    percent,
                    range,
                    range,
                    PICKER_JITTER_SCALE
            );
            break;
    }
}

static inline int pressed(MenuPad* pad, u16 h, int first_mask, int second_mask)
{
    int ok, n3, n2, n5;
    n3 = 0;
    ok = 1;
    n2 = 0;
    n5 = ((h & first_mask) == 0) ? ok : n3;
    if (n5 != 0) {
        if (pad->prev_keys & first_mask) {
            n2 = 1;
        }
    }
    if (n2 != 0) {
        if ((h & second_mask) == 0) {
            n3 = 1;
        }
    }
    if (n3 == 0) {
        if ((h & second_mask) || !(pad->prev_keys & second_mask) || n5 == 0) {
            ok = 0;
        }
    }
    return ok;
}

void picker_scene_handle_edit_keys(void)
{
    int t1;
    MenuPicker* s;
    MenuPad* pad;
    Mat2x2 mat;
    u16 h;

    s = s_picker_scene->picker;
    pad = g_menu_work->pad;

    {
        u32 w = pad->held_frames[MENU_PAD_R];
        u32 v = pad->held_frames[MENU_PAD_L];
        if (v <= w) {
            v = w;
        }
        if (FX_ModS32(v, EDIT_JITTER_PERIOD) == 1) {
            picker_scene_set_deform(PICKER_DEFORM_JITTER_HALF, SCALE_JITTER_PERCENT, FX32_ONE);
            s_picker_scene->spring_set = PICKER_SPRINGS_DEFAULT;
        } else {
            h = pad->keys;
            if (pressed(pad, h, PAD_BUTTON_L, PAD_BUTTON_R)) {
                picker_scene_set_deform(PICKER_DEFORM_RESET_RECENTER, 0, 0);
                s_picker_scene->spring_set = PICKER_SPRINGS_SNAPPED;
                menu_sound_play(MENU_SOUND_FACE_SNAP);
            }
        }
    }

    {
        u32 lim = pad->held_frames[MENU_PAD_X];
        int t2 = pad->held_frames[1];
        int dir_entry;
        t1 = pad->held_frames[0];
        if ((u32)t1 <= lim) {
            t1 = lim;
        }
        lim = pad->held_frames[MENU_PAD_B];
        if ((u32)t2 <= lim) {
            t2 = lim;
        }
        dir_entry = (t1 > t2) ? 1 : -1;
        if (t1 <= t2) {
            t1 = t2;
        }
        if (t1 > 0) {
            int extra;
            int a;
            int b;
            a = FX32_ONE;
            extra = 0;
            b = a;
            int ratio, ease, v2, half, fpv;
            s_picker_scene->spring_set = PICKER_SPRINGS_DEFAULT;
            ratio = progress_ratio(t1, STRETCH_RAMP_FRAMES);
            ease = (int)(((s64)ratio * (FX32_CONST(2) - ratio)) >> 0xc);
            v2 = range_ratio(t1, STRETCH_WIDEN_START, STRETCH_SHAKE_END);
            half = ((int)(((s64)v2 * (FX32_CONST(2) - v2)) >> 0xc)) / 2;
            fpv = half + FX32_ONE;
            if (t1 >= STRETCH_SHAKE_START) {
                int m = FX_ModS32(t1 - STRETCH_SHAKE_START, STRETCH_SHAKE_PERIOD);
                int mc, v3, v3sq;
                s16 tbl;
                mc = progress_ratio(m, STRETCH_SHAKE_PERIOD);
                v3 = range_ratio(t1, STRETCH_SHAKE_START, STRETCH_SHAKE_END);
                v3sq = (int)(((s64)v3 * v3) >> 0xc);
                tbl = FX_SinIdx(PICKER_SIN_IDX(mc));
                extra = FX_MUL(v3sq, (tbl * STRETCH_SHAKE_GAIN));
            }
            if (dir_entry > 0) {
                a -= ease;
                b += extra + FX_MUL(ease, fpv);
            } else {
                a += extra + FX_MUL(ease, fpv);
                b -= ease;
            }
            picker_scale_link_dirs(s, a, b);
            menu_sound_keep_loop(MENU_SOUND_FACE_EXTEND_LV);
        } else {
            h = pad->keys;
            if (pressed(pad, h, PAD_KEY_UP, PAD_BUTTON_X) || pressed(pad, h, PAD_KEY_DOWN, PAD_BUTTON_B)) {
                picker_scene_set_deform(PICKER_DEFORM_RESET, 0, 0);
                s_picker_scene->spring_set = PICKER_SPRINGS_SNAPPED;
                menu_sound_play(MENU_SOUND_FACE_SNAP);
            }
        }
    }

    {
        int c2;
        int c1;
        int amp;
        int dir2;
        u32 lim2;
        lim2 = pad->held_frames[MENU_PAD_A];
        c1 = pad->held_frames[MENU_PAD_RIGHT];
        c2 = pad->held_frames[MENU_PAD_LEFT];
        if ((u32)c1 <= lim2) {
            c1 = lim2;
        }
        lim2 = pad->held_frames[MENU_PAD_Y];
        if ((u32)c2 <= lim2) {
            c2 = lim2;
        }
        dir2 = (c1 > c2) ? 1 : -1;
        c1 = (c1 > c2) ? c1 : c2;
        if (c1 > 0) {
            int md = FX_ModS32(c1, TWIST_BATCH_PERIOD);
            if (c1 < TWIST_RAMP_FRAMES) {
                int r;
                r = progress_ratio(c1, TWIST_RAMP_FRAMES);
                amp = r / 2;
            } else {
                int v, sq;
                v = range_ratio(c1, TWIST_RAMP_FRAMES, TWIST_FULL_FRAME);
                sq = (int)(((s64)v * v) >> 0xc);
                amp = sq / 2 + FX32_CONST(0.5);
                if (c1 >= TWIST_FULL_FRAME) {
                    int m2 = FX_ModS32(c1, TWIST_RAMP_FRAMES);
                    int mc2;
                    int t2v;
                    mc2 = progress_ratio(m2, TWIST_RAMP_FRAMES);
                    t2v = FX_SinIdx(PICKER_SIN_IDX(mc2));
                    if (t2v < 0) {
                        t2v = -t2v;
                    }
                    amp = FX_MUL((t2v / 4 + FX32_CONST(0.75)), amp);
                }
            }
            if (md == 0) {
                int idx = (u16)(((dir2 * amp) * DEG(75)) >> 12) >> 4;
                MTX_Rot22_(&mat, FX_SinIdx(idx), FX_CosIdx(idx));
                picker_transform_rest(s, &mat);
            } else {
                int n = FX_DivS32(s->group_count, TWIST_BATCHES) + 1;
                if (n == 1) {
                    n = s->group_count;
                }
                dir2 = (md - 1) * n;
                md = dir2 + n;
                if (md > s->group_count) {
                    md = s->group_count;
                }
                for (; dir2 < md; dir2++) {
                    picker_measure_rest_links(s_picker_scene->picker, dir2, 0);
                    picker_measure_group_links(s_picker_scene->picker, dir2, 1);
                }
            }
            menu_sound_update_tempo_loop(amp);
            s_picker_scene->spring_set = PICKER_SPRINGS_WOBBLE;
        } else {
            h = pad->keys;
            if (pressed(pad, h, PAD_KEY_RIGHT, PAD_BUTTON_A) || pressed(pad, h, PAD_KEY_LEFT, PAD_BUTTON_Y)) {
                picker_scene_set_deform(PICKER_DEFORM_RESET, 0, 0);
                s_picker_scene->spring_set = PICKER_SPRINGS_DEFAULT;
            }
        }
    }
}

void picker_scene_handle_drawing_keys(void)
{
    MenuPicker* picker = s_picker_scene->picker;
    MenuPad* pad = g_menu_work->pad;
    unsigned short held_keys = pad->keys;
    int r3 = 0;

    if ((held_keys & PAD_BUTTON_X) && !(pad->prev_keys & PAD_BUTTON_X)) {
        r3 = 1;
    }
    if (r3 != 0 || ((held_keys & PAD_KEY_UP) && !(pad->prev_keys & PAD_KEY_UP))) {
        int r1;
        int ip;
        MenuTween* r3p = s_picker_scene->tweens[0];
        r1 = r3p->to;
        switch (r1) {
            case 0:
                ip = FX32_CONST(0.5);
                break;
            case FX32_CONST(0.5):
                ip = FX32_ONE;
                break;
            case FX32_ONE:
                ip = -1;
                break;
            default:
                ip = 0;
                break;
        }
        if (ip != -1) {
            int t = s_picker_scene->tween_out[0];
            r3p->state = 1;
            r3p->mode = 1;
            r3p->t = 0;
            r3p->step = TWEEN_STOP_STEP;
            r3p->from = t;
            *r3p->out = r3p->from;
            r3p->to = ip;
            menu_sound_play(MENU_SOUND_FACE_LINE_HEAVY);
        }
    } else if (((held_keys & PAD_BUTTON_B) && !(pad->prev_keys & PAD_BUTTON_B))
               || ((held_keys & PAD_KEY_DOWN) && !(pad->prev_keys & PAD_KEY_DOWN))) {
        int r1;
        int ip;
        MenuTween* r3p = s_picker_scene->tweens[0];
        r1 = r3p->to;
        switch (r1) {
            case 0:
                ip = -1;
                break;
            case FX32_CONST(0.5):
                ip = 0;
                break;
            case FX32_ONE:
                ip = FX32_CONST(0.5);
                break;
            default:
                ip = 0;
                break;
        }
        if (ip != -1) {
            int t = s_picker_scene->tween_out[0];
            r3p->state = 1;
            r3p->mode = 1;
            r3p->t = 0;
            r3p->step = TWEEN_STOP_STEP;
            r3p->from = t;
            *r3p->out = r3p->from;
            r3p->to = ip;
            menu_sound_play(MENU_SOUND_FACE_LINE_FINE);
        }
    }

    {
        int next_pressed = 0;
        MenuPad* pad = g_menu_work->pad;
        unsigned short shoulder_keys = pad->keys;
        if ((shoulder_keys & PAD_BUTTON_R) && !(pad->prev_keys & PAD_BUTTON_R)) {
            next_pressed = 1;
        }
        if (next_pressed != 0 || ((shoulder_keys & PAD_BUTTON_L) && !(pad->prev_keys & PAD_BUTTON_L))) {
            if (s_picker_sprites->sprites[1]->alpha == FX32_CONST(31)) {
                s_picker_scene->states[PICKER_MACHINE_DISPLAY]->requested_state = DISPLAY_DIM;
                menu_sound_play(MENU_SOUND_FACE_TRANS_ON);
            } else {
                s_picker_scene->states[PICKER_MACHINE_DISPLAY]->requested_state = DISPLAY_UNDIM;
                menu_sound_play(MENU_SOUND_FACE_TRANS_OFF);
            }
        }
    }

    {
        MenuTouch* touch = g_menu_work->touch;
        if (touch->cur.touch != 0 || touch->released_frames < 1U)
            return;
    }

    if (input_lock_is_set(0) != 0)
        return;

    {
        MenuPickerScene* b = s_picker_scene;
        short st = b->states[PICKER_MACHINE_DISPLAY]->current_state;
        if (st == DISPLAY_UNDO || st == DISPLAY_REDO || b->awaiting_tap != 0)
            return;
    }

    {
        unsigned short keys = pad->keys;
        int undo = 0;
        if ((keys & PAD_BUTTON_Y) && !(pad->prev_keys & PAD_BUTTON_Y)) {
            undo = 1;
        }
        if (undo != 0 || ((keys & PAD_KEY_LEFT) && !(pad->prev_keys & PAD_KEY_LEFT))) {
            int n = picker->group_count;
            if (n <= 0)
                return;
            picker->total_points -= picker->groups[n - 1]->capacity;
            picker->group_count--;
            s_picker_scene->states[PICKER_MACHINE_DISPLAY]->requested_state = DISPLAY_UNDO;
            menu_sound_play(MENU_SOUND_FACE_UNDO);
            return;
        }
        if (!((keys & PAD_BUTTON_A) && !(pad->prev_keys & PAD_BUTTON_A))
            && !((keys & PAD_KEY_RIGHT) && !(pad->prev_keys & PAD_KEY_RIGHT)))
            return;
    }

    {
        MenuPickerScene* b = *(MenuPickerScene**)&s_picker_scene;
        int n = picker->group_count;
        if (n >= b->strokeCount)
            return;
        picker->total_points += picker->groups[n]->capacity;
        picker->group_count++;
        s_picker_scene->states[PICKER_MACHINE_DISPLAY]->requested_state = DISPLAY_REDO;
        menu_sound_play(MENU_SOUND_FACE_REDO);
    }
}

void picker_scene_update_scale_anim(void)
{
    MenuPickerScene* mgr;
    MenuMenuState* obj;
    MenuPicker* picker;
    int ticks;
    u16 period;
    int phase;
    int t;
    s16 sw;

    mgr = s_picker_scene;
    picker = mgr->picker;
    menu_state_update(mgr->states[PICKER_MACHINE_SCALE_ANIM]);

    obj = s_picker_scene->states[PICKER_MACHINE_SCALE_ANIM];
    ticks = obj->state_ticks;
    period = g_picker_scale_anim_periods[obj->current_state];
    t = FX_ModS32(ticks, period);
    phase = progress_ratio(t, period);

    mgr = s_picker_scene;
    obj = mgr->states[PICKER_MACHINE_SCALE_ANIM];
    sw = obj->current_state;

    switch (sw) {
        case SCALE_ANIM_RESET:
            if (ticks != 0) {
                return;
            }
            picker_scene_set_deform(PICKER_DEFORM_RESET_RECENTER, 0, 0);
            return;
        case SCALE_ANIM_JITTER:
            mgr->spring_set = PICKER_SPRINGS_DEFAULT;
            if (FX_ModS32(ticks, SCALE_JITTER_STEP_FRAMES) != 0) {
                return;
            }
            {
                int v;
                if (phase >= FX32_CONST(0.5)) {
                    v = FX32_ONE - ((phase - FX32_CONST(0.5)) * 2);
                } else {
                    v = phase * 2;
                }
                picker_scene_set_deform(
                        PICKER_DEFORM_JITTER,
                        SCALE_JITTER_PERCENT,
                        (int)(((long long)v * (FX32_CONST(2) - v)) >> 0xc)
                );
            }
            return;
        case SCALE_ANIM_SWELL: {
            int v;
            int amt;
            if (phase >= FX32_CONST(0.5)) {
                v = FX32_ONE - ((phase - FX32_CONST(0.5)) * 2);
            } else {
                v = phase * 2;
            }
            amt = (int)(((long long)v * (FX32_CONST(2) - v)) >> 0xc) + FX32_ONE;
            picker_scale_link_dirs(picker, amt, amt);
            obj = s_picker_scene->states[PICKER_MACHINE_SCALE_ANIM];
            if (ticks >= g_picker_scale_anim_periods[obj->current_state]) {
                obj->requested_state = 0;
            }
            if (phase <= FX32_CONST(0.5)) {
                s_picker_scene->spring_set = PICKER_SPRINGS_SWELL;
            } else {
                s_picker_scene->spring_set = PICKER_SPRINGS_DEFAULT;
            }
            return;
        }
        case SCALE_ANIM_WOBBLE: {
            int d;
            u16 p3;
            int m;
            int wobble;

            d = ticks - SCALE_WOBBLE_DELAY;
            if (d < 0) {
                return;
            }
            if (d > g_picker_scale_anim_periods[sw] * SCALE_WOBBLE_CYCLES) {
                return;
            }
            p3 = g_picker_scale_anim_periods[3];
            m = FX_ModS32(d, p3);
            wobble = progress_ratio(m, p3);
            {
                int idx = PICKER_SIN_IDX(wobble);
                short tblval;
                int amt;
                tblval = FX_SinIdx(idx);
                amt = FX_MUL(tblval, SCALE_WOBBLE_AMPLITUDE);
                picker_scale_link_dirs(picker, amt + FX32_ONE, FX32_ONE - amt);
            }
            s_picker_scene->spring_set = PICKER_SPRINGS_WOBBLE;
            return;
        }
        case SCALE_ANIM_JITTER_BURSTS: {
            int m = FX_ModS32(ticks, SCALE_BURST_PERIOD);
            s_picker_scene->spring_set = PICKER_SPRINGS_WOBBLE;
            if (m == 0) {
                picker_scene_set_deform(PICKER_DEFORM_RESET_RECENTER, 0, 0);
                return;
            }
            if (m != SCALE_BURST_FRAME) {
                return;
            }
            picker_scene_set_deform(
                    PICKER_DEFORM_JITTER,
                    SCALE_BURST_PERCENT,
                    FX_MUL(phase, SCALE_BURST_RANGE_SWING) + SCALE_BURST_RANGE_MIN
            );
            return;
        }
        case SCALE_ANIM_NONE:
        default:
            return;
    }
}

void picker_scene_update_move_anim(void)
{
    MenuPicker* a;
    s16 state;
    int dx;
    int dy;
    int s;
    MenuMenuState* menu;
    int counter;

    a = s_picker_scene->picker;
    menu = s_picker_scene->states[PICKER_MACHINE_MOVE_ANIM];
    dx = a->bounds_max.x - a->bounds_min.x;
    dy = a->bounds_max.y - a->bounds_min.y;
    menu_state_update(menu);
    menu = s_picker_scene->states[PICKER_MACHINE_MOVE_ANIM];
    state = menu->current_state;
    counter = menu->state_ticks;

    switch (state) {
        case MOVE_ANIM_STILL:
            if (counter == 0) {
                a->pos_offset.y = 0;
                a->pos_offset.x = a->pos_offset.y;
            }
            return;
        case MOVE_ANIM_SWAY_X:
        case MOVE_ANIM_SWAY_Y: {
            int v;
            int m = FX_ModS32(counter, MOVE_ANIM_PERIOD);
            v = progress_ratio(m, MOVE_ANIM_PERIOD);
            s = FX_SinIdx(PICKER_SIN_IDX(v));
            if (state == MOVE_ANIM_SWAY_Y) {
                a->pos_offset.x = -dx / MOVE_SWAY_TREMBLE_DIV
                        + math_random(dx / MOVE_SWAY_TREMBLE_DIV - -dx / MOVE_SWAY_TREMBLE_DIV);
                a->pos_offset.y = FX_MUL(s, (dy / 2 - dy / 8));
            } else if (state == MOVE_ANIM_SWAY_X) {
                a->pos_offset.x = FX_MUL(s, (dx / MOVE_SWAY_X_DIV));
                a->pos_offset.y = -dy / MOVE_SWAY_Y_TREMBLE_DIV
                        + math_random(dy / MOVE_SWAY_Y_TREMBLE_DIV - -dy / MOVE_SWAY_Y_TREMBLE_DIV);
            }
            return;
        }
        case MOVE_ANIM_CIRCLE:
        case MOVE_ANIM_CIRCLE_BACK: {
            int v;
            int idx;
            int m = FX_ModS32(counter, MOVE_ANIM_PERIOD);
            v = progress_ratio(m, MOVE_ANIM_PERIOD);
            if (s_picker_scene->states[PICKER_MACHINE_MOVE_ANIM]->current_state == MOVE_ANIM_CIRCLE_BACK)
                v = FX32_ONE - v;
            idx = PICKER_SIN_IDX(v);
            a->pos_offset.x = FX_MUL((dx / 4), FX_CosIdx(idx));
            a->pos_offset.y = FX_MUL((dy / 4), FX_SinIdx(idx));
            return;
        }
        case MOVE_ANIM_HOME:
            if (counter == 0) {
                *(Vec3Words*)&a->pos = *(Vec3Words*)&a->rest_pos;
                a->pos_offset.y = 0;
                a->pos_offset.x = a->pos_offset.y;
            }
            return;
        case MOVE_ANIM_SCATTER:
            if (counter == 0) {
                int t;
                t = -dx / 2 + math_random(dx / 2 - -dx / 2);
                a->pos.x = FX_MUL(t, MOVE_SCATTER_SCALE);
                t = -dy / 2 + math_random(dy / 2 - -dy / 2);
                a->pos.y = FX_MUL(t, MOVE_SCATTER_SCALE);
                a->pos_offset.y = 0;
                a->pos_offset.x = a->pos_offset.y;
            }
            return;
    }
}

void picker_scene_update_picker(void)
{
    picker_scene_update_scale_anim();
    picker_scene_update_move_anim();
    s_picker_scene->picker->spring_constants
            = (const int*)(g_picker_spring_sets + s_picker_scene->spring_set * PICKER_SPRING_SET_SIZE);
    picker_simulate(s_picker_scene->picker, 0);
}

int picker_scene_update_intro(int t)
{
    MenuPicker* s;
    int done = 0;
    int state;
    VecFx32 local;

    {
        MenuPickerScene* m = s_picker_scene;
        s = m->picker;
        m->spring_set = PICKER_SPRINGS_DEFAULT;
    }

    if (t == 0) {
        int* p = &s_picker_scene->intro_variant;
        *p += 1;
        if (s_picker_scene->intro_variant >= PICKER_NUM_INTRO_VARIANTS) {
            s_picker_scene->intro_variant = 0;
        }
    }

    if (s->group_count == 0 || s_picker_scene->total_points == 0) {
        int ratio;
        ratio = progress_ratio(t, PICKER_INTRO_FADE_FRAMES);
        s_picker_sprites->sprites[1]->alpha = ratio * PICKER_ALPHA_MAX;
        return ratio >= FX32_ONE;
    }

    state = s_picker_scene->intro_variant;
    switch (state) {
        case PICKER_INTRO_SLIDE_X:
        case PICKER_INTRO_SLIDE_Y: {
            int* min_bound = (state == PICKER_INTRO_SLIDE_X) ? &s->bounds_min.x : &s->bounds_min.y;
            int* max_bound = (state == PICKER_INTRO_SLIDE_X) ? &s->bounds_max.x : &s->bounds_max.y;
            int d, ratio, ease, v1, v2;
            v1 = *min_bound;
            v2 = *max_bound;
            d = v2 - v1;
            if (t <= 0) {
                ratio = 0;
            } else if (t >= PICKER_INTRO_SLIDE_FRAMES) {
                ratio = FX32_ONE;
            } else {
                ratio = FX_DivS32(t << 0xc, PICKER_INTRO_SLIDE_FRAMES);
            }
            ease = (int)(((s64)ratio * (FX32_CONST(2) - ratio)) >> 0xc);
            s_picker_scene->spring_set = PICKER_SPRINGS_INTRO;
            if (t == 0) {
                s_picker_sprites->sprites[1]->alpha = FX32_CONST(31);
                menu_sound_play(MENU_SOUND_CLEAN_CANVAS);
            }
            *max_bound = d / 2 - FX_MUL(ease, d);
            *min_bound = *max_bound - d * 2;
            picker_scene_update_picker();
            *min_bound = v1;
            *max_bound = v2;
            s_picker_sprites->slide_progress = ease;
            done = ratio >= FX32_ONE;
            break;
        }
        case PICKER_INTRO_PULL:
        case PICKER_INTRO_PULL_FAST: {
            int r8arg, v, ratio;
            ratio = progress_ratio(t, PICKER_INTRO_PULL_FRAMES);
            if (t == 0) {
                s_picker_sprites->slide_progress = FX32_ONE;
                g_picker_all_snapped_frames[0] = -1;
            }
            if (t >= PICKER_INTRO_LATE_FRAME) {
                s_picker_scene->spring_set = PICKER_SPRINGS_INTRO_PULL;
            } else {
                s_picker_scene->spring_set = PICKER_SPRINGS_DEFAULT;
            }
            {
                MenuCamera* o = g_menu_work->cameras[0];
                camera_unproject(o, FX32_CONST(232), FX32_CONST(168), -o->distance, &local);
            }
            picker_scene_update_picker();
            v = range_ratio(t, PICKER_INTRO_RAMP_START, PICKER_INTRO_RAMP_END);
            ratio += FX_MUL(v, FX32_CONST(30));
            r8arg = FX32_ONE;
            if (s_picker_scene->intro_variant == PICKER_INTRO_PULL_FAST) {
                if (t <= PICKER_INTRO_RAMP_START) {
                    if (t <= PICKER_INTRO_FAST_FIRST_END) {
                        ratio = FX_MUL(ratio, PICKER_INTRO_FAST_FIRST_GAIN);
                        r8arg = -PICKER_INTRO_FAST_FIRST_EASE;
                    } else {
                        ratio = FX_MUL(ratio, PICKER_INTRO_FAST_SECOND_GAIN);
                        r8arg = -PICKER_INTRO_FAST_SECOND_EASE;
                    }
                } else if (t <= PICKER_INTRO_FAST_THIRD_END) {
                    ratio = FX_MUL(ratio, PICKER_INTRO_FAST_THIRD_GAIN);
                }
            }
            {
                int ret = picker_pull_toward(
                        s,
                        &local,
                        (ratio * PICKER_PULL_STRENGTH) >> 0xc,
                        FX32_CONST(2),
                        ratio * PICKER_PULL_REACH,
                        r8arg
                );
                int dv = FX_DivS32(ret << 0xc, s_picker_scene->total_points);
                s_picker_sprites->sprites[1]->alpha = dv * PICKER_ALPHA_MAX;
                if (dv >= FX32_ONE) {
                    s16 c = g_picker_all_snapped_frames[0];
                    if (c < 0) {
                        g_picker_all_snapped_frames[0] = 0;
                        menu_sound_play(MENU_SOUND_FACE_SUCK_TRG);
                    } else {
                        g_picker_all_snapped_frames[0] = c + 1;
                        if (g_picker_all_snapped_frames[0] >= PICKER_INTRO_SNAPPED_FRAMES) {
                            done = 1;
                        }
                    }
                    menu_sound_update_modulation_loop(g_picker_all_snapped_frames[0], 1);
                } else {
                    menu_sound_update_modulation_loop(t, 0);
                }
            }
            break;
        }
        case PICKER_INTRO_SWELL: {
            int a = FX32_ONE;
            int b = FX32_ONE;
            if (t == 0) {
                s_picker_sprites->slide_progress = FX32_ONE;
            }
            if (t <= PICKER_INTRO_SWELL_FRAMES) {
                int ratio, m, mc, shake_ratio, ease1, ease2, term, sinval;
                int idx;
                short tblval;
                ratio = progress_ratio(t, PICKER_INTRO_SLIDE_FRAMES);
                ease1 = (int)(((s64)ratio * (FX32_CONST(2) - ratio)) >> 0xc);
                m = FX_ModS32(t, PICKER_INTRO_SHAKE_PERIOD);
                if (m <= 0) {
                    mc = 0;
                } else if (m >= PICKER_INTRO_SHAKE_PERIOD) {
                    mc = FX32_ONE;
                } else {
                    mc = FX_DivS32(m << 0xc, PICKER_INTRO_SHAKE_PERIOD);
                }
                shake_ratio = range_ratio(t, PICKER_INTRO_SHAKE_START, PICKER_INTRO_SHAKE_END);
                ease2 = (int)(((s64)shake_ratio * (FX32_CONST(2) - shake_ratio)) >> 0xc);
                idx = PICKER_SIN_IDX(mc);
                tblval = FX_SinIdx(idx);
                term = FX_MUL(ease2, PICKER_INTRO_SHAKE_GAIN);
                sinval = FX_MUL(tblval, term);
                if (t <= PICKER_INTRO_SHAKE_LAST) {
                    sinval += FX_MUL(ease1, PICKER_INTRO_SWELL_GAIN);
                    a += sinval;
                    b += sinval;
                } else {
                    a = FX32_CONST(2);
                    b = FX32_CONST(2);
                }
                s_picker_scene->spring_set = PICKER_SPRINGS_WOBBLE;
            } else {
                int v;
                v = range_ratio(t, PICKER_INTRO_SWELL_FRAMES, PICKER_INTRO_SWELL_END);
                a -= v;
                b -= v;
                if (t == PICKER_INTRO_SWELL_SOUND_FRAME) {
                    menu_sound_play(MENU_SOUND_FACE_SMALLDOWN);
                }
                s_picker_scene->spring_set = PICKER_SPRINGS_INTRO_SETTLE;
                s_picker_sprites->sprites[1]->alpha = v * PICKER_ALPHA_MAX;
                if (v >= FX32_ONE) {
                    done = 1;
                }
            }
            picker_scale_link_dirs(s, a, b);
            picker_scene_update_picker();
            break;
        }
    }
    return done;
}

void picker_scene_start_drawing(void)
{
    picker_reset_points(s_picker_scene->picker);
    s_picker_scene->awaiting_tap = 1;
    s_picker_scene->tween_out[1] = FX32_ONE;
    s_picker_scene->tweens[0]->to = FX32_CONST(0.5);
    s_picker_scene->tween_out[0] = s_picker_scene->tweens[0]->to;
    s_picker_scene->restart_count += 1;
    s_picker_scene->states[PICKER_MACHINE_DISPLAY]->requested_state = DISPLAY_SHOW;
}

int picker_scene_update_drawing(void)
{
    MenuPickerScene* mgr = s_picker_scene;
    int changed = 0;
    int append_result;
    MenuTouch* touch = g_menu_work->touch;

    if (mgr->awaiting_tap != 0 && touch->cur.touch != 0 && touch->prev.touch == 0
        && touch->released_frames >= 1 && input_lock_is_set(0) == 0) {
        s_picker_scene->awaiting_tap = 0;
        picker_clear(s_picker_scene->picker, 0);
        s_picker_scene->strokeCount = 0;
    }
    {
        MenuPickerScene* m = s_picker_scene;
        MenuStrokePath* o = m->picker->path;
        if (o->point_count == 0)
            m->strokeTime = 0;
        else
            m->strokeTime += FX32_ONE;
    }
    if (input_lock_is_set(0) == 0) {
        MenuPickerScene* r3 = s_picker_scene;
        int st = r3->states[PICKER_MACHINE_DISPLAY]->current_state;
        if (st != DISPLAY_UNDO && st != DISPLAY_REDO && r3->awaiting_tap == 0) {
            if (touch->cur.touch != 0) {
                unsigned int cnt;
                MenuStrokePath* o;
                int flag;
                int x;
                int y;
                o = ((MenuPickerScene*)r3)->picker->path;
                append_result = 0;
                flag = 0;
                cnt = o->point_count;
                x = touch->cur.x;
                y = touch->cur.y;
                if (cnt >= STROKE_SEGMENT_POINTS) {
                    int idx = cnt - STROKE_SEGMENT_POINTS;
                    int dy = o->y_coords[idx] >> 12;
                    int move_y = touch->delta_y;
                    int dx = (o->x_coords[idx] >> 12) - x;
                    int move_dist_sq = touch->delta_x * touch->delta_x + move_y * move_y;
                    int prev_dist_sq;
                    dy -= y;
                    prev_dist_sq = dx * dx + dy * dy;
                    if (move_dist_sq >= STROKE_MIN_MOVE_SQ && prev_dist_sq <= STROKE_DUPLICATE_DIST_SQ)
                        flag = 1;
                }
                if (flag == 0) {
                    append_result = picker_append_point(
                            ((MenuPickerScene*)r3)->picker, x, y, ((MenuPickerScene*)r3)->strokeTime >> 12
                    );
                    menu_sound_update_speed_loop(touch->delta_x, touch->delta_y);
                } else {
                    MenuTouch* obj = g_menu_work->touch;
                    ((u32*)obj)[PICKER_TOUCH_FLAGS_WORD] = obj->flags | PICKER_TOUCH_FORCE_UP;
                }
                if (append_result == PICKER_APPEND_FULL) {
                    picker_commit_stroke(s_picker_scene->picker);
                    s_picker_scene->strokeTime = 0;
                    changed = 1;
                } else if (append_result == PICKER_APPEND_CLIPPED) {
                    MenuTouch* obj = g_menu_work->touch;
                    obj->countdown = 0;
                }
            } else if (touch->cur.touch == 0) {
                MenuTouch* obj = g_menu_work->touch;
                if (obj->released_frames == 1) {
                    int res = picker_commit_stroke(((MenuPickerScene*)r3)->picker);
                    if (res != 0) {
                        MenuPickerScene* s;
                        if (res == PICKER_COMMIT_FULL)
                            changed = 1;
                        s = s_picker_scene;
                        s->strokeCount = s->picker->group_count;
                        s_picker_scene->strokeTime = 0;
                        obj = g_menu_work->touch;
                        ((u32*)obj)[PICKER_TOUCH_FLAGS_WORD] = obj->flags | PICKER_TOUCH_FORCE_UP;
                    }
                }
            }
        }
    }
    picker_scene_handle_drawing_keys();
    return changed;
}

int picker_scene_fade_to_edit(void)
{
    Ov007PickerSprites* base = s_picker_sprites;
    MenuSprite* p1 = base->sprites[0];
    MenuSprite* alpha_sprite = base->sprites[1];
    s32* addr4 = &alpha_sprite->alpha;
    s32* addr1 = &p1->alpha;

    if (*addr1 < FX32_CONST(31)) {
        MenuPickerScene* c = s_picker_scene;
        if (c->states[PICKER_MACHINE_DISPLAY]->current_state == DISPLAY_SHOW) {
            *addr1 = FX32_CONST(PICKER_ALPHA_MAX);
        }
    } else {
        *addr4 -= FX32_ONE;
        if (*addr4 <= 0) {
            *addr4 = 0;
        }
    }

    s_picker_scene->tween_out[1] = FX_DivS32(*addr4, PICKER_ALPHA_MAX);

    return *addr4 == 0;
}

void picker_scene_begin_edit(void)
{
    if (s_picker_scene->picker->path->point_count != 0) {
        picker_commit_stroke(s_picker_scene->picker);
    }
    picker_get_center(s_picker_scene->picker, &s_picker_scene->picker->pos);
    picker_rebuild_links(s_picker_scene->picker);
    s_picker_scene->picker->update_clamp_bounds();

    s_picker_scene->idle_frames = 0;
    s_picker_scene->states[PICKER_MACHINE_SCALE_ANIM]->requested_state = 0;
    s_picker_scene->states[PICKER_MACHINE_MOVE_ANIM]->requested_state = 0;
    s_picker_scene->idle_frames = PICKER_IDLE_FRAMES;
    s_picker_sprites->slide_progress = FX32_ONE;
}

void picker_scene_update_edit(void)
{
    MenuPicker* scene_picker = s_picker_scene->picker;
    MenuTouch* touch = g_menu_work->touch;
    VecFx32 v;

    picker_scene_handle_edit_keys();

    if (touch->cur.touch != 0 && touch->held_frames >= 1 && input_lock_is_set(0) == 0) {
        MenuCamera* camera;
        s_picker_scene->spring_set = PICKER_SPRINGS_DEFAULT;
        camera = g_menu_work->cameras[0];
        camera_unproject(camera, touch->cur.x << 12, touch->cur.y << 12, -camera->distance, &v);
        if (touch->held_frames == 1) {
            int s;
            picker_grab(scene_picker, &v, 0);
            s = MENU_SOUND_FACE_GRAB;
            if (FX_ModS32(s_picker_scene->restart_count, GRAB_BOUND_EVERY) == GRAB_BOUND_EVERY - 1) {
                switch (FX_ModS32(s_picker_scene->restart_count, GRAB_BOUND_EVERY * GRAB_BOUND_SOUNDS)) {
                    case GRAB_BOUND_EVERY - 1:
                        s = MENU_SOUND_STAR_BOUND_0;
                        break;
                    case GRAB_BOUND_EVERY * 2 - 1:
                        s = MENU_SOUND_STAR_BOUND_1;
                        break;
                    case GRAB_BOUND_EVERY* GRAB_BOUND_SOUNDS - 1:
                        s = MENU_SOUND_STAR_BOUND_2;
                        break;
                }
            }
            menu_sound_play(s);
        }
    } else if (touch->released_frames == 0) {
        u32 t = touch->held_frames;
        if (t <= GRAB_TAP_FRAMES) {
            picker_scene_set_deform(PICKER_DEFORM_RESET, 0, 0);
        } else if (s_picker_scene->picker->hit_group != -1) {
            int f;
            MenuPicker* picker;
            if ((int)t <= GRAB_TAP_FRAMES)
                f = 0;
            else if ((int)t >= GRAB_BLEND_FULL_FRAMES)
                f = FX32_ONE;
            else
                f = FX_DivS32((t - GRAB_TAP_FRAMES) << 12, GRAB_BLEND_FULL_FRAMES - GRAB_TAP_FRAMES);
            picker = s_picker_scene->picker;
            if (picker->group_count >= PICKER_MIN_REST_GROUPS)
                picker_measure_rest_links(picker, picker->hit_group, 2);
            picker_measure_blended_links(s_picker_scene->picker, s_picker_scene->picker->hit_group, f);
        }
        scene_picker->hit_index = -1;
        scene_picker->hit_group = scene_picker->hit_index;
        scene_picker->hit_offset.z = 0;
        scene_picker->hit_offset.y = scene_picker->hit_offset.z;
        scene_picker->hit_offset.x = scene_picker->hit_offset.y;
    }

    picker_move_grab(scene_picker, &v);

    if (touch->cur.touch != 0 || g_menu_work->pad->keys != 0) {
        s_picker_scene->idle_frames = 0;
    } else {
        s_picker_scene->idle_frames++;
    }
}

void picker_scene_create(int mode, int drawing_index)
{
    int center_y, size, sprite_mode, start_alpha;
    int i;
    MenuSprite* sprite;
    MenuSprite* item_sprite;
    MenuSprite* bar_sprite;

    if (s_picker_scene != 0)
        return;

    s_picker_scene = (MenuPickerScene*)menu_mem_alloc(0, sizeof(MenuPickerScene));
    s_picker_sprites = (Ov007PickerSprites*)menu_mem_alloc(0, sizeof(Ov007PickerSprites));

    s_picker_scene->picker = picker_create(
            PICKER_MAX_GROUPS,
            PICKER_MAX_POINTS,
            PICKER_PATH_CAPACITY,
            g_menu_work->cameras[0],
            &g_picker_params,
            (const int*)g_picker_spring_sets
    );

    s_picker_scene->states[PICKER_MACHINE_MAIN] = (MenuMenuState*)MenuMenuState::create(0);
    s_picker_scene->states[PICKER_MACHINE_DISPLAY] = (MenuMenuState*)MenuMenuState::create(-1);
    s_picker_scene->states[PICKER_MACHINE_SCALE_ANIM] = (MenuMenuState*)MenuMenuState::create(0);
    s_picker_scene->states[PICKER_MACHINE_MOVE_ANIM] = (MenuMenuState*)MenuMenuState::create(0);

    s_picker_scene->spring_set = PICKER_SPRINGS_DEFAULT;
    s_picker_scene->intro_variant = 0;
    s_picker_scene->idle_frames = 0;
    s_picker_scene->restart_count = 0;
    s_picker_scene->strokeCount = 0;
    s_picker_scene->replay_frames = 0;

    s_picker_scene->tweens[0] = tween_create(&s_picker_scene->tween_out[0]);
    s_picker_scene->tweens[1] = tween_create(&s_picker_scene->tween_out[1]);

    start_alpha = 0;
    center_y = FX32_CONST(96);
    size = PICKER_BOARD_SIZE;
    sprite_mode = 1;

    for (i = 0; i < 2; i++) {
        s_picker_sprites->sprites[i] = sprite_create(sprite_mode);
        sprite = s_picker_sprites->sprites[i];

        if (i == 0) {
            sprite->frames[0] = g_menu_work->textures[PICKER_TEXTURE_BOARD];
            sprite->depth = 0xfffcdf01;
            sprite->polygon_id = PICKER_POLY_BOARD;
        } else {
            sprite->frames[0] = g_menu_work->textures[PICKER_TEXTURE_TRACE];
            sprite->depth = -FX32_CONST(50);
            sprite->polygon_id = PICKER_POLY_TRACE;
        }

        sprite->repeat_v = PICKER_BOARD_REPEAT;
        sprite->repeat_u = sprite->repeat_v;
        sprite->screen_x = FX32_CONST(128);
        sprite->screen_y = center_y;
        sprite->width = (s16)size;
        sprite->height = (s16)size;
        sprite->alpha = start_alpha;

        sprite->size_for_camera(g_menu_work->cameras[1]);
        sprite->place_in_world(g_menu_work->cameras[1]);
    }

    s_picker_sprites->sprites[2] = sprite_create(1);
    bar_sprite = s_picker_sprites->sprites[2];
    bar_sprite->width = PICKER_BAR_WIDTH;
    bar_sprite->height = PICKER_BAR_HEIGHT;
    bar_sprite->corner_colors[3] = 0x7f8a;
    bar_sprite->corner_colors[0] = bar_sprite->corner_colors[3];
    bar_sprite->corner_colors[2] = 0x6e02;
    bar_sprite->corner_colors[1] = bar_sprite->corner_colors[2];
    bar_sprite->draw_flags = bar_sprite->draw_flags | SPRITE_DRAW_CORNER_COLORS;
    bar_sprite->polygon_id = PICKER_POLY_BAR;

    s_picker_sprites->sprites[3] = sprite_create(1);
    bar_sprite = s_picker_sprites->sprites[3];
    bar_sprite->width = PICKER_BAR_WIDTH;
    bar_sprite->height = PICKER_BAR_HEIGHT;
    bar_sprite->color = 0x294a;
    bar_sprite->alpha = FX32_CONST(5);
    bar_sprite->draw_flags = bar_sprite->draw_flags | SPRITE_DRAW_PLAIN;
    bar_sprite->polygon_id = PICKER_POLY_BAR_BACK;

    item_sprite = g_menu_work->item_views[PICKER_POINT_ITEM]->sprite;
    s_picker_sprites->sprites[2]->depth = item_sprite->depth - 0x10;
    s_picker_sprites->sprites[3]->depth = item_sprite->depth - 0xff;

    s_picker_sprites->sprites[2]->size_for_camera(g_menu_work->cameras[1]);
    s_picker_sprites->sprites[3]->size_for_camera(g_menu_work->cameras[1]);

    s_picker_scene->strokeTime = 0;
    s_picker_scene->tweens[0]->to = FX32_CONST(0.5);
    s_picker_scene->tween_out[0] = s_picker_scene->tweens[0]->to;

    if (mode != 0) {
        if (mode == 1) {
            s_picker_scene->awaiting_tap = 0;
            s_picker_scene->tween_out[1] = 0;
            s_picker_scene->states[PICKER_MACHINE_DISPLAY]->requested_state = 0;
        }
    } else {
        s_picker_scene->awaiting_tap = 1;
        s_picker_scene->tween_out[1] = FX32_ONE;
        s_picker_scene->states[PICKER_MACHINE_DISPLAY]->requested_state = DISPLAY_FADE_IN;
    }

    if (mode != 1)
        return;

    portrait_load_next_drawing(drawing_index);
}

void picker_scene_destroy(void)
{
    int i;

    if (s_picker_scene == 0)
        return;

    picker_destroy(s_picker_scene->picker);
    menu_state_free(s_picker_scene->states[PICKER_MACHINE_MAIN]);
    menu_state_free(s_picker_scene->states[PICKER_MACHINE_DISPLAY]);
    menu_state_free(s_picker_scene->states[PICKER_MACHINE_SCALE_ANIM]);
    menu_state_free(s_picker_scene->states[PICKER_MACHINE_MOVE_ANIM]);
    tween_free(s_picker_scene->tweens[0]);
    tween_free(s_picker_scene->tweens[1]);

    for (i = 0; i < 2; i++)
        s_picker_sprites->sprites[i]->destroy();

    s_picker_sprites->sprites[2]->destroy();
    s_picker_sprites->sprites[3]->destroy();
    menu_mem_free(s_picker_scene);
    s_picker_scene = 0;
    menu_mem_free(s_picker_sprites);
    s_picker_sprites = 0;
}

void picker_scene_update(void)
{
    MenuMenuState* p;
    short st;
    int ticks;

    menu_state_update(s_picker_scene->states[PICKER_MACHINE_MAIN]);
    p = s_picker_scene->states[PICKER_MACHINE_MAIN];
    st = p->current_state;
    ticks = p->state_ticks;
    switch (st) {
        case MAIN_INTRO:
            if (picker_scene_update_intro(ticks)) {
                s_picker_scene->states[PICKER_MACHINE_MAIN]->requested_state = MAIN_DRAW;
            }
            break;

        case MAIN_DRAW:
            if (ticks == 0) {
                picker_scene_start_drawing();
            }
            if (picker_scene_update_drawing()) {
                s_picker_scene->states[PICKER_MACHINE_MAIN]->requested_state = MAIN_DRAWN;
            }
            break;

        case MAIN_FADE_TO_EDIT:
            if (ticks == 0) {
                picker_scene_begin_edit();
                s_picker_scene->states[PICKER_MACHINE_DISPLAY]->requested_state = DISPLAY_UNDIM;
            } else if (picker_scene_fade_to_edit() != 0) {
                s_picker_scene->states[PICKER_MACHINE_MAIN]->requested_state = MAIN_EDIT;
                s_picker_scene->states[PICKER_MACHINE_DISPLAY]->requested_state = DISPLAY_IDLE;
            }

        case MAIN_EDIT:
            picker_scene_update_edit();
            picker_scene_update_picker();
            break;
    }
}

void picker_scene_update_display(void)
{
    int brightness;
    MenuPicker* picker;
    int color;
    int ticks;
    short st;
    int t;
    picker = s_picker_scene->picker;
    menu_state_update(s_picker_scene->states[PICKER_MACHINE_DISPLAY]);
    ticks = s_picker_scene->states[PICKER_MACHINE_DISPLAY]->state_ticks;
    tween_update(s_picker_scene->tweens[0]);
    tween_update(s_picker_scene->tweens[1]);
    s_picker_scene->total_points = picker_count_points(s_picker_scene->picker);
    color = color_blend(s_picker_scene->tween_out[1], 0, GX_RGB(8, 15, 22));
    t = s_picker_scene->tween_out[0];
    if (t >= FX32_ONE) {
        brightness = PICKER_BRIGHTNESS_LIGHT;
    } else if (t <= 0) {
        brightness = PICKER_BRIGHTNESS_DARK;
    } else {
        brightness = (int)(((long long)(FX32_ONE - t) * PICKER_BRIGHTNESS_DARK
                    + (long long)t * PICKER_BRIGHTNESS_LIGHT)
                   >> 12);
    }
    st = s_picker_scene->states[PICKER_MACHINE_DISPLAY]->current_state;
    switch (st) {
        case DISPLAY_REPLAY:
        case DISPLAY_REPLAY_AGAIN:
            if ((s_picker_scene->states[PICKER_MACHINE_DISPLAY]->state_ticks) == 0) {
                MenuPicker* a0 = s_picker_scene->picker;
                a0->limit_group = 0;
                a0->limit_index = 0;
                s_picker_scene->strokeTime = 0;
                s_picker_scene->total_stroke_time = picker_sum_progress(s_picker_scene->picker);
                s_picker_sprites->slide_progress = 0;
            }
            {
                int b = picker_scene_update_replay(
                        (int)(((s_picker_scene->states[PICKER_MACHINE_DISPLAY]->current_state)
                               == DISPLAY_REPLAY)
                                      ? ((char*)0)
                                      : ((char*)1))
                );
                picker_draw_to_limit(picker, brightness, color, PICKER_ALPHA_MAX);
                if (b == 0) {
                    return;
                }
            }
            s_picker_scene->awaiting_tap = 0;
            s_picker_scene->states[PICKER_MACHINE_DISPLAY]->requested_state = DISPLAY_IDLE;
            return;
        case DISPLAY_FADE_IN:
            if (ticks == 0) {
                s_picker_sprites->sprites[0]->alpha = 0;
                s_picker_sprites->sprites[1]->alpha = 0;
                s_picker_sprites->slide_progress = FX32_ONE;
            }
            {
                int q;
                q = progress_ratio(ticks, PICKER_FADE_IN_FRAMES);
                s_picker_sprites->sprites[1]->alpha = q * PICKER_BAR_ALPHA_STEP;
                if (q < FX32_ONE) {
                    return;
                }
            }
            s_picker_scene->states[PICKER_MACHINE_DISPLAY]->requested_state = DISPLAY_SHOW;
            return;
        case DISPLAY_DIM:
        case DISPLAY_UNDIM:
        case DISPLAY_SHOW: {
            int* p = &s_picker_sprites->sprites[1]->alpha;
            if (st == DISPLAY_UNDIM) {
                *p += FX32_ONE;
                if ((*p) >= FX32_CONST(31)) {
                    *p = FX32_CONST(PICKER_ALPHA_MAX);
                    s_picker_sprites->sprites[0]->alpha = FX32_CONST(31);
                    s_picker_scene->states[PICKER_MACHINE_DISPLAY]->requested_state = DISPLAY_SHOW;
                }
            } else if (st == DISPLAY_DIM) {
                if (ticks == 0) {
                    s_picker_sprites->sprites[0]->alpha = 0;
                }
                *p -= FX32_ONE;
                if ((*p) <= FX32_CONST(12)) {
                    *p = FX32_CONST(12);
                    s_picker_scene->states[PICKER_MACHINE_DISPLAY]->requested_state = DISPLAY_SHOW;
                }
            }
            if ((s_picker_scene->awaiting_tap) != 0) {
                return;
            }
            picker_draw_all(picker, brightness, color, PICKER_ALPHA_MAX, 1);
            return;
        }
        case DISPLAY_UNDO:
        case DISPLAY_REDO: {
            int r8v;
            int sb;
            int q;
            if (st == DISPLAY_UNDO) {
                r8v = picker->group_count;
            } else {
                r8v = (picker->group_count) - 1;
            }
            q = progress_ratio(ticks, PICKER_UNDO_FLASH_FRAMES);
            if ((s_picker_scene->states[PICKER_MACHINE_DISPLAY]->current_state) == DISPLAY_UNDO) {
                q = FX32_ONE - q;
            }
            sb = (q * PICKER_ALPHA_MAX) >> 0xc;
            if (sb <= 0) {
                sb = 1;
            }
            picker_draw_highlighted(
                    picker,
                    brightness,
                    color,
                    PICKER_ALPHA_MAX,
                    r8v,
                    color_blend(q, GX_RGB(31, 6, 6), color),
                    sb
            );
            if (ticks < PICKER_UNDO_FLASH_FRAMES) {
                return;
            }
            s_picker_scene->states[PICKER_MACHINE_DISPLAY]->requested_state = DISPLAY_SHOW;
            {
                MenuTouch* o = g_menu_work->touch;

                o->flags = ((const MenuTouch*)o)->flags | 1;
            }
            return;
        }
        case DISPLAY_IDLE:
            if ((s_picker_scene->awaiting_tap) != 0) {
                s_picker_scene->states[DISPLAY_REPLAY_AGAIN]->requested_state = DISPLAY_REPLAY_AGAIN;
                return;
            }
            picker_draw_all(picker, brightness, color, PICKER_ALPHA_MAX, 1);
            return;
    }
}

void picker_scene_draw_sprites(MenuCamera* camera)
{
    int v;
    int mode;
    int d;
    MenuSprite* b;
    int other;
    int scale;
    MenuSprite* p_c;
    MenuSprite* p_10;
    MenuItemView* p5;
    int f8;
    MenuPicker* inner;
    MenuItem* node;
    MenuMenuState* ps;
    int flag;
    int point_count;
    int sh;
    v = s_picker_sprites->slide_progress;
    if (v <= FX32_ONE) {
        s_picker_sprites->sprites[1]->screen_x = FX32_CONST(128);
        b = s_picker_sprites->sprites[1];
        b->screen_y = FX32_CONST(96);
        mode = s_picker_scene->intro_variant;
        switch (mode) {
            case PICKER_INTRO_SLIDE_X:
                b = s_picker_sprites->sprites[1];
                b->screen_x += (FX32_ONE - v) << 8;
                break;
            case PICKER_INTRO_SLIDE_Y:
                d = FX32_ONE - v;
                b = s_picker_sprites->sprites[1];
                b->screen_y += (-d) << 8;
                break;
        }
        s_picker_sprites->sprites[1]->place_in_world(g_menu_work->cameras[1]);
    }
    s_picker_sprites->sprites[0]->draw_self();
    s_picker_sprites->sprites[1]->draw_self();

    {
        MenuPickerScene* c;
        MenuWork* g;
        f8 = (int)s_picker_sprites;

        c = *((MenuPickerScene* volatile*)&s_picker_scene);
        g = *((MenuWork* volatile*)&g_menu_work);
        flag = c->awaiting_tap;
        p5 = g->item_views[PICKER_POINT_ITEM];
        inner = c->picker;
        node = p5->item;
        ps = node->state;
        p_c = ((Ov007PickerSprites*)f8)->sprites[2];
        p_10 = ((Ov007PickerSprites*)f8)->sprites[3];
        f8 = inner->group_count;
        sh = ps->current_state;
        point_count = inner->total_points;
        if (flag) {
            f8 = 0;
            point_count = f8;
        }
    }

    if (sh == 1) {
        return;
    }
    scale = FX_DivS32(point_count << 12, PICKER_POINT_BUDGET);
    other = FX_DivS32(f8 << 12, PICKER_GROUP_BUDGET);
    if (scale <= other) {
        scale = other;
    }
    p_c->screen_x = p5->item->pos_x + ((p_c->width * scale) / 2);
    p_c->screen_y = p5->item->pos_y;
    p_c->scale_x = FX32_CONST(1.0) - scale;
    p_10->screen_x = p5->item->pos_x;
    p_10->screen_y = p5->item->pos_y;
    p_c->place_in_world(camera);
    p_10->place_in_world(camera);
    p_c->draw_self();
    p_10->draw_self();
}

int picker_scene_is_idle(void)
{
    MenuPickerScene* p = s_picker_scene;
    return p->idle_frames >= PICKER_IDLE_FRAMES;
}

int picker_scene_is_awaiting_tap(void)
{
    return s_picker_scene->awaiting_tap;
}

MenuMenuState* picker_scene_get_main_state(void)
{
    return s_picker_scene->states[PICKER_MACHINE_MAIN];
}

MenuMenuState* picker_scene_get_display_state(void)
{
    return s_picker_scene->states[PICKER_MACHINE_DISPLAY];
}

MenuMenuState* picker_scene_get_scale_anim_state(void)
{
    return s_picker_scene->states[PICKER_MACHINE_SCALE_ANIM];
}

MenuMenuState* picker_scene_get_move_anim_state(void)
{
    return s_picker_scene->states[PICKER_MACHINE_MOVE_ANIM];
}

extern const u16 g_picker_scale_anim_periods[6] = {
    1, 160, 200, 60, 180, 1,
};
extern const MenuPickerParams g_picker_params = { FX32_ONE, 0x64, 0x4, 0x40, 0xffffffff, 0x0, 0x8, 0x333 };
extern const unsigned char g_picker_spring_sets[168] = {
    0xe8, 0x3, 0x0, 0x0, 0x2c, 0x1, 0x0, 0x0, 0x8,  0x0, 0x0, 0x0, 0x4,  0x0, 0x0, 0x0, 0xe8, 0x3, 0x0, 0x0,
    0x32, 0x0, 0x0, 0x0, 0x64, 0x0, 0x0, 0x0, 0xa,  0x0, 0x0, 0x0, 0x5,  0x0, 0x0, 0x0, 0x1,  0x0, 0x0, 0x0,
    0x64, 0x0, 0x0, 0x0, 0xa,  0x0, 0x0, 0x0, 0xe8, 0x3, 0x0, 0x0, 0x2c, 0x1, 0x0, 0x0, 0x64, 0x0, 0x0, 0x0,
    0x1,  0x0, 0x0, 0x0, 0xe8, 0x3, 0x0, 0x0, 0x2c, 0x1, 0x0, 0x0, 0xe8, 0x3, 0x0, 0x0, 0x2c, 0x1, 0x0, 0x0,
    0xe8, 0x3, 0x0, 0x0, 0xa,  0x0, 0x0, 0x0, 0xe8, 0x3, 0x0, 0x0, 0x2c, 0x1, 0x0, 0x0, 0x64, 0x0, 0x0, 0x0,
    0xa,  0x0, 0x0, 0x0, 0x64, 0x0, 0x0, 0x0, 0xa,  0x0, 0x0, 0x0, 0x64, 0x0, 0x0, 0x0, 0xa,  0x0, 0x0, 0x0,
    0x0,  0x0, 0x0, 0x0, 0x0,  0x0, 0x0, 0x0, 0x64, 0x0, 0x0, 0x0, 0xa,  0x0, 0x0, 0x0, 0x0,  0x0, 0x0, 0x0,
    0x0,  0x0, 0x0, 0x0, 0x0,  0x0, 0x0, 0x0, 0x0,  0x0, 0x0, 0x0, 0x0,  0x0, 0x0, 0x0, 0x0,  0x0, 0x0, 0x0,
    0x0,  0x0, 0x0, 0x0, 0x0,  0x0, 0x0, 0x0,
};
