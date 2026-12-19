//cpp
/* dsmt_picker_scene -- ov007 unit: 24 functions, .text only.
 *
 * The title menu's drawing-board scene. ov007 is the title and file-select
 * menu program that dScDSMT_c hosts; outside dScDSMT_c it has no ROM RTTI
 * or vtable, so no class name is claimed; the file is named after
 * its module.
 *
 * What the code does. PickerScene_Create builds the scene: the 0x4c-byte
 * scene record sPickerScene, the 0x14-byte sprite record
 * sPickerSprites, the 0xd0-byte touch picker (Picker_Create),
 * four menu states and two tweens; PickerScene_Destroy frees all of it.
 * PickerScene_Update runs the states[0] machine: the intro
 * (PickerScene_UpdateIntro), the drawing phase (PickerScene_StartDrawing restarts it,
 * PickerScene_UpdateDrawing turns stylus input into strokes and
 * PickerScene_HandleDrawingKeys handles keys: zoom, undo and redo) and the edit phase
 * (PickerScene_UpdateEdit picks and drags points, PickerScene_HandleEditKeys turns
 * held buttons into squash, wobble and spin). PickerScene_UpdatePicker runs the
 * states[2] and states[3] animations (PickerScene_UpdateScaleAnim,
 * PickerScene_UpdateMoveAnim) and binds the picker's spring constants.
 * PickerScene_UpdateDisplay runs the states[1] display machine and draws the
 * picker; PickerScene_UpdateReplay replays a drawing; PickerScene_DrawSprites places
 * and draws the scene's sprites and the point-budget bar. The five getters
 * at the bottom hand the menu states, the awaiting-tap flag and the idle
 * timeout to the rest of the menu.
 *
 * Edges: every function here touches this scene's bss block
 * (gPickerAllSnappedFrames on) or calls one that does, and nothing below the range
 * touches it. The next function, Portrait_LoadNextDrawing, also uses the block
 * (it loads a portrait drawing into the picker), but it stays in its own
 * file, the intact object ov007/AnimationPathSets that owns the portrait
 * stroke tables. The .rodata layout does not let one TU hold both: the
 * tables these functions read lie between the
 * ones dsmt_message_window and Menu_SetupScene3D read, in text order, while
 * the stroke counts lie inside the portrait coordinate
 * block that follows the .rodata dsmt_figure_scene's functions read. The
 * previous function, MenuText_MessageIDToIndex, touches no data and is called
 * only by the module whose bss block ends.
 *
 * Emission order: mwccarm 2004/b56 emits one .text section per function in
 * the reverse of source order, so the highest-address function is written
 * first here and the functions come out in ROM order.
 *
 * The PickerScene_ names are coined from the
 * bodies, after the in-tree Ov007PickerScene.
 */
#include "types.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "Ov007Work.h"
#include "Ov007Sprite.h"
#include "Ov007MenuState.h"
#include "Ov007Tween.h"
#include "Ov007StrokePath.h"
#include "Ov007Touch.h"
#include "Ov007Picker.h"
#include "Ov007Camera.h"
#include "Ov007Item.h"
#include "Ov007Pad.h"
#include "private/ov007_picker_scene.h"
#include "nitro/fx/fx_cp.h"
#include "math/ProgressRatio.h"
#include "Matrix2x2.h"
#include "Ov007MenuMem.h"
#include "menu_sound_ids.h"
#include "menu_pad_ids.h"
#include "nitro/pad/pad.h"

/* A sprite's or the picker's alpha runs to PICKER_ALPHA_MAX (Q12 in the sprites'
   alpha field, FX32_CONST(PICKER_ALPHA_MAX) when full). */
#define PICKER_ALPHA_MAX 31
/* The frames the board waits untouched before the idle test (PickerScene_IsIdle) passes. */
#define PICKER_IDLE_FRAMES 240
/* A replay with no frame count of its own (PickerScene_UpdateReplay, mode 1) lasts this long. */
#define PICKER_REPLAY_FRAMES 360
/* PickerScene_SetDeform's modes. */
#define PICKER_DEFORM_RESET          0
#define PICKER_DEFORM_RESET_RECENTER 1 /* re-anchors pos first */
#define PICKER_DEFORM_JITTER_HALF    2 /* jitters by range / 2 */
#define PICKER_DEFORM_JITTER         3
/* A Q12 ratio (0 to FX32_ONE) as the 12-bit index FX_SinIdx takes: the turn it spans. */
#define PICKER_SIN_IDX(ratio) ((u16)(((ratio) * 0xffff) >> 12) >> 4)

/* sPickerScene->states[]: the scene's four menu-state machines. */
#define PICKER_MACHINE_MAIN       0 /* PickerScene_Update */
#define PICKER_MACHINE_DISPLAY    1 /* PickerScene_UpdateDisplay */
#define PICKER_MACHINE_SCALE_ANIM 2 /* PickerScene_UpdateScaleAnim */
#define PICKER_MACHINE_MOVE_ANIM  3 /* PickerScene_UpdateMoveAnim */

/* PICKER_MACHINE_MAIN states, as PickerScene_Update dispatches them. The
   menu moves MAIN_DRAWN on to MAIN_FADE_TO_EDIT. */
#define MAIN_INTRO        1
#define MAIN_DRAW         2
#define MAIN_DRAWN        3
#define MAIN_EDIT         4
#define MAIN_FADE_TO_EDIT 5

/* PICKER_MACHINE_DISPLAY states, as PickerScene_UpdateDisplay dispatches
   them: replay the strokes, fade the trace in, dim or undim the trace
   (R/L), show the board, flash the undone or redone stroke, idle. */
#define DISPLAY_REPLAY       0
#define DISPLAY_REPLAY_AGAIN 1
#define DISPLAY_FADE_IN      2
#define DISPLAY_DIM          3
#define DISPLAY_UNDIM        4
#define DISPLAY_SHOW         5
#define DISPLAY_UNDO         6
#define DISPLAY_REDO         7
#define DISPLAY_IDLE         8

/* sPickerScene->springSet: the row of gPickerSpringSets (six words, the
   picker's spring constants) that PickerScene_UpdatePicker applies. */
#define PICKER_SPRINGS_DEFAULT      0
#define PICKER_SPRINGS_INTRO        1 /* the slide-in intro (variants 0 and 3) */
#define PICKER_SPRINGS_WOBBLE       2 /* the stretching, twisting and wobbling */
#define PICKER_SPRINGS_SNAPPED      3 /* just after a snap back to the rest shape */
#define PICKER_SPRINGS_SWELL        4 /* the first half of the swell animation */
#define PICKER_SPRINGS_INTRO_SETTLE 5 /* the end of the intro's swell variant */
#define PICKER_SPRINGS_INTRO_PULL   6 /* the late part of the pulled-in intro variants */
#define PICKER_SPRING_SET_SIZE      0x18

/* Picker_JitterLinks' modes and its offset multiplier for the two deforms. */
#define PICKER_JITTER_ADD        1 /* adds the offset to each link's dir */
#define PICKER_JITTER_FROM_REST  2 /* sets dir to the offset from the rest copy */
#define PICKER_JITTER_SCALE_HALF 8
#define PICKER_JITTER_SCALE      6

/* Edit mode, L and R held: a jitter every EDIT_JITTER_PERIOD frames. */
#define EDIT_JITTER_PERIOD 5
/* Edit mode, X/up or B/down held: stretches along one axis. The pull grows
   over STRETCH_RAMP_FRAMES, widens from STRETCH_WIDEN_START, and from
   STRETCH_SHAKE_START to STRETCH_SHAKE_END a shake of period
   STRETCH_SHAKE_PERIOD frames, STRETCH_SHAKE_GAIN strong, grows in. */
#define STRETCH_RAMP_FRAMES  100
#define STRETCH_WIDEN_START  80
#define STRETCH_SHAKE_START  160
#define STRETCH_SHAKE_END    200
#define STRETCH_SHAKE_PERIOD 5
#define STRETCH_SHAKE_GAIN   10
/* Edit mode, A/right or Y/left held: twists the picker (or, at
   TWIST_BATCHES batches of groups, shears them one batch per
   TWIST_BATCH_PERIOD frames). The twist grows over TWIST_RAMP_FRAMES, is full
   at TWIST_FULL_FRAME and then pulses with a period of TWIST_RAMP_FRAMES. */
#define TWIST_BATCH_PERIOD 5
#define TWIST_BATCHES      4
#define TWIST_RAMP_FRAMES  100
#define TWIST_FULL_FRAME   300

/* tweens[0] steps this far a frame (Q12, 1/16) between its three stops, 0,
   0.5 and 1. */
#define TWEEN_STOP_STEP FX32_CONST(0.0625)

/* PICKER_MACHINE_SCALE_ANIM states (PickerScene_UpdateScaleAnim); the
   frame counts of their cycles are in gPickerScaleAnimPeriods. */
#define SCALE_ANIM_RESET         0 /* back to the rest shape */
#define SCALE_ANIM_JITTER        1 /* a growing and shrinking jitter */
#define SCALE_ANIM_SWELL         2 /* swells once, then asks for SCALE_ANIM_RESET */
#define SCALE_ANIM_WOBBLE        3 /* squashes and stretches */
#define SCALE_ANIM_JITTER_BURSTS 4 /* a jitter burst every second */
#define SCALE_ANIM_NONE          5
#define SCALE_JITTER_STEP_FRAMES 6  /* SCALE_ANIM_JITTER re-jitters this often */
#define SCALE_JITTER_PERCENT     10 /* percent of the links it jitters */
#define SCALE_WOBBLE_DELAY       20 /* frames before the wobble starts */
#define SCALE_WOBBLE_CYCLES      3
#define SCALE_WOBBLE_AMPLITUDE   0x258 /* Q12, about 0.15 */
#define SCALE_BURST_PERIOD       60
#define SCALE_BURST_FRAME        30 /* the frame of the period the burst hits */
#define SCALE_BURST_PERCENT      30 /* percent of the links a burst jitters */
#define SCALE_BURST_RANGE_SWING  0x7d0 /* Q12, about 0.49: how far the range follows the cycle */
#define SCALE_BURST_RANGE_MIN    0xc8  /* Q12, about 0.05 */

