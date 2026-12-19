#include "types.h"
#include "nitro/fx/fx.h"
#include "Ov007MenuState.h"
#include "Ov007Tween.h"
#include "Ov007Work.h"
#include "Ov007Camera.h"
#include "Ov007Model.h"
#include "Ov007Light.h"
#include "nitro/fx/fx_cp.h"
#include "math/ProgressRatio.h"

/* TITLE_ZOOM: leaving the title for the face screens. After a stylus tap
 * (transitionMode 1) the figure bounces back to full size over 12 frames and
 * the zoom ends with its tap animation; after B (transitionMode 0) the
 * animations hold and camera 0 glides onto the face (target and distance
 * along a smoothstep-squared curve) for 40 frames. Then the picker entry
 * screen starts; meanwhile light 1 fades out and the screen quads blend away.
 *
 * Codegen note: `paletteFadeFrame = ticks - 2; blendFrames = 40;` must be
 * assigned BEFORE the fx32 store block (the compiler sinks both defs to the
 * block exit, ahead of the predicated flag write); assigning them after the
 * block instead lands the movge first and rotates the block's coloring.
 */

extern int MenuSound_Play(int sound);
extern void Title_HoldAnims(void);
extern void Title_GetZoomTarget(void *target, void *distance);
extern void Menu_FadeToonPalette(short palette, int frames);
extern unsigned short Color_Blend(int ease, int from, int to);
extern void FigureScene_SetScreenBlend(int blend);

void Title_UpdateZoom(void) {
    Ov007Model *model = gMenuWork->model;
    int paletteFadeFrame;
    int ticks;
    int done = 0;
    int blendFrames;
    int mode;

    ticks = gMenuWork->states[STATES_STEP]->stateTicks;

    if (ticks == 0)
        gMenuWork->states[STATES_BUTTONS]->requestedState = BUTTONS_TITLE_LEAVE;

    if (ticks == 0 && gMenuWork->figureIndex == 0)
        MenuSound_Play(0x1c);
    else if (ticks == 0 && gMenuWork->figureIndex == 1)
        MenuSound_Play(0x1d);

    mode = gMenuWork->transitionMode;
    switch (mode) {
    case 1: {
        Ov007AnimPlayer *boneAnim = model->boneAnim;
        int progress, curve, bounce;
        Ov007AnimPlayer *tapAnim;

        blendFrames = 30;
        paletteFadeFrame = boneAnim->frame - (boneAnim->frameCount - 0x12);

        if (ticks < 12) {
            progress = ProgressRatio(ticks, 12);
            curve = progress << 2;

            if (curve <= 0x1000)
                bounce = FX_MUL(curve, 0x1000);
            else if (curve <= 0x3000)
                bounce = FX_MUL((curve - 0x1000), (-0x400)) + FX32_CONST(1.0);
            else
                bounce = (int)((((s64)1 - (curve - 0x3000)) * 0x800) >> 12) + 0x800;

            gMenuWork->modelGrowth = 0x1000 - (bounce >> 2);
        } else {
            gMenuWork->modelGrowth = 0x1000;
        }

        tapAnim = model->boneAnim;
        if (tapAnim->anim != -1) {
            if (tapAnim->frame == tapAnim->frameCount - 2) {
                if (tapAnim->state == 0)
                    tapAnim->state = 1;
                done = 1;
            }
        }
        break;
    }
    case 0: {
        Ov007Camera *camera = gMenuWork->cameras[0];
        int progress, ease, glideSquared, curve, glide;

        if (ticks == 0) {
            Ov007VecTween *targetTween;
            Ov007Tween *distanceTween;
            Title_HoldAnims();
            targetTween = camera->targetTween;
            targetTween->to = camera->target;
            targetTween = camera->targetTween;
            targetTween->from = targetTween->to;
            camera->distanceTween->to = camera->distance;
            distanceTween = camera->distanceTween;
            distanceTween->from = distanceTween->to;
            Title_GetZoomTarget(&camera->targetTween->to, &camera->distanceTween->to);
        }

        progress = ProgressRatio(ticks, 30);
        ease = (int)(((s64)progress * (0x2000 - progress)) >> 12);
        glide = (int)(((s64)ease * (0x2000 - ease)) >> 12);
        glideSquared = (int)(((s64)glide * glide) >> 12);
        if (glideSquared >= 0x800)
            curve = 0x1000 - ((glideSquared - 0x800) << 1);
        else
            curve = glideSquared << 1;

        paletteFadeFrame = ticks - 2;
        blendFrames = 40;
        {
            int eased = (unsigned int)glide;
            camera->target.x = (int)(((s64)(0x1000 - glide) * camera->targetTween->from.x +
                                 (s64)eased * camera->targetTween->to.x) >>
                                12);
            {
                Ov007VecTween *tween = camera->targetTween;
                curve = glide - (int)(((s64)curve * (0x2000 - curve)) >> 12);
                camera->target.y = (int)(((s64)(0x1000 - curve) * tween->from.y + (s64)curve * tween->to.y) >> 12);
            }
            progress = (int)(((s64)glide * (0x2000 - glide)) >> 12);
            camera->distance = (int)(((s64)(0x1000 - progress) * camera->distanceTween->from +
                                 (s64)progress * camera->distanceTween->to) >>
                                12);
        }
        if (ticks >= 40)
            done = 1;
        break;
    }
    }

    if (done != 0) {
        gMenuWork->pendingBgMode = 2;
        gMenuWork->states[STATES_SCREEN]->requestedState = SCREEN_PICKER_ENTRY;
    }

    if (ticks >= 2 && paletteFadeFrame >= 0) {
        int paletteTicks;
        int fadeProgress;
        Menu_FadeToonPalette(2, 15);
        paletteTicks = gMenuWork->paletteState->stateTicks;
        fadeProgress = ProgressRatio(paletteTicks, 15);
        gMenuWork->lights[1]->color = Color_Blend(fadeProgress, gMenuWork->lights[1]->color, 0);
    }

    {
        int blendProgress;
        blendProgress = ProgressRatio(ticks, blendFrames);
        FigureScene_SetScreenBlend(0x1000 - blendProgress);
    }
}
