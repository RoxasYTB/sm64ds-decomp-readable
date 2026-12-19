#include "base_types.h"
#include "game/game_common.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/gx/gx_2d.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/core/transition_state.h"
#include "menu/gfx3d/menu_model.h"
#include "engine/model/model_base.h"
#include "nitro/hw/io_registers.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/matrix_stack.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu_sound_ids.h"
#include "menu/core/menu_file_ids.h"
#include "engine/model/model_simple.h"
#include "menu/core/menu_file_cache.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/core/menu_sounds.h"
#include "menu/core/menu_screen_fade.h"
#include "menu/core/menu_transitions.h"

#define SCREEN_FADE_FROM_WHITE        1
#define SCREEN_FADE_FROM_BLACK        2
#define SCREEN_FADE_FROM_BLACK_NO_OBJ 3
#define SCREEN_FADE_FROM_BLACK_SLOW   4
#define SCREEN_FADE_CLEAR             5
#define SCREEN_FADE_BLACK             6
#define SCREEN_FADE_BLACK_NO_OBJ      7
#define SCREEN_FADE_DIM               8
#define SCREEN_FADE_CROSSFADE         9
#define SCREEN_FADE_MODEL             0x01
#define SCREEN_FADE_FORWARD           0x02
#define SCREEN_FADE_MAIN_ONLY         0x04
#define SCREEN_FADE_SUB_ONLY          0x08
#define SCREEN_FADE_CLEAR_FIRST       0x10

#define SCREEN_FADE_STEP_LONG      60
#define SCREEN_FADE_STEP_SHORT     0x100
#define SCREEN_FADE_STEP_CROSSFADE 0x190
#define SCREEN_FADE_STEP_INSTANT   FX32_CONST(1.0)
#define SCREEN_FADE_DIM_BRIGHTNESS -9
#define SCREEN_FADE_CROSSFADE_TARGETS (GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_OBJ)

#define SCREEN_FADE_MODEL_DISTANCE 0x1064
#define SCREEN_FADE_SIZE_GROWTH    0xd800
#define SCREEN_FADE_SIZE_BASE      0x12c000
#define SCREEN_FADE_COS_FACTOR     96

typedef struct Ov007Fade {
    Ov007Transition* transition;
    Ov007Model* model;
    int flags;
    void (*on_end)(void);

    int request;
} Ov007Fade;

typedef char Ov007FadeSizeMustBe0x14[sizeof(Ov007Fade) == 0x14 ? 1 : -1];

Ov007Fade* s_screen_fade;

void screen_fade_create(void)
{
    BMDFile* file;

    s_screen_fade = (Ov007Fade*)menu_mem_alloc(0, sizeof(Ov007Fade));
    s_screen_fade->transition = Ov007Transition::create();
    initialise_vram_globals();
    file = (BMDFile*)file_cache_get(FILE_CACHE_WIPE_STAR_BMD);
    s_screen_fade->model = model_create(file, 0);
    s_screen_fade->model->visible = 0;
    s_screen_fade->request = 0;
    s_screen_fade->flags = 0;
    s_screen_fade->on_end = 0;
}

void screen_fade_destroy(void)
{
    file_cache_release(FILE_CACHE_WIPE_STAR_BMD);

    if (s_screen_fade->transition != 0) {
        transition_destroy(s_screen_fade->transition);
        s_screen_fade->transition = 0;
    }

    if (s_screen_fade->model != 0) {
        model_destroy(s_screen_fade->model);
        s_screen_fade->model = 0;
    }

    if (s_screen_fade == 0)
        return;

    menu_mem_free(s_screen_fade);
    s_screen_fade = 0;
}

void Ov007Camera::place_screen_fade_model()
{
    Ov007Model* model = s_screen_fade->model;
    Vector3 vec;
    Matrix4x3 mat;

    model_init(model);
    model->rot_x = FX_DivS32(0x5a0000, 360);
    model->visible = 0;

    vec.y = 0;
    vec.x = 0;
    vec.z = -SCREEN_FADE_MODEL_DISTANCE;
    MTX_Inverse43(&this->view_matrix, &mat);
    MTX_MultVec43(&vec, &mat, &model->pos);
}