/* PICKER_MACHINE_MOVE_ANIM states (PickerScene_UpdateMoveAnim). */
#define MOVE_ANIM_STILL       0
#define MOVE_ANIM_SWAY_X      1 /* sways along x, trembles along y */
#define MOVE_ANIM_SWAY_Y      2 /* sways along y, trembles along x */
#define MOVE_ANIM_CIRCLE      3
#define MOVE_ANIM_CIRCLE_BACK 4 /* the circle, run backwards */
#define MOVE_ANIM_HOME        5 /* pos back to restPos */
#define MOVE_ANIM_SCATTER     6 /* pos to a random spot of the clamp rectangle */
#define MOVE_ANIM_PERIOD      60 /* frames of a sway or a circle */
#define MOVE_SWAY_TREMBLE_DIV   48 /* the x trembling is this fraction of the clamp width */
#define MOVE_SWAY_Y_TREMBLE_DIV 32 /* the y trembling is this fraction of the clamp height */
#define MOVE_SWAY_X_DIV       3
#define MOVE_SCATTER_SCALE    0x5dc /* Q12, about 0.37 */

/* The intro (PickerScene_UpdateIntro) cycles through these variants. */
#define PICKER_INTRO_SLIDE_X   0 /* slides in along x */
#define PICKER_INTRO_PULL      1 /* pulled in to the corner by a point */
#define PICKER_INTRO_SWELL     2 /* swells in place */
#define PICKER_INTRO_SLIDE_Y   3 /* slides in along y */
#define PICKER_INTRO_PULL_FAST 4 /* PICKER_INTRO_PULL, pulled harder at first */
#define PICKER_NUM_INTRO_VARIANTS 5
#define PICKER_INTRO_FADE_FRAMES  30  /* the fade-in of a picker with no drawing */
#define PICKER_INTRO_SLIDE_FRAMES 40
#define PICKER_INTRO_PULL_FRAMES  120
#define PICKER_INTRO_LATE_FRAME   150 /* from here, PICKER_SPRINGS_INTRO_PULL */
#define PICKER_INTRO_RAMP_START   200 /* the pull ramps up from this frame ... */
#define PICKER_INTRO_RAMP_END     600 /* ... to this one */
#define PICKER_INTRO_SNAPPED_FRAMES 30 /* frames everything must stay snapped */
/* PICKER_INTRO_PULL_FAST pulls harder up to frame 300: ratio gain and
   reach-easing per stretch of the intro. */
#define PICKER_INTRO_FAST_FIRST_END    100
#define PICKER_INTRO_FAST_FIRST_GAIN   0x258
#define PICKER_INTRO_FAST_FIRST_EASE   0xa
#define PICKER_INTRO_FAST_SECOND_GAIN  0x320
#define PICKER_INTRO_FAST_SECOND_EASE  0x32
#define PICKER_INTRO_FAST_THIRD_END    300
#define PICKER_INTRO_FAST_THIRD_GAIN   0xa
/* Picker_PullToward's strength and reach per unit of ratio. */
#define PICKER_PULL_STRENGTH 0xc8
#define PICKER_PULL_REACH    0x12c
/* The swell variant: PICKER_INTRO_SWELL_FRAMES of shaking in a period of
   PICKER_INTRO_SHAKE_PERIOD frames, eased in between PICKER_INTRO_SHAKE_START
   and PICKER_INTRO_SHAKE_END, then a shrink up to PICKER_INTRO_SWELL_END. */
#define PICKER_INTRO_SWELL_FRAMES      80
#define PICKER_INTRO_SWELL_END         100
#define PICKER_INTRO_SHAKE_PERIOD      6
#define PICKER_INTRO_SHAKE_START       20
#define PICKER_INTRO_SHAKE_END         60
#define PICKER_INTRO_SHAKE_LAST        77 /* the last frame of the shake */
#define PICKER_INTRO_SHAKE_GAIN        0x3e8 /* Q12, about 0.24 */
#define PICKER_INTRO_SWELL_GAIN        0x4b0 /* Q12, about 0.29 */
#define PICKER_INTRO_SWELL_SOUND_FRAME 81

/* Picker_AppendPoint and Picker_CommitStroke's "no more room" results. */
#define PICKER_APPEND_CLIPPED 1
#define PICKER_APPEND_FULL    2
#define PICKER_COMMIT_FULL    2
/* A drag that moved at least STROKE_MIN_MOVE_SQ (squared pixels) but ended
   within STROKE_DUPLICATE_DIST_SQ of the stroke's last segment is not appended. */
#define STROKE_MIN_MOVE_SQ        0x100
#define STROKE_DUPLICATE_DIST_SQ  4

/* Touch.flags (the word at index PICKER_TOUCH_FLAGS_WORD). */
#define PICKER_TOUCH_FLAGS_WORD 11
#define PICKER_TOUCH_FORCE_UP   1

/* Edit mode, after a grab: a hold of GRAB_TAP_FRAMES or fewer is a tap that
   rests the links; the grabbed shape then blends in until GRAB_BLEND_FULL_FRAMES.
   Every GRAB_BOUND_EVERY-th restart plays a star-bound sound. */
#define GRAB_TAP_FRAMES        5
#define GRAB_BLEND_FULL_FRAMES 300
#define GRAB_BOUND_EVERY       3
#define GRAB_BOUND_SOUNDS      3
/* A grab re-measures the rest links from the other strokes only when there are
   at least this many strokes. */
#define PICKER_MIN_REST_GROUPS 2
/* AdvanceDrawLimit's result once the limit has passed the last stroke. */
#define PICKER_LIMIT_PAST_END  2
/* The two newest points of a stroke make its last segment. */
#define STROKE_SEGMENT_POINTS  2

/* The scene's sprites: polygon ids, textures, sizes. */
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
#define PICKER_POINT_ITEM    5 /* the itemViews entry the point-budget bar sits on */
/* The board's brightness swings between these as tweens[0] goes 0 to 1. */
#define PICKER_BRIGHTNESS_DARK   0xc0
#define PICKER_BRIGHTNESS_LIGHT  0x200
#define PICKER_BAR_ALPHA_STEP    0xc /* sprites[1]'s alpha per unit of the fade-in */
#define PICKER_FADE_IN_FRAMES    40
#define PICKER_UNDO_FLASH_FRAMES 15
#define PICKER_POINT_BUDGET      500 /* points of a full bar */
#define PICKER_GROUP_BUDGET      200 /* strokes of a full bar */
#define PICKER_MAX_GROUPS        200
#define PICKER_MAX_POINTS        500
#define PICKER_PATH_CAPACITY     500

/* sPickerSprites: the 0x14-byte sprite record. */
typedef struct Ov007PickerSprites {
    /* 0x00, medium confidence: Q12; while it is <= 0x1000,
     * PickerScene_DrawSprites slides sprites[1] in along the intro's axis;
     * PickerScene_UpdateIntro eases it up */
    s32 slideProgress;
    /* 0x04: Sprite_Create; [0] and [1] the board, [2] and [3] the
     * point-budget bar */
    Ov007Sprite *sprites[4];
} Ov007PickerSprites;

/* PickerScene_UpdateMoveAnim copies pos as three words. */
/* Kept (#821 r72): no C++ spelling of three named ints (VecFx32, Vector3, a
   plain or tagged struct, a temporary) copies memory to memory with ldm/stm;
   the same copy compiled as C does (measured on Picker_ResetPoints). */
typedef struct Vec3Words {
    fx32 w[3];
} Vec3Words;

extern Ov007PickerScene *sPickerScene;
Ov007PickerSprites *sPickerSprites;
/* PickerScene_UpdateIntro's settle counter, -1 until the drawing is complete */
extern s16 gPickerAllSnappedFrames[];


extern const u16 gPickerScaleAnimPeriods[];
extern const Ov007PickerParams gPickerParams;
extern const unsigned char gPickerSpringSets[];

extern "C" void MTX_Rot22_(Matrix2x2 *mtx, fx32 sinVal, fx32 cosVal);
extern "C" void Portrait_LoadNextDrawing(int idx);
extern void MenuSound_UpdateTempoLoop(int v);
extern void MenuSound_UpdateModulationLoop(int a, int b);
extern void MenuSound_UpdateSpeedLoop(int a0, int a1);
extern void MenuSound_KeepLoop(int idx);
extern "C" int MenuSound_Play(int a);
extern "C" void Camera_Unproject(Ov007Camera *cam, int x, int y, int z, VecFx32 *out);
extern int InputLock_IsSet(int i);
extern "C" int Math_Random(int);
extern "C" unsigned short Color_Blend(int t, int a, int b);
extern "C" void Picker_DrawAll(void *c, int a1, int a2, int a3, int a4);
extern "C" void Picker_DrawHighlighted(Ov007Picker *c, int a1, int a2, int a3, int a4,
                                    unsigned short a5, int a6);
extern "C" void Picker_Simulate(void *, int);
extern "C" void Picker_TransformRest(void *obj, Matrix2x2 *m);
extern "C" void Picker_ScaleLinkDirs(Ov007Picker *self, int m1, int m2);
extern "C" void Picker_JitterLinks(void *c, int a, int b, int d, int e, int f);
extern "C" void Picker_Grab(Ov007Picker *, VecFx32 *, int);
extern "C" void Picker_GetCenter(Ov007Picker *picker, VecFx32 *out);
extern "C" int Picker_SumProgress(void *o);
extern "C" int Picker_CountPoints(void *p);
extern "C" void Picker_ResetPoints(Ov007Picker *c);
extern "C" void Picker_RebuildLinks(void *o);
extern "C" int Tween_Update(void *p);
extern "C" void Tween_Free(void *);
extern "C" Ov007Tween *Tween_Create(s32 *out);
extern "C" void MenuState_Update(Ov007MenuState *state);
extern "C" void MenuState_Free(void *state);
extern "C" void *MenuState_Create(int a);

