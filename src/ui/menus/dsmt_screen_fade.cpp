#include "types.h"
#include "common.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "nitro/gx/g2.h"
#include "Ov007Camera.h"
#include "Ov007Transition.h"
#include "Ov007Model.h"
#include "dExtModel_c.h"
#include "nitro/hw/registers.h"
#include "nitro/fx/fx_cp.h"
#include "math/MtxStack.h"
#include "Ov007MenuMem.h"
#include "menu_sound_ids.h"
#include "file_cache_ids.h"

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
    Ov007Transition *transition;
    Ov007Model *model;
    int flags;
    void (*onEnd)(void);

    int request;
} Ov007Fade;

typedef char Ov007Fade_size_must_be_0x14[sizeof(Ov007Fade) == 0x14 ? 1 : -1];

Ov007Fade *sScreenFade;

extern "C" void InitialiseVramGlobals(void);
extern "C" void FileCache_Release(int size);
extern "C" void *FileCache_Get(int idx);
extern void Model_Render(Ov007Model *c);
extern void Model_Update(Ov007Model *a, void *b);
extern "C" void Model_Init(Ov007Model *thiz);
extern void Model_Destroy(Ov007Model *p);
extern "C" Ov007Model *Model_Create(void *file, int flags);
extern "C" int MenuSound_Play(int a);
extern "C" void Transition_Update(Ov007Transition *tr);
extern "C" void Transition_StartBackward(Ov007Transition *tr, int v);
extern "C" void Transition_StartForward(Ov007Transition *tr, int v);
extern "C" void Transition_Destroy(void *p);
extern "C" Ov007Transition *Transition_Create(void);

void ScreenFade_Create(void) {
    void *file;

    sScreenFade = (Ov007Fade *)MenuMem_Alloc(0, sizeof(Ov007Fade));
    sScreenFade->transition = Transition_Create();
    InitialiseVramGlobals();
    file = FileCache_Get(FILE_CACHE_WIPE_STAR_BMD);
    sScreenFade->model = Model_Create(file, 0);
    sScreenFade->model->visible = 0;
    sScreenFade->request = 0;
    sScreenFade->flags = 0;
    sScreenFade->onEnd = 0;
}

void ScreenFade_Destroy(void) {
    FileCache_Release(FILE_CACHE_WIPE_STAR_BMD);

    if (sScreenFade->transition != 0) {
        Transition_Destroy(sScreenFade->transition);
        sScreenFade->transition = 0;
    }

    if (sScreenFade->model != 0) {
        Model_Destroy(sScreenFade->model);
        sScreenFade->model = 0;
    }

    if (sScreenFade == 0)
        return;

    MenuMem_Free(sScreenFade);
    sScreenFade = 0;
}

void Ov007Camera::PlaceScreenFadeModel() {
    Ov007Model *model = sScreenFade->model;
    Vector3 vec;
    Matrix4x3 mat;

    Model_Init(model);
    model->rotX = FX_DivS32(0x5a0000, 360);
    model->visible = 0;

    vec.y = 0;
    vec.x = 0;
    vec.z = -SCREEN_FADE_MODEL_DISTANCE;
    MTX_Inverse43(&this->viewMatrix, &mat);
    MTX_MultVec43(&vec, &mat, &model->pos);
}

void ScreenFade_Draw(Ov007Camera *cam) {
    Ov007Model *model = sScreenFade->model;
    if (model->visible == 0)
        return;
    int fovyIdx = cam->fovy >> 4;
    fx32 sinDist = FX_MUL(FX_SinIdx(fovyIdx), SCREEN_FADE_MODEL_DISTANCE);
    fx32 size = model->scale.x * SCREEN_FADE_SIZE_GROWTH + SCREEN_FADE_SIZE_BASE;
    fx32 scaled = FX_MUL(size, sinDist);
    int cosScaled = FX_CosIdx(fovyIdx) * SCREEN_FADE_COS_FACTOR;
    fx32 extent = FX_Div(scaled, cosScaled);
    model->scale.z = FX_Div(extent, FX32_CONST(5));
    model->scale.x = model->scale.z;
    Model_Update(model, &cam->viewMatrix);
    Model_Render(model);
}

