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
#include "menu_sound_ids.h"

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

#define TITLE_ZOOM_BOUNCE_FRAMES            12 /* after a tap: the figure bounces back to full size */
#define TITLE_ZOOM_TAP_BLEND_FRAMES         30 /* the screen quads blend away over this many frames */
#define TITLE_ZOOM_PALETTE_LEAD_FRAMES      0x12 /* the palette fade starts this many frames before the bone animation ends */
#define TITLE_ZOOM_TAP_END_MARGIN           2 /* the zoom ends on the tap animation's second to last frame */
#define TITLE_ZOOM_GLIDE_EASE_FRAMES        30 /* camera 0's ease curve */
#define TITLE_ZOOM_GLIDE_FRAMES             40 /* the whole glide; also its blend length */
#define TITLE_ZOOM_PALETTE_FADE_START_TICK  2
#define TITLE_ZOOM_FADE_PALETTE             2 /* palette index Menu_FadeToonPalette fades */
#define TITLE_ZOOM_FADE_FRAMES              15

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
        MenuSound_Play(MENU_SOUND_FACE_MARIO);
    else if (ticks == 0 && gMenuWork->figureIndex == 1)
        MenuSound_Play(MENU_SOUND_FACE_YOSSY);

    mode = gMenuWork->transitionMode;
    switch (mode) {
    case 1: {
        Ov007AnimPlayer *boneAnim = model->boneAnim;
        int progress, curve, bounce;
        Ov007AnimPlayer *tapAnim;

        blendFrames = TITLE_ZOOM_TAP_BLEND_FRAMES;
        paletteFadeFrame = boneAnim->frame - (boneAnim->frameCount - TITLE_ZOOM_PALETTE_LEAD_FRAMES);

        if (ticks < TITLE_ZOOM_BOUNCE_FRAMES) {
            progress = ProgressRatio(ticks, TITLE_ZOOM_BOUNCE_FRAMES);
            curve = progress << 2;

            if (curve <= FX32_CONST(1.0))
                bounce = FX_MUL(curve, FX32_CONST(1.0));
            else if (curve <= FX32_CONST(3.0))
                bounce = FX_MUL((curve - FX32_CONST(1.0)), (-FX32_CONST(0.25))) + FX32_CONST(1.0);
            else
                bounce = (int)((((s64)1 - (curve - FX32_CONST(3.0))) * FX32_CONST(0.5)) >> 12) + FX32_CONST(0.5);

            gMenuWork->modelGrowth = FX32_CONST(1.0) - (bounce >> 2);
        } else {
            gMenuWork->modelGrowth = FX32_CONST(1.0);
        }

        tapAnim = model->boneAnim;
        if (tapAnim->anim != -1) {
            if (tapAnim->frame == tapAnim->frameCount - TITLE_ZOOM_TAP_END_MARGIN) {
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

        progress = ProgressRatio(ticks, TITLE_ZOOM_GLIDE_EASE_FRAMES);
        ease = (int)(((s64)progress * (FX32_CONST(2.0) - progress)) >> 12);
        glide = (int)(((s64)ease * (FX32_CONST(2.0) - ease)) >> 12);
        glideSquared = (int)(((s64)glide * glide) >> 12);
        if (glideSquared >= FX32_CONST(0.5))
            curve = FX32_CONST(1.0) - ((glideSquared - FX32_CONST(0.5)) << 1);
        else
            curve = glideSquared << 1;

        paletteFadeFrame = ticks - TITLE_ZOOM_PALETTE_FADE_START_TICK;
        blendFrames = TITLE_ZOOM_GLIDE_FRAMES;
        {
            int eased = (unsigned int)glide;
            camera->target.x = (int)(((s64)(FX32_CONST(1.0) - glide) * camera->targetTween->from.x +
                                 (s64)eased * camera->targetTween->to.x) >>
                                FX32_SHIFT);
            {
                Ov007VecTween *tween = camera->targetTween;
                curve = glide - (int)(((s64)curve * (FX32_CONST(2.0) - curve)) >> 12);
                camera->target.y = (int)(((s64)(FX32_CONST(1.0) - curve) * tween->from.y + (s64)curve * tween->to.y) >> 12);
            }
            progress = (int)(((s64)glide * (FX32_CONST(2.0) - glide)) >> 12);
            camera->distance = (int)(((s64)(FX32_CONST(1.0) - progress) * camera->distanceTween->from +
                                 (s64)progress * camera->distanceTween->to) >>
                                FX32_SHIFT);
        }
        if (ticks >= TITLE_ZOOM_GLIDE_FRAMES)
            done = 1;
        break;
    }
    }

    if (done != 0) {
        gMenuWork->pendingBgMode = 2; /* the picker's background mode */
        gMenuWork->states[STATES_SCREEN]->requestedState = SCREEN_PICKER_ENTRY;
    }

    if (ticks >= TITLE_ZOOM_PALETTE_FADE_START_TICK && paletteFadeFrame >= 0) {
        int paletteTicks;
        int fadeProgress;
        Menu_FadeToonPalette(TITLE_ZOOM_FADE_PALETTE, TITLE_ZOOM_FADE_FRAMES);
        paletteTicks = gMenuWork->paletteState->stateTicks;
        fadeProgress = ProgressRatio(paletteTicks, TITLE_ZOOM_FADE_FRAMES);
        gMenuWork->lights[1]->color = Color_Blend(fadeProgress, gMenuWork->lights[1]->color, 0);
    }

    {
        int blendProgress;
        blendProgress = ProgressRatio(ticks, blendFrames);
        FigureScene_SetScreenBlend(FX32_CONST(1.0) - blendProgress);
    }
}