/* Replays the drawing one frame: strokeTime advances so that it covers
 * totalStrokeTime in replayFrames frames (param 0) or 0x168 frames, by at
 * least 0x1000 (one frame) a frame, and AdvanceDrawLimit moves the
 * picker's draw limit to it (strokeTime restarts when the limit steps on to
 * the next stroke). For param 0, sprites[0] also fades in up to alpha
 * 0x1f000. Returns 1 once the replay has passed the last stroke (for
 * param 0, only once sprites[0] is fully opaque). */
int PickerScene_UpdateReplay(int param) {
    int r4;
    int r5;

    if (param == 0)
        r4 = sPickerScene->replayFrames;
    else
        r4 = PICKER_REPLAY_FRAMES;

    r4 = FX_DivS32(sPickerScene->totalStrokeTime << 0xc, r4);
    if (r4 < FX32_ONE)
        r4 = FX32_ONE;

    r5 = sPickerScene->picker->AdvanceDrawLimit(sPickerScene->strokeTime >> 0xc);
    if (r5 == 1) {
        sPickerScene->strokeTime = 0;
    } else if (r5 == 0) {
        int *fp = (int *)(((int)&sPickerScene->strokeTime));
        *fp += r4;
    }

    MenuSound_UpdateSpeedLoop(4, 4); /* the drawing loop's speed args (see MenuSound_UpdateSpeedLoop) */

    switch (param) {
    case 0: {
        int *q = (int *)(((int)&sPickerSprites->sprites[0]->alpha));
        int v = *q;
        if (v <= FX32_CONST(5)) {
            *q = v + 0x7d0; /* alpha step while it is at most 5 */
            break;
        }
        if (v <= FX32_CONST(20)) {
            *q = v + 0x190; /* ... at most 20 */
            break;
        }
        if (v <= FX32_CONST(31)) {
            *q = v + 0xbb8; /* ... at most 31 */
            break;
        }
        *q = FX32_CONST(PICKER_ALPHA_MAX);
        return r5 == PICKER_LIMIT_PAST_END;
    }
    case 1:
        return r5 == PICKER_LIMIT_PAST_END;
    }
    return 0;
}

/* Modes 0 and 1 put every link back on its rest shape at unit scale (1
 * re-anchors pos first); modes 2 and 3 jitter `percent` percent of the
 * links by up to `range` (Picker_JitterLinks). */
void PickerScene_SetDeform(int mode, int percent, int range) {
    Ov007Picker *p;

    switch (mode) {
    case 0:
    case 1:
        if (mode == 1) {
            Picker_GetCenter(sPickerScene->picker, &sPickerScene->picker->pos);
        }
        p = sPickerScene->picker;
        Picker_MeasureAllRestLinks(p, 0);
        Picker_MeasureAllLinks(p, 1);
        Picker_ScaleLinkDirs(sPickerScene->picker, FX32_CONST(1.0), FX32_CONST(1.0));
        sPickerScene->picker->posOffset.y = 0;
        sPickerScene->picker->posOffset.x = sPickerScene->picker->posOffset.y;
        break;

    case PICKER_DEFORM_JITTER_HALF:
        Picker_JitterLinks(sPickerScene->picker, PICKER_JITTER_ADD, percent, range / 2, range / 2, PICKER_JITTER_SCALE_HALF);
        break;

    case PICKER_DEFORM_JITTER:
        Picker_JitterLinks(sPickerScene->picker, PICKER_JITTER_FROM_REST, percent, range, range, PICKER_JITTER_SCALE);
        break;
    }
}

static inline int pressed(Ov007Pad *pad, u16 h, int m1, int m2) {
    int ok, n3, n2, n5;
    n3 = 0;
    ok = 1;
    n2 = 0;
    n5 = ((h & m1) == 0) ? ok : n3;
    if (n5 != 0) {
        if (pad->prevKeys & m1) {
            n2 = 1;
        }
    }
    if (n2 != 0) {
        if ((h & m2) == 0) {
            n3 = 1;
        }
    }
    if (n3 == 0) {
        if ((h & m2) || !(pad->prevKeys & m2) || n5 == 0) {
            ok = 0;
        }
    }
    return ok;
}

void PickerScene_HandleEditKeys(void) {
    int t1;
    Ov007Picker *s;
    Ov007Pad *pad;
    Matrix2x2 mat;
    u16 h;

    s = sPickerScene->picker;
    pad = gMenuWork->pad;

    {
        u32 w = pad->heldFrames[MENU_PAD_R];
        u32 v = pad->heldFrames[MENU_PAD_L];
        if (v <= w) {
            v = w;
        }
        if (FX_ModS32(v, EDIT_JITTER_PERIOD) == 1) {
            PickerScene_SetDeform(PICKER_DEFORM_JITTER_HALF, SCALE_JITTER_PERCENT, FX32_ONE);
            sPickerScene->springSet = PICKER_SPRINGS_DEFAULT;
        } else {
            h = pad->keys;
            if (pressed(pad, h, PAD_BUTTON_L, PAD_BUTTON_R)) {
                PickerScene_SetDeform(PICKER_DEFORM_RESET_RECENTER, 0, 0);
                sPickerScene->springSet = PICKER_SPRINGS_SNAPPED;
                MenuSound_Play(MENU_SOUND_FACE_SNAP);
            }
        }
    }

    {
        u32 lim = pad->heldFrames[MENU_PAD_X];
        int t2 = pad->heldFrames[1];
        int dir;
        t1 = pad->heldFrames[0];
        if ((u32)t1 <= lim) {
            t1 = lim;
        }
        lim = pad->heldFrames[MENU_PAD_B];
        if ((u32)t2 <= lim) {
            t2 = lim;
        }
        dir = (t1 > t2) ? 1 : -1;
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
            sPickerScene->springSet = PICKER_SPRINGS_DEFAULT;
            ratio = ProgressRatio(t1, STRETCH_RAMP_FRAMES);
            ease = (int)(((s64)ratio * (FX32_CONST(2) - ratio)) >> 0xc);
            v2 = RangeRatio(t1, STRETCH_WIDEN_START, STRETCH_SHAKE_END);
            half = ((int)(((s64)v2 * (FX32_CONST(2) - v2)) >> 0xc)) / 2;
            fpv = half + FX32_ONE;
            if (t1 >= STRETCH_SHAKE_START) {
                int m = FX_ModS32(t1 - STRETCH_SHAKE_START, STRETCH_SHAKE_PERIOD);
                int mc, v3, v3sq;
                s16 tbl;
                mc = ProgressRatio(m, STRETCH_SHAKE_PERIOD);
                v3 = RangeRatio(t1, STRETCH_SHAKE_START, STRETCH_SHAKE_END);
                v3sq = (int)(((s64)v3 * v3) >> 0xc);
                tbl = FX_SinIdx(PICKER_SIN_IDX(mc));
                extra = FX_MUL(v3sq, (tbl * STRETCH_SHAKE_GAIN));
            }
            if (dir > 0) {
                a -= ease;
                b += extra + FX_MUL(ease, fpv);
            } else {
                a += extra + FX_MUL(ease, fpv);
                b -= ease;
            }
            Picker_ScaleLinkDirs(s, a, b);
            MenuSound_KeepLoop(MENU_SOUND_FACE_EXTEND_LV);
        } else {
            h = pad->keys;
            if (pressed(pad, h, PAD_KEY_UP, PAD_BUTTON_X) || pressed(pad, h, PAD_KEY_DOWN, PAD_BUTTON_B)) {
                PickerScene_SetDeform(PICKER_DEFORM_RESET, 0, 0);
                sPickerScene->springSet = PICKER_SPRINGS_SNAPPED;
                MenuSound_Play(MENU_SOUND_FACE_SNAP);
            }
        }
    }

    {
        int c2;
        int c1;
        int amp;
        int dir2;
        u32 lim2;
        lim2 = pad->heldFrames[MENU_PAD_A];
        c1 = pad->heldFrames[MENU_PAD_RIGHT];
        c2 = pad->heldFrames[MENU_PAD_LEFT];
        if ((u32)c1 <= lim2) {
            c1 = lim2;
        }
        lim2 = pad->heldFrames[MENU_PAD_Y];
        if ((u32)c2 <= lim2) {
            c2 = lim2;
        }
        dir2 = (c1 > c2) ? 1 : -1;
        c1 = (c1 > c2) ? c1 : c2;
        if (c1 > 0) {
            int md = FX_ModS32(c1, TWIST_BATCH_PERIOD);
            if (c1 < TWIST_RAMP_FRAMES) {
                int r;
                r = ProgressRatio(c1, TWIST_RAMP_FRAMES);
                amp = r / 2;
            } else {
                int v, sq;
                v = RangeRatio(c1, TWIST_RAMP_FRAMES, TWIST_FULL_FRAME);
                sq = (int)(((s64)v * v) >> 0xc);
                amp = sq / 2 + FX32_CONST(0.5);
                if (c1 >= TWIST_FULL_FRAME) {
                    int m2 = FX_ModS32(c1, TWIST_RAMP_FRAMES);
                    int mc2;
                    int t2v;
                    mc2 = ProgressRatio(m2, TWIST_RAMP_FRAMES);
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
                Picker_TransformRest(s, &mat);
            } else {
                int n = FX_DivS32(s->groupCount, TWIST_BATCHES) + 1;
                if (n == 1) {
                    n = s->groupCount;
                }
                dir2 = (md - 1) * n;
                md = dir2 + n;
                if (md > s->groupCount) {
                    md = s->groupCount;
                }
                for (; dir2 < md; dir2++) {
                    Picker_MeasureRestLinks(sPickerScene->picker, dir2, 0);
                    Picker_MeasureGroupLinks(sPickerScene->picker, dir2, 1);
                }
            }
            MenuSound_UpdateTempoLoop(amp);
            sPickerScene->springSet = PICKER_SPRINGS_WOBBLE;
        } else {
            h = pad->keys;
            if (pressed(pad, h, PAD_KEY_RIGHT, PAD_BUTTON_A) || pressed(pad, h, PAD_KEY_LEFT, PAD_BUTTON_Y)) {
                PickerScene_SetDeform(PICKER_DEFORM_RESET, 0, 0);
                sPickerScene->springSet = PICKER_SPRINGS_DEFAULT;
            }
        }
    }
}