void screen_fade_draw(Ov007Camera* cam)
{
    Ov007Model* model = s_screen_fade->model;
    if (model->visible == 0)
        return;
    int fovy_idx = cam->fovy >> 4;
    fx32 sinDist = FX_MUL(FX_SinIdx(fovy_idx), SCREEN_FADE_MODEL_DISTANCE);
    fx32 size = model->scale.x * SCREEN_FADE_SIZE_GROWTH + SCREEN_FADE_SIZE_BASE;
    fx32 scaled = FX_MUL(size, sinDist);
    int cosScaled = FX_CosIdx(fovy_idx) * SCREEN_FADE_COS_FACTOR;
    fx32 extent = FX_Div(scaled, cosScaled);
    model->scale.z = FX_Div(extent, FX32_CONST(5));
    model->scale.x = model->scale.z;
    model_update(model, &cam->view_matrix);
    model_render(model);
}

void request_screen_fade(int kind, int flags, void (*on_end)(void))
{
    s_screen_fade->request = kind;
    s_screen_fade->flags = flags;
    s_screen_fade->on_end = on_end;
}

void screen_fade_start(void)
{
    Ov007Fade* fade = s_screen_fade;
    Ov007Transition* tr = fade->transition;
    int flags = fade->flags;
    int kind = fade->request;
    int screens = TRANSITION_SCREEN_SUB;

    switch (kind) {
        default:
            break;
        case SCREEN_FADE_FROM_WHITE:
            tr->effect = TRANSITION_EFFECT_BRIGHTNESS;
            tr->end_action = TRANSITION_END_HOLD;
            tr->curve = TRANSITION_CURVE_LINEAR;
            tr->planes = TRANSITION_PLANES_ALL;
            tr->step = SCREEN_FADE_STEP_LONG;
            tr->fx.brightness.from = TRANSITION_BRIGHTNESS_FULL;
            tr->fx.brightness.to = 0;
            break;
        case SCREEN_FADE_FROM_BLACK:
            tr->effect = TRANSITION_EFFECT_BRIGHTNESS;
            tr->end_action = TRANSITION_END_HOLD;
            tr->curve = TRANSITION_CURVE_LINEAR;
            tr->planes = TRANSITION_PLANES_ALL;
            tr->step = SCREEN_FADE_STEP_LONG;
            tr->fx.brightness.from = -TRANSITION_BRIGHTNESS_FULL;
            tr->fx.brightness.to = 0;
            break;
        case SCREEN_FADE_FROM_BLACK_NO_OBJ:
            tr->effect = TRANSITION_EFFECT_BRIGHTNESS;
            tr->end_action = TRANSITION_END_STOP;
            tr->curve = TRANSITION_CURVE_LINEAR;
            tr->planes = TRANSITION_PLANES_NO_OBJ;
            tr->step = SCREEN_FADE_STEP_LONG;
            tr->fx.brightness.from = -TRANSITION_BRIGHTNESS_FULL;
            tr->fx.brightness.to = 0;
            break;
        case SCREEN_FADE_FROM_BLACK_SLOW:
            tr->effect = TRANSITION_EFFECT_BRIGHTNESS;
            tr->end_action = TRANSITION_END_STOP;
            tr->curve = TRANSITION_CURVE_LINEAR;
            tr->planes = TRANSITION_PLANES_ALL;
            tr->step = SCREEN_FADE_STEP_SHORT;
            tr->fx.brightness.from = -TRANSITION_BRIGHTNESS_FULL;
            tr->fx.brightness.to = 0;
            break;
        case SCREEN_FADE_CLEAR:
            tr->effect = TRANSITION_EFFECT_BRIGHTNESS;
            tr->end_action = TRANSITION_END_HOLD;
            tr->curve = TRANSITION_CURVE_LINEAR;
            tr->planes = TRANSITION_PLANES_ALL;
            tr->step = SCREEN_FADE_STEP_LONG;
            tr->fx.brightness.from = 0;
            tr->fx.brightness.to = 0;
            break;
        case SCREEN_FADE_BLACK:
            tr->effect = TRANSITION_EFFECT_BRIGHTNESS;
            tr->end_action = TRANSITION_END_HOLD;
            tr->curve = TRANSITION_CURVE_LINEAR;
            tr->planes = TRANSITION_PLANES_ALL;
            tr->step = SCREEN_FADE_STEP_INSTANT;
            tr->fx.brightness.from = -TRANSITION_BRIGHTNESS_FULL;
            tr->fx.brightness.to = -TRANSITION_BRIGHTNESS_FULL;
            break;
        case SCREEN_FADE_BLACK_NO_OBJ:
            tr->effect = TRANSITION_EFFECT_BRIGHTNESS;
            tr->end_action = TRANSITION_END_HOLD;
            tr->curve = TRANSITION_CURVE_LINEAR;
            tr->planes = TRANSITION_PLANES_NO_OBJ;
            tr->step = SCREEN_FADE_STEP_INSTANT;
            tr->fx.brightness.from = -TRANSITION_BRIGHTNESS_FULL;
            tr->fx.brightness.to = -TRANSITION_BRIGHTNESS_FULL;
            break;
        case SCREEN_FADE_DIM:
            tr->effect = TRANSITION_EFFECT_BRIGHTNESS;
            tr->end_action = TRANSITION_END_HOLD;
            tr->curve = TRANSITION_CURVE_LINEAR;
            tr->planes = TRANSITION_PLANES_NO_BG1;
            tr->step = SCREEN_FADE_STEP_SHORT;
            tr->fx.brightness.from = 0;
            tr->fx.brightness.to = SCREEN_FADE_DIM_BRIGHTNESS;
            break;
        case SCREEN_FADE_CROSSFADE:
            tr->effect = TRANSITION_EFFECT_CROSSFADE;
            tr->end_action = TRANSITION_END_HOLD;
            tr->curve = TRANSITION_CURVE_LINEAR;
            tr->step = SCREEN_FADE_STEP_CROSSFADE;
            tr->planes = 1;
            tr->fx.alpha.planes2 = SCREEN_FADE_CROSSFADE_TARGETS;
            tr->fx.alpha.eva_from = TRANSITION_ALPHA_FULL;
            tr->fx.alpha.eva_to = 0;
            tr->fx.alpha.evb_from = 0;
            tr->fx.alpha.evb_to = 0;
            break;
    }

    if (flags & SCREEN_FADE_MODEL) {
        int color;
        ModelComponents* parts = s_screen_fade->model->model;
        if (kind == SCREEN_FADE_FROM_WHITE) {
            color = GX_RGB(31, 31, 31);
        } else {
            color = 0;
        }
        color = color | (color << 16);
        parts->materials->diffuse_ambient = color;
        parts->materials->specular_emission = color;
        s_screen_fade->model->visible = 1;
        if (flags & SCREEN_FADE_FORWARD) {
            menu_sound_play(MENU_SOUND_TITLE_WIPE_IN);
        } else {
            menu_sound_play(MENU_SOUND_TITLE_WIPE_OUT);
        }
    } else {
        if (flags & SCREEN_FADE_MAIN_ONLY) {
            screens = TRANSITION_SCREEN_MAIN;
        } else if (!(flags & SCREEN_FADE_SUB_ONLY)) {
            screens |= TRANSITION_SCREEN_MAIN;
        }
        s_screen_fade->model->visible = 0;
    }

    if (flags & SCREEN_FADE_CLEAR_FIRST) {
        G2_SetBlendBrightness(TRANSITION_PLANES_ALL, 0);
    }

    if (flags & SCREEN_FADE_FORWARD) {
        tr->start_forward(screens);
    } else {
        tr->start_backward(screens);
    }

    s_screen_fade->transition->on_end = s_screen_fade->on_end;
}

void screen_fade_update(void)
{
    Ov007Fade* fade = s_screen_fade;
    Ov007Transition* tr = fade->transition;
    int flags = fade->flags;
    int started = 0;
    if (fade->request != 0) {
        screen_fade_start();
        s_screen_fade->request = 0;
        started = 1;
    }
    tr->Update();
    if ((flags & SCREEN_FADE_MODEL) == 0)
        return;
    int progress = tr->t;
    if (started == 0 && (flags & SCREEN_FADE_FORWARD) != 0) {
        G2_SetBlendBrightness(TRANSITION_PLANES_ALL, 0);
    }
    if (tr->reversed != 0)
        progress = FX32_CONST(1.0) - progress;
    s_screen_fade->model->scale.z = progress;
    s_screen_fade->model->scale.x = s_screen_fade->model->scale.z;
    if (tr->state != TRANSITION_HELD)
        return;
    s_screen_fade->model->visible = 0;
    {
        const Ov007Fade* cur = s_screen_fade;
        s_screen_fade->flags = cur->flags & ~SCREEN_FADE_MODEL;
    }
    if (tr->reversed == 0)
        return;
    G2_SetBlendBrightness(TRANSITION_PLANES_ALL, -TRANSITION_BRIGHTNESS_FULL);
}