extern "C" void RequestScreenFade(int kind, int flags, void (*onEnd)(void)) {
    sScreenFade->request = kind;
    sScreenFade->flags = flags;
    sScreenFade->onEnd = onEnd;
}

void ScreenFade_Start(void) {
    Ov007Fade *fade = sScreenFade;
    Ov007Transition *tr = fade->transition;
    int flags = fade->flags;
    int kind = fade->request;
    int screens = TRANSITION_SCREEN_SUB;

    switch (kind) {
    default:
        break;
    case SCREEN_FADE_FROM_WHITE:
        tr->effect = TRANSITION_EFFECT_BRIGHTNESS;
        tr->endAction = TRANSITION_END_HOLD;
        tr->curve = TRANSITION_CURVE_LINEAR;
        tr->planes = TRANSITION_PLANES_ALL;
        tr->step = SCREEN_FADE_STEP_LONG;
        tr->fx.brightness.from = TRANSITION_BRIGHTNESS_FULL;
        tr->fx.brightness.to = 0;
        break;
    case SCREEN_FADE_FROM_BLACK:
        tr->effect = TRANSITION_EFFECT_BRIGHTNESS;
        tr->endAction = TRANSITION_END_HOLD;
        tr->curve = TRANSITION_CURVE_LINEAR;
        tr->planes = TRANSITION_PLANES_ALL;
        tr->step = SCREEN_FADE_STEP_LONG;
        tr->fx.brightness.from = -TRANSITION_BRIGHTNESS_FULL;
        tr->fx.brightness.to = 0;
        break;
    case SCREEN_FADE_FROM_BLACK_NO_OBJ:
        tr->effect = TRANSITION_EFFECT_BRIGHTNESS;
        tr->endAction = TRANSITION_END_STOP;
        tr->curve = TRANSITION_CURVE_LINEAR;
        tr->planes = TRANSITION_PLANES_NO_OBJ;
        tr->step = SCREEN_FADE_STEP_LONG;
        tr->fx.brightness.from = -TRANSITION_BRIGHTNESS_FULL;
        tr->fx.brightness.to = 0;
        break;
    case SCREEN_FADE_FROM_BLACK_SLOW:
        tr->effect = TRANSITION_EFFECT_BRIGHTNESS;
        tr->endAction = TRANSITION_END_STOP;
        tr->curve = TRANSITION_CURVE_LINEAR;
        tr->planes = TRANSITION_PLANES_ALL;
        tr->step = SCREEN_FADE_STEP_SHORT;
        tr->fx.brightness.from = -TRANSITION_BRIGHTNESS_FULL;
        tr->fx.brightness.to = 0;
        break;
    case SCREEN_FADE_CLEAR:
        tr->effect = TRANSITION_EFFECT_BRIGHTNESS;
        tr->endAction = TRANSITION_END_HOLD;
        tr->curve = TRANSITION_CURVE_LINEAR;
        tr->planes = TRANSITION_PLANES_ALL;
        tr->step = SCREEN_FADE_STEP_LONG;
        tr->fx.brightness.from = 0;
        tr->fx.brightness.to = 0;
        break;
    case SCREEN_FADE_BLACK:
        tr->effect = TRANSITION_EFFECT_BRIGHTNESS;
        tr->endAction = TRANSITION_END_HOLD;
        tr->curve = TRANSITION_CURVE_LINEAR;
        tr->planes = TRANSITION_PLANES_ALL;
        tr->step = SCREEN_FADE_STEP_INSTANT;
        tr->fx.brightness.from = -TRANSITION_BRIGHTNESS_FULL;
        tr->fx.brightness.to = -TRANSITION_BRIGHTNESS_FULL;
        break;
    case SCREEN_FADE_BLACK_NO_OBJ:
        tr->effect = TRANSITION_EFFECT_BRIGHTNESS;
        tr->endAction = TRANSITION_END_HOLD;
        tr->curve = TRANSITION_CURVE_LINEAR;
        tr->planes = TRANSITION_PLANES_NO_OBJ;
        tr->step = SCREEN_FADE_STEP_INSTANT;
        tr->fx.brightness.from = -TRANSITION_BRIGHTNESS_FULL;
        tr->fx.brightness.to = -TRANSITION_BRIGHTNESS_FULL;
        break;
    case SCREEN_FADE_DIM:
        tr->effect = TRANSITION_EFFECT_BRIGHTNESS;
        tr->endAction = TRANSITION_END_HOLD;
        tr->curve = TRANSITION_CURVE_LINEAR;
        tr->planes = TRANSITION_PLANES_NO_BG1;
        tr->step = SCREEN_FADE_STEP_SHORT;
        tr->fx.brightness.from = 0;
        tr->fx.brightness.to = SCREEN_FADE_DIM_BRIGHTNESS;
        break;
    case SCREEN_FADE_CROSSFADE:
        tr->effect = TRANSITION_EFFECT_CROSSFADE;
        tr->endAction = TRANSITION_END_HOLD;
        tr->curve = TRANSITION_CURVE_LINEAR;
        tr->step = SCREEN_FADE_STEP_CROSSFADE;
        tr->planes = 1;
        tr->fx.alpha.planes2 = SCREEN_FADE_CROSSFADE_TARGETS;
        tr->fx.alpha.evaFrom = TRANSITION_ALPHA_FULL;
        tr->fx.alpha.evaTo = 0;
        tr->fx.alpha.evbFrom = 0;
        tr->fx.alpha.evbTo = 0;
        break;
    }

    if (flags & SCREEN_FADE_MODEL) {
        int color;
        ModelComponents *parts = sScreenFade->model->model;
        if (kind == SCREEN_FADE_FROM_WHITE) {
            color = GX_RGB(31, 31, 31);
        } else {
            color = 0;
        }
        color = color | (color << 16);
        parts->materials->diffuseAmbient = color;
        parts->materials->specularEmission = color;
        sScreenFade->model->visible = 1;
        if (flags & SCREEN_FADE_FORWARD) {
            MenuSound_Play(MENU_SOUND_TITLE_WIPE_IN);
        } else {
            MenuSound_Play(MENU_SOUND_TITLE_WIPE_OUT);
        }
    } else {
        if (flags & SCREEN_FADE_MAIN_ONLY) {
            screens = TRANSITION_SCREEN_MAIN;
        } else if (!(flags & SCREEN_FADE_SUB_ONLY)) {
            screens |= TRANSITION_SCREEN_MAIN;
        }
        sScreenFade->model->visible = 0;
    }

    if (flags & SCREEN_FADE_CLEAR_FIRST) {
        G2_SetBlendBrightness(TRANSITION_PLANES_ALL, 0);
    }

    if (flags & SCREEN_FADE_FORWARD) {
        Transition_StartForward(tr, screens);
    } else {
        Transition_StartBackward(tr, screens);
    }

    sScreenFade->transition->onEnd = sScreenFade->onEnd;
}

void ScreenFade_Update(void) {
    Ov007Fade *fade = sScreenFade;
    Ov007Transition *tr = fade->transition;
    int flags = fade->flags;
    int started = 0;
    if (fade->request != 0) {
        ScreenFade_Start();
        sScreenFade->request = 0;
        started = 1;
    }
    Transition_Update(tr);
    if ((flags & SCREEN_FADE_MODEL) == 0)
        return;
    int progress = tr->t;
    if (started == 0 && (flags & SCREEN_FADE_FORWARD) != 0) {
        G2_SetBlendBrightness(TRANSITION_PLANES_ALL, 0);
    }
    if (tr->reversed != 0)
        progress = FX32_CONST(1.0) - progress;
    sScreenFade->model->scale.z = progress;
    sScreenFade->model->scale.x = sScreenFade->model->scale.z;
    if (tr->state != TRANSITION_HELD)
        return;
    sScreenFade->model->visible = 0;
    {
        const Ov007Fade *cur = sScreenFade;
        sScreenFade->flags = cur->flags & ~SCREEN_FADE_MODEL;
    }
    if (tr->reversed == 0)
        return;
    G2_SetBlendBrightness(TRANSITION_PLANES_ALL, -TRANSITION_BRIGHTNESS_FULL);
}