/* The scene's key handling (fresh presses, keys & ~prevKeys): X/up and
 * B/down step tweens[0] between its three stops, R/L request menu state 3 or
 * 4 by sprites[1]'s alpha, and Y/left and A/right undo or redo the last
 * committed stroke. */
void PickerScene_HandleDrawingKeys(void) {
    Ov007Picker *r5 = sPickerScene->picker;
    Ov007Pad *r4 = gMenuWork->pad;
    unsigned short r2 = r4->keys;
    int r3 = 0;

    if ((r2 & PAD_BUTTON_X) && !(r4->prevKeys & PAD_BUTTON_X)) {
        r3 = 1;
    }
    if (r3 != 0 || ((r2 & PAD_KEY_UP) && !(r4->prevKeys & PAD_KEY_UP))) {
        int r1;
        int ip;
        Ov007Tween *r3p = sPickerScene->tweens[0];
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
            int t = sPickerScene->tweenOut[0];
            r3p->state = 1;
            r3p->mode = 1;
            r3p->t = 0;
            r3p->step = TWEEN_STOP_STEP;
            r3p->from = t;
            *r3p->out = r3p->from;
            r3p->to = ip;
            MenuSound_Play(MENU_SOUND_FACE_LINE_HEAVY);
        }
    } else if (((r2 & PAD_BUTTON_B) && !(r4->prevKeys & PAD_BUTTON_B)) || ((r2 & PAD_KEY_DOWN) && !(r4->prevKeys & PAD_KEY_DOWN))) {
        int r1;
        int ip;
        Ov007Tween *r3p = sPickerScene->tweens[0];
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
            int t = sPickerScene->tweenOut[0];
            r3p->state = 1;
            r3p->mode = 1;
            r3p->t = 0;
            r3p->step = TWEEN_STOP_STEP;
            r3p->from = t;
            *r3p->out = r3p->from;
            r3p->to = ip;
            MenuSound_Play(MENU_SOUND_FACE_LINE_FINE);
        }
    }

    {
        int r3b = 0;
        Ov007Pad *r2p = gMenuWork->pad;
        unsigned short r1 = r2p->keys;
        if ((r1 & PAD_BUTTON_R) && !(r2p->prevKeys & PAD_BUTTON_R)) {
            r3b = 1;
        }
        if (r3b != 0 || ((r1 & PAD_BUTTON_L) && !(r2p->prevKeys & PAD_BUTTON_L))) {
            if (sPickerSprites->sprites[1]->alpha == FX32_CONST(31)) {
                sPickerScene->states[PICKER_MACHINE_DISPLAY]->requestedState = DISPLAY_DIM;
                MenuSound_Play(MENU_SOUND_FACE_TRANS_ON);
            } else {
                sPickerScene->states[PICKER_MACHINE_DISPLAY]->requestedState = DISPLAY_UNDIM;
                MenuSound_Play(MENU_SOUND_FACE_TRANS_OFF);
            }
        }
    }

    {
        Ov007Touch *touch = gMenuWork->touch;
        if (touch->cur.touch != 0 || touch->releasedFrames < 1U)
            return;
    }

    if (InputLock_IsSet(0) != 0)
        return;

    {
        Ov007PickerScene *b = sPickerScene;
        short st = b->states[PICKER_MACHINE_DISPLAY]->currentState;
        if (st == DISPLAY_UNDO || st == DISPLAY_REDO || b->awaitingTap != 0)
            return;
    }

    {
        unsigned short keys = r4->keys;
        int undo = 0;
        if ((keys & PAD_BUTTON_Y) && !(r4->prevKeys & PAD_BUTTON_Y)) {
            undo = 1;
        }
        if (undo != 0 || ((keys & PAD_KEY_LEFT) && !(r4->prevKeys & PAD_KEY_LEFT))) {
            int n = r5->groupCount;
            if (n <= 0)
                return;
            r5->totalPoints -= r5->groups[n - 1]->capacity;
            r5->groupCount--;
            sPickerScene->states[PICKER_MACHINE_DISPLAY]->requestedState = DISPLAY_UNDO;
            MenuSound_Play(MENU_SOUND_FACE_UNDO);
            return;
        }
        if (!((keys & PAD_BUTTON_A) && !(r4->prevKeys & PAD_BUTTON_A)) && !((keys & PAD_KEY_RIGHT) && !(r4->prevKeys & PAD_KEY_RIGHT)))
            return;
    }

    {
        /* Kept (#821 r20). The ROM reloads the scene pointer here instead of
           reusing the one the busy test above loaded. A plain sPickerScene read,
           with or without the local, reading strokeCount before groupCount,
           an `n < strokeCount` guard around the redo, or the scene held in a
           local from the top of the function all reuse it: 0x410, -1 word.
           Reading it through its own Ov007PickerScene * type is the
           same reuse. */
        /* Kept (#821 r76): a reload pin; no block-copy or type lever (r72-r75) applies to this
           scalar pin.
           Kept (#821 r80): getter tried -> a scene accessor, as this local or in the test, is
           0x410 of 0x414, as plain. */
        Ov007PickerScene *b = *(Ov007PickerScene **)&sPickerScene;
        int n = r5->groupCount;
        if (n >= b->strokeCount)
            return;
        r5->totalPoints += r5->groups[n]->capacity;
        r5->groupCount++;
        sPickerScene->states[PICKER_MACHINE_DISPLAY]->requestedState = DISPLAY_REDO;
        MenuSound_Play(MENU_SOUND_FACE_REDO);
    }
}

void PickerScene_UpdateScaleAnim(void) {
    Ov007PickerScene *mgr;
    Ov007MenuState *obj;
    Ov007Picker *r6;
    int r5;
    u16 period;
    int phase;
    int t;
    s16 sw;

    mgr = sPickerScene;
    r6 = mgr->picker;
    MenuState_Update(mgr->states[PICKER_MACHINE_SCALE_ANIM]);

    obj = sPickerScene->states[PICKER_MACHINE_SCALE_ANIM];
    r5 = obj->stateTicks;
    period = gPickerScaleAnimPeriods[obj->currentState];
    t = FX_ModS32(r5, period);
    phase = ProgressRatio(t, period);

    mgr = sPickerScene;
    obj = mgr->states[PICKER_MACHINE_SCALE_ANIM];
    sw = obj->currentState;

    switch (sw) {
    case SCALE_ANIM_RESET:
        if (r5 != 0) {
            return;
        }
        PickerScene_SetDeform(PICKER_DEFORM_RESET_RECENTER, 0, 0);
        return;
    case SCALE_ANIM_JITTER:
        mgr->springSet = PICKER_SPRINGS_DEFAULT;
        if (FX_ModS32(r5, SCALE_JITTER_STEP_FRAMES) != 0) {
            return;
        }
        {
            int v;
            if (phase >= FX32_CONST(0.5)) {
                v = FX32_ONE - ((phase - FX32_CONST(0.5)) * 2);
            } else {
                v = phase * 2;
            }
            PickerScene_SetDeform(PICKER_DEFORM_JITTER, SCALE_JITTER_PERCENT, (int)(((long long)v * (FX32_CONST(2) - v)) >> 0xc));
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
        Picker_ScaleLinkDirs(r6, amt, amt);
        obj = sPickerScene->states[PICKER_MACHINE_SCALE_ANIM];
        if (r5 >= gPickerScaleAnimPeriods[obj->currentState]) {
            obj->requestedState = 0;
        }
        if (phase <= FX32_CONST(0.5)) {
            sPickerScene->springSet = PICKER_SPRINGS_SWELL;
        } else {
            sPickerScene->springSet = PICKER_SPRINGS_DEFAULT;
        }
        return;
    }
    case SCALE_ANIM_WOBBLE: {
        int d;
        u16 p3;
        int m;
        int wobble;

        d = r5 - SCALE_WOBBLE_DELAY;
        if (d < 0) {
            return;
        }
        if (d > gPickerScaleAnimPeriods[sw] * SCALE_WOBBLE_CYCLES) {
            return;
        }
        p3 = gPickerScaleAnimPeriods[3];
        m = FX_ModS32(d, p3);
        wobble = ProgressRatio(m, p3);
        {
            int idx = PICKER_SIN_IDX(wobble);
            short tblval;
            int amt;
            tblval = FX_SinIdx(idx);
            amt = FX_MUL(tblval, SCALE_WOBBLE_AMPLITUDE);
            Picker_ScaleLinkDirs(r6, amt + FX32_ONE, FX32_ONE - amt);
        }
        sPickerScene->springSet = PICKER_SPRINGS_WOBBLE;
        return;
    }
    case SCALE_ANIM_JITTER_BURSTS: {
        int m = FX_ModS32(r5, SCALE_BURST_PERIOD);
        sPickerScene->springSet = PICKER_SPRINGS_WOBBLE;
        if (m == 0) {
            PickerScene_SetDeform(PICKER_DEFORM_RESET_RECENTER, 0, 0);
            return;
        }
        if (m != SCALE_BURST_FRAME) {
            return;
        }
        PickerScene_SetDeform(PICKER_DEFORM_JITTER, SCALE_BURST_PERCENT,
                              FX_MUL(phase, SCALE_BURST_RANGE_SWING) + SCALE_BURST_RANGE_MIN);
        return;
    }
    case SCALE_ANIM_NONE:
    default:
        return;
    }
}

/* Each menu state drives the picker's per-step offset across the clamp
 * rectangle; state 5 puts pos back at its rest position. */
void PickerScene_UpdateMoveAnim(void) {
    Ov007Picker *a;
    s16 state;
    int dx;
    int dy;
    int s;
    Ov007MenuState *menu;
    int counter;

    a = sPickerScene->picker;
    menu = sPickerScene->states[PICKER_MACHINE_MOVE_ANIM];
    dx = a->boundsMax.x - a->boundsMin.x;
    dy = a->boundsMax.y - a->boundsMin.y;
    MenuState_Update(menu);
    menu = sPickerScene->states[PICKER_MACHINE_MOVE_ANIM];
    state = menu->currentState;
    counter = menu->stateTicks;

    switch (state) {
    case MOVE_ANIM_STILL:
        if (counter == 0) {
            a->posOffset.y = 0;
            a->posOffset.x = a->posOffset.y;
        }
        return;
    case MOVE_ANIM_SWAY_X:
    case MOVE_ANIM_SWAY_Y: {
        int v;
        int m = FX_ModS32(counter, MOVE_ANIM_PERIOD);
        v = ProgressRatio(m, MOVE_ANIM_PERIOD);
        s = FX_SinIdx(PICKER_SIN_IDX(v));
        if (state == MOVE_ANIM_SWAY_Y) {
            a->posOffset.x = -dx / MOVE_SWAY_TREMBLE_DIV + Math_Random(dx / MOVE_SWAY_TREMBLE_DIV - -dx / MOVE_SWAY_TREMBLE_DIV);
            a->posOffset.y = FX_MUL(s, (dy / 2 - dy / 8));
        } else if (state == MOVE_ANIM_SWAY_X) {
            a->posOffset.x = FX_MUL(s, (dx / MOVE_SWAY_X_DIV));
            a->posOffset.y = -dy / MOVE_SWAY_Y_TREMBLE_DIV + Math_Random(dy / MOVE_SWAY_Y_TREMBLE_DIV - -dy / MOVE_SWAY_Y_TREMBLE_DIV);
        }
        return;
    }
    case MOVE_ANIM_CIRCLE:
    case MOVE_ANIM_CIRCLE_BACK: {
        int v;
        int idx;
        int m = FX_ModS32(counter, MOVE_ANIM_PERIOD);
        v = ProgressRatio(m, MOVE_ANIM_PERIOD);
        if (sPickerScene->states[PICKER_MACHINE_MOVE_ANIM]->currentState == MOVE_ANIM_CIRCLE_BACK)
            v = FX32_ONE - v;
        idx = PICKER_SIN_IDX(v);
        a->posOffset.x = FX_MUL((dx / 4), FX_CosIdx(idx));
        a->posOffset.y = FX_MUL((dy / 4), FX_SinIdx(idx));
        return;
    }
    case MOVE_ANIM_HOME:
        if (counter == 0) {
            /* Kept (#821 r76): the file calls Ov007Picker members, so it stays C++, where no copy
               of a VecFx32 is one ldm/stm (r72); C struct assignment would be. */
            *(Vec3Words *)&a->pos = *(Vec3Words *)&a->restPos;
            a->posOffset.y = 0;
            a->posOffset.x = a->posOffset.y;
        }
        return;
    case MOVE_ANIM_SCATTER:
        if (counter == 0) {
            int t;
            t = -dx / 2 + Math_Random(dx / 2 - -dx / 2);
            a->pos.x = FX_MUL(t, MOVE_SCATTER_SCALE);
            t = -dy / 2 + Math_Random(dy / 2 - -dy / 2);
            a->pos.y = FX_MUL(t, MOVE_SCATTER_SCALE);
            a->posOffset.y = 0;
            a->posOffset.x = a->posOffset.y;
        }
        return;
    }
}

void PickerScene_UpdatePicker(void) {
    PickerScene_UpdateScaleAnim();
    PickerScene_UpdateMoveAnim();
    sPickerScene->picker->springConstants =
        (int *)(gPickerSpringSets + sPickerScene->springSet * PICKER_SPRING_SET_SIZE);
    Picker_Simulate(sPickerScene->picker, 0);
}

int PickerScene_UpdateIntro(int t) {
    Ov007Picker *s;
    int done = 0;
    int state;
    VecFx32 local;

    {
        Ov007PickerScene *m = sPickerScene;
        s = m->picker;
        m->springSet = PICKER_SPRINGS_DEFAULT;
    }

    if (t == 0) {
        int *p = &sPickerScene->introVariant;
        *p += 1;
        if (sPickerScene->introVariant >= PICKER_NUM_INTRO_VARIANTS) {
            sPickerScene->introVariant = 0;
        }
    }

    if (s->groupCount == 0 || sPickerScene->totalPoints == 0) {
        int ratio;
        ratio = ProgressRatio(t, PICKER_INTRO_FADE_FRAMES);
        sPickerSprites->sprites[1]->alpha = ratio * PICKER_ALPHA_MAX;
        return ratio >= FX32_ONE;
    }

    state = sPickerScene->introVariant;
    switch (state) {
    case PICKER_INTRO_SLIDE_X:
    case PICKER_INTRO_SLIDE_Y: {
        int *p1 = (state == PICKER_INTRO_SLIDE_X) ? &s->boundsMin.x : &s->boundsMin.y;
        int *p2 = (state == PICKER_INTRO_SLIDE_X) ? &s->boundsMax.x : &s->boundsMax.y;
        int d, ratio, ease, v1, v2;
        v1 = *p1;
        v2 = *p2;
        d = v2 - v1;
        /* ProgressRatio(t, PICKER_INTRO_SLIDE_FRAMES), spelled out: the inline re-colours this case. */
        if (t <= 0) {
            ratio = 0;
        } else if (t >= PICKER_INTRO_SLIDE_FRAMES) {
            ratio = FX32_ONE;
        } else {
            ratio = FX_DivS32(t << 0xc, PICKER_INTRO_SLIDE_FRAMES);
        }
        ease = (int)(((s64)ratio * (FX32_CONST(2) - ratio)) >> 0xc);
        sPickerScene->springSet = PICKER_SPRINGS_INTRO;
        if (t == 0) {
            sPickerSprites->sprites[1]->alpha = FX32_CONST(31);
            MenuSound_Play(MENU_SOUND_CLEAN_CANVAS);
        }
        *p2 = d / 2 - FX_MUL(ease, d);
        *p1 = *p2 - d * 2;
        PickerScene_UpdatePicker();
        *p1 = v1;
        *p2 = v2;
        sPickerSprites->slideProgress = ease;
        done = ratio >= FX32_ONE;
        break;
    }
    case PICKER_INTRO_PULL:
    case PICKER_INTRO_PULL_FAST: {
        int r8arg, v, ratio;
        ratio = ProgressRatio(t, PICKER_INTRO_PULL_FRAMES);
        if (t == 0) {
            sPickerSprites->slideProgress = FX32_ONE;
            gPickerAllSnappedFrames[0] = -1;
        }
        if (t >= PICKER_INTRO_LATE_FRAME) {
            sPickerScene->springSet = PICKER_SPRINGS_INTRO_PULL;
        } else {
            sPickerScene->springSet = PICKER_SPRINGS_DEFAULT;
        }
        {
            Ov007Camera *o = gMenuWork->cameras[0];
            Camera_Unproject(o, FX32_CONST(232), FX32_CONST(168), -o->distance, &local);
        }
        PickerScene_UpdatePicker();
        v = RangeRatio(t, PICKER_INTRO_RAMP_START, PICKER_INTRO_RAMP_END);
        ratio += FX_MUL(v, FX32_CONST(30));
        r8arg = FX32_ONE;
        if (sPickerScene->introVariant == PICKER_INTRO_PULL_FAST) {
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
            int ret =
                Picker_PullToward(s, &local, (ratio * PICKER_PULL_STRENGTH) >> 0xc, FX32_CONST(2), ratio * PICKER_PULL_REACH, r8arg);
            int dv = FX_DivS32(ret << 0xc, sPickerScene->totalPoints);
            sPickerSprites->sprites[1]->alpha = dv * PICKER_ALPHA_MAX;
            if (dv >= FX32_ONE) {
                s16 c = gPickerAllSnappedFrames[0];
                if (c < 0) {
                    gPickerAllSnappedFrames[0] = 0;
                    MenuSound_Play(MENU_SOUND_FACE_SUCK_TRG);
                } else {
                    gPickerAllSnappedFrames[0] = c + 1;
                    if (gPickerAllSnappedFrames[0] >= PICKER_INTRO_SNAPPED_FRAMES) {
                        done = 1;
                    }
                }
                MenuSound_UpdateModulationLoop(gPickerAllSnappedFrames[0], 1);
            } else {
                MenuSound_UpdateModulationLoop(t, 0);
            }
        }
        break;
    }
    case PICKER_INTRO_SWELL: {
        int a = FX32_ONE;
        int b = FX32_ONE;
        if (t == 0) {
            sPickerSprites->slideProgress = FX32_ONE;
        }
        if (t <= PICKER_INTRO_SWELL_FRAMES) {
            int ratio, m, mc, r2c, ease1, ease2, term, sinval;
            int idx;
            short tblval;
            ratio = ProgressRatio(t, PICKER_INTRO_SLIDE_FRAMES);
            ease1 = (int)(((s64)ratio * (FX32_CONST(2) - ratio)) >> 0xc);
            m = FX_ModS32(t, PICKER_INTRO_SHAKE_PERIOD);
            /* ProgressRatio(m, 6), spelled out for the same reason. */
            if (m <= 0) {
                mc = 0;
            } else if (m >= PICKER_INTRO_SHAKE_PERIOD) {
                mc = FX32_ONE;
            } else {
                mc = FX_DivS32(m << 0xc, PICKER_INTRO_SHAKE_PERIOD);
            }
            r2c = RangeRatio(t, PICKER_INTRO_SHAKE_START, PICKER_INTRO_SHAKE_END);
            ease2 = (int)(((s64)r2c * (FX32_CONST(2) - r2c)) >> 0xc);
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
            sPickerScene->springSet = PICKER_SPRINGS_WOBBLE;
        } else {
            int v;
            v = RangeRatio(t, PICKER_INTRO_SWELL_FRAMES, PICKER_INTRO_SWELL_END);
            a -= v;
            b -= v;
            if (t == PICKER_INTRO_SWELL_SOUND_FRAME) {
                MenuSound_Play(MENU_SOUND_FACE_SMALLDOWN);
            }
            sPickerScene->springSet = PICKER_SPRINGS_INTRO_SETTLE;
            sPickerSprites->sprites[1]->alpha = v * PICKER_ALPHA_MAX;
            if (v >= FX32_ONE) {
                done = 1;
            }
        }
        Picker_ScaleLinkDirs(s, a, b);
        PickerScene_UpdatePicker();
        break;
    }
    }
    return done;
}

void PickerScene_StartDrawing(void) {
    Picker_ResetPoints(sPickerScene->picker);
    sPickerScene->awaitingTap = 1;
    sPickerScene->tweenOut[1] = FX32_ONE;
    sPickerScene->tweens[0]->to = FX32_CONST(0.5);
    sPickerScene->tweenOut[0] = sPickerScene->tweens[0]->to;
    sPickerScene->restartCount += 1;
    sPickerScene->states[PICKER_MACHINE_DISPLAY]->requestedState = DISPLAY_SHOW;
}

int PickerScene_UpdateDrawing(void) {
    Ov007PickerScene *mgr = sPickerScene;
    int r6 = 0;
    int r5;
    Ov007Touch *r4 = gMenuWork->touch;

    if (mgr->awaitingTap != 0 && r4->cur.touch != 0 && r4->prev.touch == 0 &&
        r4->releasedFrames >= 1 && InputLock_IsSet(0) == 0) {
        sPickerScene->awaitingTap = 0;
        Picker_Clear(sPickerScene->picker, 0);
        sPickerScene->strokeCount = 0;
    }
    {
        Ov007PickerScene *m = sPickerScene;
        Ov007StrokePath *o = m->picker->path;
        if (o->pointCount == 0)
            m->strokeTime = 0;
        else
            m->strokeTime += FX32_ONE;
    }
    if (InputLock_IsSet(0) == 0) {
        Ov007PickerScene *r3 = sPickerScene;
        int st = r3->states[PICKER_MACHINE_DISPLAY]->currentState;
        if (st != DISPLAY_UNDO && st != DISPLAY_REDO && r3->awaitingTap == 0) {
            if (r4->cur.touch != 0) {
                unsigned int cnt;
                Ov007StrokePath *o;
                int flag;
                int x;
                int y;
                o = ((Ov007PickerScene *)r3)->picker->path;
                r5 = 0;
                flag = 0;
                cnt = o->pointCount;
                x = r4->cur.x;
                y = r4->cur.y;
                if (cnt >= STROKE_SEGMENT_POINTS) { /* the last segment of the stroke */
                    int idx = cnt - STROKE_SEGMENT_POINTS;
                    int dy = o->yCoords[idx] >> 12;
                    int moveY = r4->deltaY;
                    int dx = (o->xCoords[idx] >> 12) - x;
                    int dd = r4->deltaX * r4->deltaX + moveY * moveY;
                    int dd2;
                    dy -= y;
                    dd2 = dx * dx + dy * dy;
                    if (dd >= STROKE_MIN_MOVE_SQ && dd2 <= STROKE_DUPLICATE_DIST_SQ)
                        flag = 1;
                }
                if (flag == 0) {
                    r5 = Picker_AppendPoint(((Ov007PickerScene *)r3)->picker, x, y,
                                             ((Ov007PickerScene *)r3)->strokeTime >> 12);
                    MenuSound_UpdateSpeedLoop(r4->deltaX, r4->deltaY);
                } else {
                    Ov007Touch *obj = gMenuWork->touch;
                    ((u32 *)obj)[PICKER_TOUCH_FLAGS_WORD] = obj->flags | PICKER_TOUCH_FORCE_UP;
                }
                if (r5 == PICKER_APPEND_FULL) {
                    Picker_CommitStroke(sPickerScene->picker);
                    sPickerScene->strokeTime = 0;
                    r6 = 1;
                } else if (r5 == PICKER_APPEND_CLIPPED) {
                    Ov007Touch *obj = gMenuWork->touch;
                    obj->countdown = 0;
                }
            } else if (r4->cur.touch == 0) {
                Ov007Touch *obj = gMenuWork->touch;
                if (obj->releasedFrames == 1) {
                    int res = Picker_CommitStroke(((Ov007PickerScene *)r3)->picker);
                    if (res != 0) {
                        Ov007PickerScene *s;
                        if (res == PICKER_COMMIT_FULL)
                            r6 = 1;
                        s = sPickerScene;
                        s->strokeCount = s->picker->groupCount;
                        sPickerScene->strokeTime = 0;
                        obj = gMenuWork->touch;
                        ((u32 *)obj)[PICKER_TOUCH_FLAGS_WORD] = obj->flags | PICKER_TOUCH_FORCE_UP;
                    }
                }
            }
        }
    }
    PickerScene_HandleDrawingKeys();
    return r6;
}

int PickerScene_FadeToEdit(void) {
    Ov007PickerSprites *base = sPickerSprites;
    Ov007Sprite *p1 = base->sprites[0];
    Ov007Sprite *p2 = base->sprites[1];
    s32 *addr4 = &p2->alpha;
    s32 *addr1 = &p1->alpha;

    if (*addr1 < FX32_CONST(31)) {
        Ov007PickerScene *c = sPickerScene;
        if (c->states[PICKER_MACHINE_DISPLAY]->currentState == DISPLAY_SHOW) {
            *addr1 = FX32_CONST(PICKER_ALPHA_MAX);
        }
    } else {
        *addr4 -= FX32_ONE; /* one alpha unit a frame */
        if (*addr4 <= 0) {
            *addr4 = 0;
        }
    }

    sPickerScene->tweenOut[1] = FX_DivS32(*addr4, PICKER_ALPHA_MAX);

    return *addr4 == 0;
}

/* Commits a stroke still being drawn, settles the picker, clears the
 * requests on states[2] and [3] and presets idleFrames to its 0xf0 limit. */
void PickerScene_BeginEdit(void) {
    if (sPickerScene->picker->path->pointCount != 0) {
        Picker_CommitStroke(sPickerScene->picker);
    }
    Picker_GetCenter(sPickerScene->picker, &sPickerScene->picker->pos);
    Picker_RebuildLinks(sPickerScene->picker);
    sPickerScene->picker->UpdateClampBounds();

    sPickerScene->idleFrames = 0;
    sPickerScene->states[PICKER_MACHINE_SCALE_ANIM]->requestedState = 0;
    sPickerScene->states[PICKER_MACHINE_MOVE_ANIM]->requestedState = 0;
    sPickerScene->idleFrames = PICKER_IDLE_FRAMES;
    sPickerSprites->slideProgress = FX32_ONE;
}

void PickerScene_UpdateEdit(void) {
    Ov007Picker *r5 = sPickerScene->picker;
    Ov007Touch *r4 = gMenuWork->touch;
    VecFx32 v;

    PickerScene_HandleEditKeys();

    if (r4->cur.touch != 0 && r4->heldFrames >= 1 && InputLock_IsSet(0) == 0) {
        Ov007Camera *camera;
        sPickerScene->springSet = PICKER_SPRINGS_DEFAULT;
        camera = gMenuWork->cameras[0];
        Camera_Unproject(camera, r4->cur.x << 12, r4->cur.y << 12, -camera->distance, &v);
        if (r4->heldFrames == 1) {
            int s;
            Picker_Grab(r5, &v, 0);
            s = MENU_SOUND_FACE_GRAB;
            /* every third restart, the grab plays the next of the three star-bound sounds */
            if (FX_ModS32(sPickerScene->restartCount, GRAB_BOUND_EVERY) == GRAB_BOUND_EVERY - 1) {
                switch (FX_ModS32(sPickerScene->restartCount, GRAB_BOUND_EVERY * GRAB_BOUND_SOUNDS)) {
                case GRAB_BOUND_EVERY - 1:
                    s = MENU_SOUND_STAR_BOUND_0;
                    break;
                case GRAB_BOUND_EVERY * 2 - 1:
                    s = MENU_SOUND_STAR_BOUND_1;
                    break;
                case GRAB_BOUND_EVERY * GRAB_BOUND_SOUNDS - 1:
                    s = MENU_SOUND_STAR_BOUND_2;
                    break;
                }
            }
            MenuSound_Play(s);
        }
    } else if (r4->releasedFrames == 0) {
        u32 t = r4->heldFrames;
        if (t <= GRAB_TAP_FRAMES) {
            PickerScene_SetDeform(PICKER_DEFORM_RESET, 0, 0);
        } else if (sPickerScene->picker->hitGroup != -1) {
            int f;
            Ov007Picker *picker;
            if ((int)t <= GRAB_TAP_FRAMES)
                f = 0;
            else if ((int)t >= GRAB_BLEND_FULL_FRAMES)
                f = FX32_ONE;
            else
                f = FX_DivS32((t - GRAB_TAP_FRAMES) << 12, GRAB_BLEND_FULL_FRAMES - GRAB_TAP_FRAMES);
            picker = sPickerScene->picker;
            if (picker->groupCount >= PICKER_MIN_REST_GROUPS)
                Picker_MeasureRestLinks(picker, picker->hitGroup, 2); /* measure with the other strokes' rest */
            Picker_MeasureBlendedLinks(sPickerScene->picker, sPickerScene->picker->hitGroup, f);
        }
        r5->hitIndex = -1;
        r5->hitGroup = r5->hitIndex;
        r5->hitOffset.z = 0;
        r5->hitOffset.y = r5->hitOffset.z;
        r5->hitOffset.x = r5->hitOffset.y;
    }

    Picker_MoveGrab(r5, &v);

    if (r4->cur.touch != 0 || gMenuWork->pad->keys != 0) {
        sPickerScene->idleFrames = 0;
    } else {
        sPickerScene->idleFrames++;
    }
}

extern "C" void PickerScene_Create(int mode, int drawingIndex) {
    int centerY, size, spriteMode, startAlpha;
    int i;
    Ov007Sprite *sprite;
    Ov007Sprite *itemSprite;
    Ov007Sprite *bar;

    if (sPickerScene != 0)
        return;

    sPickerScene = (Ov007PickerScene *)MenuMem_Alloc(0, sizeof(Ov007PickerScene));
    sPickerSprites = (Ov007PickerSprites *)MenuMem_Alloc(0, sizeof(Ov007PickerSprites));

    sPickerScene->picker =
        Picker_Create(PICKER_MAX_GROUPS, PICKER_MAX_POINTS, PICKER_PATH_CAPACITY, gMenuWork->cameras[0], (void *)&gPickerParams,
                            (void *)gPickerSpringSets);

    sPickerScene->states[PICKER_MACHINE_MAIN] = (Ov007MenuState *)MenuState_Create(0);
    sPickerScene->states[PICKER_MACHINE_DISPLAY] = (Ov007MenuState *)MenuState_Create(-1);
    sPickerScene->states[PICKER_MACHINE_SCALE_ANIM] = (Ov007MenuState *)MenuState_Create(0);
    sPickerScene->states[PICKER_MACHINE_MOVE_ANIM] = (Ov007MenuState *)MenuState_Create(0);

    sPickerScene->springSet = PICKER_SPRINGS_DEFAULT;
    sPickerScene->introVariant = 0;
    sPickerScene->idleFrames = 0;
    sPickerScene->restartCount = 0;
    sPickerScene->strokeCount = 0;
    sPickerScene->replayFrames = 0;

    sPickerScene->tweens[0] = Tween_Create(&sPickerScene->tweenOut[0]);
    sPickerScene->tweens[1] = Tween_Create(&sPickerScene->tweenOut[1]);

    startAlpha = 0;
    centerY = FX32_CONST(96);
    size = PICKER_BOARD_SIZE;
    spriteMode = 1;

    for (i = 0; i < 2; i++) {
        sPickerSprites->sprites[i] = Sprite_Create(spriteMode);
        sprite = sPickerSprites->sprites[i];

        if (i == 0) {
            sprite->frames[0] = gMenuWork->textures[PICKER_TEXTURE_BOARD];
            sprite->depth = 0xfffcdf01; /* the sprite's depth (negative: in front) */
            sprite->polygonId = PICKER_POLY_BOARD;
        } else {
            sprite->frames[0] = gMenuWork->textures[PICKER_TEXTURE_TRACE];
            sprite->depth = -FX32_CONST(50);
            sprite->polygonId = PICKER_POLY_TRACE;
        }

        sprite->repeatV = PICKER_BOARD_REPEAT;
        sprite->repeatU = sprite->repeatV;
        sprite->screenX = FX32_CONST(128);
        sprite->screenY = centerY;
        sprite->width = (s16)size;
        sprite->height = (s16)size;
        sprite->alpha = startAlpha;

        Sprite_SizeForCamera(sprite, gMenuWork->cameras[1]);
        Sprite_PlaceInWorld(sprite, gMenuWork->cameras[1]);
    }

    sPickerSprites->sprites[2] = Sprite_Create(1);
    bar = sPickerSprites->sprites[2];
    bar->width = PICKER_BAR_WIDTH;
    bar->height = PICKER_BAR_HEIGHT;
    bar->cornerColors[3] = 0x7f8a;
    bar->cornerColors[0] = bar->cornerColors[3];
    bar->cornerColors[2] = 0x6e02;
    bar->cornerColors[1] = bar->cornerColors[2];
    bar->drawFlags = bar->drawFlags | SPRITE_DRAW_CORNER_COLORS;
    bar->polygonId = PICKER_POLY_BAR;

    sPickerSprites->sprites[3] = Sprite_Create(1);
    bar = sPickerSprites->sprites[3];
    bar->width = PICKER_BAR_WIDTH;
    bar->height = PICKER_BAR_HEIGHT;
    bar->color = 0x294a;
    bar->alpha = FX32_CONST(5);
    bar->drawFlags = bar->drawFlags | SPRITE_DRAW_PLAIN;
    bar->polygonId = PICKER_POLY_BAR_BACK;

    itemSprite = gMenuWork->itemViews[PICKER_POINT_ITEM]->sprite;
    sPickerSprites->sprites[2]->depth = itemSprite->depth - 0x10;
    sPickerSprites->sprites[3]->depth = itemSprite->depth - 0xff;

    Sprite_SizeForCamera(sPickerSprites->sprites[2], gMenuWork->cameras[1]);
    Sprite_SizeForCamera(sPickerSprites->sprites[3], gMenuWork->cameras[1]);

    sPickerScene->strokeTime = 0;
    sPickerScene->tweens[0]->to = FX32_CONST(0.5);
    sPickerScene->tweenOut[0] = sPickerScene->tweens[0]->to;

    if (mode != 0) {
        if (mode == 1) {
            sPickerScene->awaitingTap = 0;
            sPickerScene->tweenOut[1] = 0;
            sPickerScene->states[PICKER_MACHINE_DISPLAY]->requestedState = 0;
        }
    } else {
        sPickerScene->awaitingTap = 1;
        sPickerScene->tweenOut[1] = FX32_ONE;
        sPickerScene->states[PICKER_MACHINE_DISPLAY]->requestedState = DISPLAY_FADE_IN;
    }

    if (mode != 1)
        return;

    Portrait_LoadNextDrawing(drawingIndex);
}

extern "C" void PickerScene_Destroy(void) {
    int i;

    if (sPickerScene == 0)
        return;

    Picker_Destroy(sPickerScene->picker);
    MenuState_Free(sPickerScene->states[PICKER_MACHINE_MAIN]);
    MenuState_Free(sPickerScene->states[PICKER_MACHINE_DISPLAY]);
    MenuState_Free(sPickerScene->states[PICKER_MACHINE_SCALE_ANIM]);
    MenuState_Free(sPickerScene->states[PICKER_MACHINE_MOVE_ANIM]);
    Tween_Free(sPickerScene->tweens[0]);
    Tween_Free(sPickerScene->tweens[1]);

    for (i = 0; i < 2; i++)
        Sprite_Destroy(sPickerSprites->sprites[i]);

    Sprite_Destroy(sPickerSprites->sprites[2]);
    Sprite_Destroy(sPickerSprites->sprites[3]);
    MenuMem_Free(sPickerScene);
    sPickerScene = 0;
    MenuMem_Free(sPickerSprites);
    sPickerSprites = 0;
}

extern "C" void PickerScene_Update(void) {
    Ov007MenuState *p;
    short st;
    int ticks;

    MenuState_Update(sPickerScene->states[PICKER_MACHINE_MAIN]);
    p = sPickerScene->states[PICKER_MACHINE_MAIN];
    st = p->currentState;
    ticks = p->stateTicks;
    switch (st) {
    case MAIN_INTRO:
        if (PickerScene_UpdateIntro(ticks)) {
            sPickerScene->states[PICKER_MACHINE_MAIN]->requestedState = MAIN_DRAW;
        }
        break;

    case MAIN_DRAW:
        if (ticks == 0) {
            PickerScene_StartDrawing();
        }
        if (PickerScene_UpdateDrawing()) {
            sPickerScene->states[PICKER_MACHINE_MAIN]->requestedState = MAIN_DRAWN;
        }
        break;

    case MAIN_FADE_TO_EDIT:
        if (ticks == 0) {
            PickerScene_BeginEdit();
            sPickerScene->states[PICKER_MACHINE_DISPLAY]->requestedState = DISPLAY_UNDIM;
        } else if (PickerScene_FadeToEdit() != 0) {
            sPickerScene->states[PICKER_MACHINE_MAIN]->requestedState = MAIN_EDIT;
            sPickerScene->states[PICKER_MACHINE_DISPLAY]->requestedState = DISPLAY_IDLE;
        }

    case MAIN_EDIT:
        PickerScene_UpdateEdit();
        PickerScene_UpdatePicker();
        break;
    }
}

/* Runs the states[1] display machine and draws the picker. */
void PickerScene_UpdateDisplay(void) {
    int r7;
    Ov007Picker *r6;
    int r5;
    int r4;
    short st;
    int t;
    r6 = sPickerScene->picker;
    MenuState_Update(sPickerScene->states[PICKER_MACHINE_DISPLAY]);
    r4 = sPickerScene->states[PICKER_MACHINE_DISPLAY]->stateTicks;
    Tween_Update(sPickerScene->tweens[0]);
    Tween_Update(sPickerScene->tweens[1]);
    sPickerScene->totalPoints = Picker_CountPoints(sPickerScene->picker);
    r5 = Color_Blend(sPickerScene->tweenOut[1], 0, GX_RGB(8, 15, 22));
    t = sPickerScene->tweenOut[0];
    if (t >= FX32_ONE) {
        r7 = PICKER_BRIGHTNESS_LIGHT;
    } else if (t <= 0) {
        r7 = PICKER_BRIGHTNESS_DARK;
    } else {
        r7 = (int)(((long long)(FX32_ONE - t) * PICKER_BRIGHTNESS_DARK + (long long)t * PICKER_BRIGHTNESS_LIGHT) >> 12);
    }
    st = sPickerScene->states[PICKER_MACHINE_DISPLAY]->currentState;
    switch (st) {
    case DISPLAY_REPLAY:
    case DISPLAY_REPLAY_AGAIN:
        if ((sPickerScene->states[PICKER_MACHINE_DISPLAY]->stateTicks) == 0) {
            Ov007Picker *a0 = sPickerScene->picker;
            a0->limitGroup = 0;
            a0->limitIndex = 0;
            sPickerScene->strokeTime = 0;
            sPickerScene->totalStrokeTime = Picker_SumProgress(sPickerScene->picker);
            sPickerSprites->slideProgress = 0;
        }
        {
            int b = PickerScene_UpdateReplay(
                (int)(((sPickerScene->states[PICKER_MACHINE_DISPLAY]->currentState) == DISPLAY_REPLAY) ? ((char *)0) : ((char *)1)));
            Picker_DrawToLimit(r6, r7, r5, PICKER_ALPHA_MAX);
            if (b == 0) {
                return;
            }
        }
        sPickerScene->awaitingTap = 0;
        sPickerScene->states[PICKER_MACHINE_DISPLAY]->requestedState = DISPLAY_IDLE;
        return;
    case DISPLAY_FADE_IN:
        if (r4 == 0) {
            sPickerSprites->sprites[0]->alpha = 0;
            sPickerSprites->sprites[1]->alpha = 0;
            sPickerSprites->slideProgress = FX32_ONE;
        }
        {
            int q;
            q = ProgressRatio(r4, PICKER_FADE_IN_FRAMES);
            sPickerSprites->sprites[1]->alpha = q * PICKER_BAR_ALPHA_STEP;
            if (q < FX32_ONE) {
                return;
            }
        }
        sPickerScene->states[PICKER_MACHINE_DISPLAY]->requestedState = DISPLAY_SHOW;
        return;
    case DISPLAY_DIM:
    case DISPLAY_UNDIM:
    case DISPLAY_SHOW: {
        int *p = &sPickerSprites->sprites[1]->alpha;
        if (st == DISPLAY_UNDIM) {
            *p += FX32_ONE; /* fades in one alpha unit a frame */
            if ((*p) >= FX32_CONST(31)) {
                *p = FX32_CONST(PICKER_ALPHA_MAX);
                sPickerSprites->sprites[0]->alpha = FX32_CONST(31);
                sPickerScene->states[PICKER_MACHINE_DISPLAY]->requestedState = DISPLAY_SHOW;
            }
        } else if (st == DISPLAY_DIM) {
            if (r4 == 0) {
                sPickerSprites->sprites[0]->alpha = 0;
            }
            *p -= FX32_ONE; /* fades down one alpha unit a frame */
            if ((*p) <= FX32_CONST(12)) {
                *p = FX32_CONST(12); /* the dimmed trace's alpha */
                sPickerScene->states[PICKER_MACHINE_DISPLAY]->requestedState = DISPLAY_SHOW;
            }
        }
        if ((sPickerScene->awaitingTap) != 0) {
            return;
        }
        Picker_DrawAll(r6, r7, r5, PICKER_ALPHA_MAX, 1);
        return;
    }
    case DISPLAY_UNDO:
    case DISPLAY_REDO: {
        int r8v;
        int sb;
        int q;
        if (st == DISPLAY_UNDO) {
            r8v = r6->groupCount;
        } else {
            r8v = (r6->groupCount) - 1;
        }
        q = ProgressRatio(r4, PICKER_UNDO_FLASH_FRAMES);
        if ((sPickerScene->states[PICKER_MACHINE_DISPLAY]->currentState) == DISPLAY_UNDO) {
            q = FX32_ONE - q;
        }
        sb = (q * PICKER_ALPHA_MAX) >> 0xc;
        if (sb <= 0) {
            sb = 1;
        }
        Picker_DrawHighlighted(r6, r7, r5, PICKER_ALPHA_MAX, r8v, Color_Blend(q, GX_RGB(31, 6, 6), r5), sb);
        if (r4 < PICKER_UNDO_FLASH_FRAMES) {
            return;
        }
        sPickerScene->states[PICKER_MACHINE_DISPLAY]->requestedState = DISPLAY_SHOW;
        {
            Ov007Touch *o = gMenuWork->touch;
            /* the read through a const view is load-bearing: `o->flags |= 1`
             * builds 4 bytes longer */
            o->flags = ((const Ov007Touch *)o)->flags | 1;
        }
        return;
    }
    case DISPLAY_IDLE:
        if ((sPickerScene->awaitingTap) != 0) {
            sPickerScene->states[DISPLAY_REPLAY_AGAIN]->requestedState = DISPLAY_REPLAY_AGAIN;
            return;
        }
        Picker_DrawAll(r6, r7, r5, PICKER_ALPHA_MAX, 1);
        return;
    }
}

/* Places and draws the scene's sprites and the point-budget bar for `camera`. */
void PickerScene_DrawSprites(Ov007Camera *camera) {
    int v;
    int mode;
    int d;
    Ov007Sprite *b;
    int other;
    int scale;
    Ov007Sprite *p_c;
    Ov007Sprite *p_10;
    Ov007ItemView *p5;
    int f8;
    Ov007Picker *inner;
    Ov007Item *node;
    Ov007MenuState *ps;
    int flag;
    int f14;
    int sh;
    v = sPickerSprites->slideProgress;
    if (v <= FX32_ONE) {
        sPickerSprites->sprites[1]->screenX = FX32_CONST(128);
        b = sPickerSprites->sprites[1];
        b->screenY = FX32_CONST(96);
        mode = sPickerScene->introVariant;
        switch (mode) {
        case PICKER_INTRO_SLIDE_X:
            b = sPickerSprites->sprites[1];
            b->screenX += (FX32_ONE - v) << 8;
            break;
        case PICKER_INTRO_SLIDE_Y:
            d = FX32_ONE - v;
            b = sPickerSprites->sprites[1];
            b->screenY += (-d) << 8;
            break;
        }
        Sprite_PlaceInWorld(sPickerSprites->sprites[1], gMenuWork->cameras[1]);
    }
    Sprite_Draw(sPickerSprites->sprites[0]);
    Sprite_Draw(sPickerSprites->sprites[1]);

    {
        Ov007PickerScene *c;
        Ov007Work *g;
        f8 = (int)sPickerSprites;
        /* Kept (#821 r21). The ROM loads the scene pointer before the work
           pointer; the volatile reads are what hold that order. Plain sPickerScene
           and gMenuWork reads into c and g (in any order around the sprite read),
           direct sPickerScene->/gMenuWork->/sPickerSprites-> spellings with or without scene and
           sprite locals, and the sprite reads first all schedule the work
           chain ahead of the scene: 16 to 20 of 120 words wrong. */
        /* Kept (#821 r79): inline GetScene()/GetWork() accessors, for both reads, either one,
           or as initialisers, are 16 to 20 words off. */
        c = *((Ov007PickerScene *volatile *)&sPickerScene);
        g = *((Ov007Work *volatile *)&gMenuWork);
        flag = c->awaitingTap;
        p5 = g->itemViews[PICKER_POINT_ITEM];
        inner = c->picker;
        node = p5->item;
        ps = node->state;
        p_c = ((Ov007PickerSprites *)f8)->sprites[2];
        p_10 = ((Ov007PickerSprites *)f8)->sprites[3];
        f8 = inner->groupCount;
        sh = ps->currentState;
        f14 = inner->totalPoints;
        if (flag) {
            f8 = 0;
            f14 = f8;
        }
    }

    if (sh == 1) {
        return;
    }
    scale = FX_DivS32(f14 << 12, PICKER_POINT_BUDGET);
    other = FX_DivS32(f8 << 12, PICKER_GROUP_BUDGET);
    if (scale <= other) {
        scale = other;
    }
    p_c->screenX = p5->item->posX + ((p_c->width * scale) / 2);
    p_c->screenY = p5->item->posY;
    p_c->scaleX = FX32_CONST(1.0) - scale;
    p_10->screenX = p5->item->posX;
    p_10->screenY = p5->item->posY;
    Sprite_PlaceInWorld(p_c, camera);
    Sprite_PlaceInWorld(p_10, camera);
    Sprite_Draw(p_c);
    Sprite_Draw(p_10);
}

int PickerScene_IsIdle(void) {
    Ov007PickerScene *p = sPickerScene;
    return p->idleFrames >= PICKER_IDLE_FRAMES;
}

/* Getters for the rest of the menu. */
int PickerScene_IsAwaitingTap(void) {
    return sPickerScene->awaitingTap;
}

extern "C" Ov007MenuState *PickerScene_GetMainState(void) {
    return sPickerScene->states[PICKER_MACHINE_MAIN];
}

extern "C" Ov007MenuState *PickerScene_GetDisplayState(void) {
    return sPickerScene->states[PICKER_MACHINE_DISPLAY];
}

Ov007MenuState *PickerScene_GetScaleAnimState(void) {
    return sPickerScene->states[PICKER_MACHINE_SCALE_ANIM];
}

Ov007MenuState *PickerScene_GetMoveAnimState(void) {
    return sPickerScene->states[PICKER_MACHINE_MOVE_ANIM];
}

extern const u16 gPickerScaleAnimPeriods[6] = {
    1, 160, 200, 60, 180, 1,
};
extern const Ov007PickerParams gPickerParams = {FX32_ONE,     0x64, 0x4, 0x40,
                                                      0xffffffff, 0x0,  0x8, 0x333};
extern const unsigned char gPickerSpringSets[168] = {
    0xe8, 0x3, 0x0, 0x0, 0x2c, 0x1, 0x0, 0x0, 0x8,  0x0, 0x0, 0x0, 0x4,  0x0, 0x0, 0x0,
    0xe8, 0x3, 0x0, 0x0, 0x32, 0x0, 0x0, 0x0, 0x64, 0x0, 0x0, 0x0, 0xa,  0x0, 0x0, 0x0,
    0x5,  0x0, 0x0, 0x0, 0x1,  0x0, 0x0, 0x0, 0x64, 0x0, 0x0, 0x0, 0xa,  0x0, 0x0, 0x0,
    0xe8, 0x3, 0x0, 0x0, 0x2c, 0x1, 0x0, 0x0, 0x64, 0x0, 0x0, 0x0, 0x1,  0x0, 0x0, 0x0,
    0xe8, 0x3, 0x0, 0x0, 0x2c, 0x1, 0x0, 0x0, 0xe8, 0x3, 0x0, 0x0, 0x2c, 0x1, 0x0, 0x0,
    0xe8, 0x3, 0x0, 0x0, 0xa,  0x0, 0x0, 0x0, 0xe8, 0x3, 0x0, 0x0, 0x2c, 0x1, 0x0, 0x0,
    0x64, 0x0, 0x0, 0x0, 0xa,  0x0, 0x0, 0x0, 0x64, 0x0, 0x0, 0x0, 0xa,  0x0, 0x0, 0x0,
    0x64, 0x0, 0x0, 0x0, 0xa,  0x0, 0x0, 0x0, 0x0,  0x0, 0x0, 0x0, 0x0,  0x0, 0x0, 0x0,
    0x64, 0x0, 0x0, 0x0, 0xa,  0x0, 0x0, 0x0, 0x0,  0x0, 0x0, 0x0, 0x0,  0x0, 0x0, 0x0,
    0x0,  0x0, 0x0, 0x0, 0x0,  0x0, 0x0, 0x0, 0x0,  0x0, 0x0, 0x0, 0x0,  0x0, 0x0, 0x0,
    0x0,  0x0, 0x0, 0x0, 0x0,  0x0, 0x0, 0x0,
};
