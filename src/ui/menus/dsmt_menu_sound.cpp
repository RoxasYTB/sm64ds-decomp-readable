//cpp
/* dsmt_menu_sound -- ov007 unit: 11 functions, .text only.
 *
 * The title menu's sound module. ov007 is the title and file-select menu
 * program that dScDSMT_c hosts; outside dScDSMT_c it has no ROM RTTI or
 * vtable, so no class name is claimed; the file is named after
 * its module.
 *
 * What the code does. The module owns 0x39 sound handles,
 * gMenuSoundHandles[0..0x38], one per entry of the sound-id table
 * gMenuSoundSeqIds, and four request flags, gMenuSoundLoopRequests[0..3],
 * for the looping sounds on handles 0x35..0x38. MenuSound_Create (called
 * from the init dispatcher, StartMenu) takes the handles from the
 * "sound" heap and the flags from the "sound request" heap;
 * MenuSound_Destroy (called from Menu_Shutdown, which tears every
 * menu module down) stops and releases them. MenuSound_StartSeq plays one
 * sound on its own handle and MenuSound_Play is the out-of-module
 * entry to it: a tail-call veneer the rest of the menu calls. A looping
 * sound is kept alive by MenuSound_KeepLoop, which starts it if it is not
 * playing and sets its request flag; MenuSound_UpdateLoops (called from
 * Menu_Update) stops every loop that was not requested since its
 * last run and clears the flags. MenuSound_UpdateSpeedLoop, MenuSound_UpdateModulationLoop and
 * MenuSound_UpdateTempoLoop keep loops 0x35, 0x36 and 0x37 alive and set their parameters
 * from their callers' values. MenuSound_Stop stops one sound and
 * MenuSound_StopAll stops all of them, with the caller's fade argument.
 *
 * Edges: every function here touches this module's bss block
 * (gSpeedLoopLoudFrames up to sParticleSprites) or calls one that does, and nothing outside the
 * range touches it. The previous function, MenuGfx_ResetVram, is one of
 * the init dispatcher's own helpers and touches none of it; the next one,
 * ParticleSprites_Update, belongs to the module whose bss block starts at
 * sParticleSprites.
 *
 * Emission order: mwccarm 2004/b56 emits one .text section per function in
 * the reverse of source order, so the highest-address function is written
 * first here and the functions come out in ROM order.
 *
 */
#include "types.h"
#include "nitro/fx/fx.h"
#include "nnsys/snd/player.h"
#include "nitro/fx/fx_cp.h"
#include "math/ProgressRatio.h"
#include "Ov007MenuMem.h"
#include "menu_sound_ids.h"
#include "sound_data.h"

/* NNS_SndPlayerSet* arguments. */
#define MENU_SOUND_ALL_TRACKS     0xf  /* track mask: tracks 0-3 */
#define MENU_SOUND_MAX_VOLUME     0x7f
#define MENU_SOUND_STOP_FADE      5    /* frames MenuSound_Destroy fades each sound out over */
#define MENU_SOUND_TEMPO_NORMAL   0x100 /* tempo ratio 1.0 */

/* The speed loop reads the Q12 length of the smoothed (dx, dy) as a speed. */
#define SPEEDLOOP_SMOOTH_WEIGHT   1000 /* Q12 weight of the new sample in the smoothing */
#define SPEEDLOOP_QUIET_SPEED     5000 /* at or below: silent, pitch at its lowest */
#define SPEEDLOOP_LOUD_SPEED      7000 /* at or above: full loudness */
#define SPEEDLOOP_PITCH_MAX_SPEED FX32_CONST(5) /* at or above: pitch at its highest */
#define SPEEDLOOP_PITCH_DROP      0x300 /* pitch drop at rest, 768 = one octave in 1/64 semitones */
#define SPEEDLOOP_HOLD_FRAMES     3     /* frames the loud/quiet verdict must hold before it flips */

/* The modulation loop's ramps, in frames. */
#define MODLOOP_DEPTH_RAMP_FRAMES 180
#define MODLOOP_SPEED_RAMP_FRAMES 120
#define MODLOOP_FADE_OUT_FRAMES   30
#define MODLOOP_DEPTH_MAX         0x7f
#define MODLOOP_SPEED_RANGE       0x23
#define MODLOOP_SPEED_MIN         5

extern "C" void NNS_SndHandleReleaseSeq(NNSSndHandle *);
extern "C" void NNS_SndHandleInit(NNSSndHandle *);
extern "C" void NNS_SndPlayerStopSeq(NNSSndHandle *, int);
extern "C" int NNS_SndArcPlayerStartSeqArc(void *, unsigned int, int);

extern int gMenuSoundSeqIds[];
extern char gMenuSoundHeapName[]; /* "sound" */
extern char gMenuSoundRequestHeapName[]; /* "sound request" */
int gSpeedLoopLoudFrames;
int gSpeedLoopQuietFrames;
int gSpeedLoopUpdateCount;
int gSpeedLoopInputY;
int gSpeedLoopInputX;
int *gMenuSoundLoopRequests;
NNSSndHandle *gMenuSoundHandles;

/* Starts sound idx on its own handle. */
int MenuSound_StartSeq(int idx) {
    NNS_SndHandleInit(&gMenuSoundHandles[idx]);
    return NNS_SndArcPlayerStartSeqArc(&gMenuSoundHandles[idx], NCS_SEQARC_SYSTEM, gMenuSoundSeqIds[idx]);
}

void MenuSound_Create(void) {
    int i;
    int j;

    gMenuSoundHandles = (NNSSndHandle *)MenuMem_Alloc(gMenuSoundHeapName, MENU_SOUND_COUNT * sizeof(NNSSndHandle));
    gMenuSoundLoopRequests = (int *)MenuMem_Alloc(gMenuSoundRequestHeapName, MENU_SOUND_LOOP_COUNT * sizeof(int));

    for (i = 0; i < MENU_SOUND_COUNT; i++)
        NNS_SndHandleInit(&gMenuSoundHandles[i]);

    for (j = 0; j < MENU_SOUND_LOOP_COUNT; j++)
        gMenuSoundLoopRequests[j] = 0;
}

void MenuSound_Destroy(void) {
    int i;
    for (i = 0; i < MENU_SOUND_COUNT; i++) {
        if (gMenuSoundHandles[i].player != 0) {
            NNS_SndPlayerStopSeq(&gMenuSoundHandles[i], MENU_SOUND_STOP_FADE);
        }
        NNS_SndHandleReleaseSeq(&gMenuSoundHandles[i]);
    }
    if (gMenuSoundLoopRequests != 0) {
        MenuMem_Free(gMenuSoundLoopRequests);
        gMenuSoundLoopRequests = 0;
    }
    if (gMenuSoundHandles != 0) {
        MenuMem_Free(gMenuSoundHandles);
        gMenuSoundHandles = 0;
    }
}

int *MenuSound_UpdateLoops(void) {
    int *arr;
    int i;
    int sound;
    for (i = 0; i < MENU_SOUND_LOOP_COUNT; i++) {
        sound = i + MENU_SOUND_FIRST_LOOP;
        if (gMenuSoundLoopRequests[i] == 0) {
            if (gMenuSoundHandles[sound].player != 0) {
                NNS_SndPlayerStopSeq(&gMenuSoundHandles[sound], 1);
                /* Never true (i is a loop index, 0..3): the reset of
                 * MenuSound_UpdateSpeedLoop's smoothed input looks meant for
                 * sound 0x35. The ROM keeps the test; without it MenuSound_UpdateLoops
                 * does not match. */
                if (i == MENU_SOUND_TITLE_DRAWLINE) {
                    gSpeedLoopInputX = 0;
                    gSpeedLoopInputY = 0;
                    gSpeedLoopUpdateCount = 0;
                }
            }
        }
        arr = gMenuSoundLoopRequests;
        arr[i] = 0;
    }
    return arr;
}

/* Tail-call veneer: ldr ip, [pc]; bx ip; .word MenuSound_StartSeq. */
extern "C" int MenuSound_Play(int idx) {
    return MenuSound_StartSeq(idx);
}

/* Stops sound idx if it is playing. */
void MenuSound_Stop(int idx, int arg) {
    if (gMenuSoundHandles[idx].player == 0)
        return;
    NNS_SndPlayerStopSeq(&gMenuSoundHandles[idx], arg);
}

/* Keeps looping sound idx (0x35..0x38) alive this frame: starts it if idle and sets its request flag. */
void MenuSound_KeepLoop(int idx) {
    if (gMenuSoundHandles[idx].player == 0) {
        MenuSound_StartSeq(idx);
    }
    gMenuSoundLoopRequests[idx - MENU_SOUND_FIRST_LOOP] = 1;
}

/* Q12 lerp: from at t = 0, to at t = 0x1000. */
static inline int BlendFx(int from, int to, int t) {
    return (int)(((s64)(FX32_CONST(1.0) - t) * from + (s64)t * to) >> 12);
}

/* Loop 0x35: volume and pitch follow the smoothed speed of (dx, dy). */
void MenuSound_UpdateSpeedLoop(int dx, int dy) {
    int x = BlendFx(gSpeedLoopInputX, dx << 12, SPEEDLOOP_SMOOTH_WEIGHT);
    int y = BlendFx(gSpeedLoopInputY, dy << 12, SPEEDLOOP_SMOOTH_WEIGHT);
    int lengthSq;
    int speed;
    int loudness;
    int active;
    NNSSndHandle *handle;
    int volume;
    int t;

    gSpeedLoopInputY = y;
    lengthSq = FX_MUL(x, x) + FX_MUL(y, y);
    gSpeedLoopInputX = x;

    speed = FX_Sqrt(lengthSq);

    if (speed <= SPEEDLOOP_QUIET_SPEED) {
        loudness = 0;
    } else if (speed >= SPEEDLOOP_LOUD_SPEED) {
        loudness = FX32_CONST(1.0);
    } else {
        loudness = FX_Div(speed - SPEEDLOOP_QUIET_SPEED, SPEEDLOOP_LOUD_SPEED - SPEEDLOOP_QUIET_SPEED);
    }

    if (gMenuSoundHandles[MENU_SOUND_TITLE_DRAWLINE].player == 0) {
        gSpeedLoopQuietFrames = 0;
        gSpeedLoopLoudFrames = 0;
    }

    active = (loudness >= FX32_CONST(0.5)) ? FX32_CONST(1.0) : 0;

    if (active > 0) {
        gSpeedLoopLoudFrames = gSpeedLoopLoudFrames + 1;
    } else {
        gSpeedLoopQuietFrames = gSpeedLoopQuietFrames + 1;
    }

    if (gSpeedLoopLoudFrames > SPEEDLOOP_HOLD_FRAMES) {
        gSpeedLoopLoudFrames = SPEEDLOOP_HOLD_FRAMES;
        gSpeedLoopQuietFrames = 0;
        active = FX32_CONST(1.0);
    } else if (gSpeedLoopQuietFrames > SPEEDLOOP_HOLD_FRAMES) {
        active = 0;
        gSpeedLoopQuietFrames = SPEEDLOOP_HOLD_FRAMES;
        gSpeedLoopLoudFrames = 0;
    }

    volume = (active * MENU_SOUND_MAX_VOLUME) >> 12;

    if (speed <= SPEEDLOOP_QUIET_SPEED) {
        t = 0;
    } else if (speed >= SPEEDLOOP_PITCH_MAX_SPEED) {
        t = FX32_CONST(1.0);
    } else {
        t = FX_Div(speed - SPEEDLOOP_QUIET_SPEED, SPEEDLOOP_PITCH_MAX_SPEED - SPEEDLOOP_QUIET_SPEED);
    }

    handle = &gMenuSoundHandles[MENU_SOUND_TITLE_DRAWLINE];
    MenuSound_KeepLoop(MENU_SOUND_TITLE_DRAWLINE);
    NNS_SndPlayerSetVolume(handle, volume);
    NNS_SndPlayerSetTrackPitch(handle, MENU_SOUND_ALL_TRACKS, -(((FX32_CONST(1.0) - t) * SPEEDLOOP_PITCH_DROP) >> 12));

    gSpeedLoopUpdateCount = gSpeedLoopUpdateCount + 1;
}

static inline int scale_div(int v, int range, int scale) {
    int q;
    q = ProgressRatio(v, range);
    return (q * scale) >> 12;
}

/* Loop 0x36: modulation depth and speed ramp up over `frames`, or down when fading out. */
void MenuSound_UpdateModulationLoop(int frames, int fadingOut) {
    NNSSndHandle *handle = &gMenuSoundHandles[MENU_SOUND_FACE_SUCK_LV];
    int depth, speed;

    if (fadingOut == 0) {
        depth = scale_div(frames, MODLOOP_DEPTH_RAMP_FRAMES, MODLOOP_DEPTH_MAX);
        speed = scale_div(frames, MODLOOP_SPEED_RAMP_FRAMES, MODLOOP_SPEED_RANGE) + MODLOOP_SPEED_MIN;
    } else {
        int left = MODLOOP_FADE_OUT_FRAMES - frames;
        depth = scale_div(left, MODLOOP_FADE_OUT_FRAMES, MODLOOP_DEPTH_MAX);
        speed = scale_div(left, MODLOOP_FADE_OUT_FRAMES, MODLOOP_SPEED_RANGE) + MODLOOP_SPEED_MIN;
        if (frames == 0) {
            NNS_SndPlayerMoveVolume(handle, 0, MODLOOP_FADE_OUT_FRAMES);
        }
    }
    MenuSound_KeepLoop(MENU_SOUND_FACE_SUCK_LV);
    NNS_SndPlayerSetTrackModDepth(handle, MENU_SOUND_ALL_TRACKS, depth);
    NNS_SndPlayerSetTrackModSpeed(handle, MENU_SOUND_ALL_TRACKS, speed);
}

/* Loop 0x37: tempo ratio and pitch shift with v. */
void MenuSound_UpdateTempoLoop(int v) {
    NNSSndHandle *handle = &gMenuSoundHandles[MENU_SOUND_FACE_REV_LV];
    MenuSound_KeepLoop(MENU_SOUND_FACE_REV_LV);
    int shift = (v << 8) >> 12;
    NNS_SndPlayerSetTempoRatio(handle, shift + MENU_SOUND_TEMPO_NORMAL);
    NNS_SndPlayerSetTrackPitch(handle, MENU_SOUND_ALL_TRACKS, shift);
}

/* Stops every playing sound with the given fade. */
extern "C" void MenuSound_StopAll(int arg) {
    int i;
    for (i = 0; i < MENU_SOUND_COUNT; i++) {
        if (gMenuSoundHandles[i].player != 0) {
            NNS_SndPlayerStopSeq(&gMenuSoundHandles[i], arg);
        }
    }
}

int gMenuSoundSeqIds[MENU_SOUND_COUNT] = {
    105, 104, 106, 107, 108, 277, 35,  118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 14,
    117, 98,  99,  100, 101, 102, 103, 30,  147, 145, 146, 135, 144, 136, 137, 138, 139, 142, 143,
    111, 112, 113, 148, 149, 129, 130, 131, 132, 133, 109, 110, 114, 115, 116, 97,  134, 140, 141,
};
char gMenuSoundHeapName[] = {'s', 'o', 'u', 'n', 'd', 0};
char gMenuSoundRequestHeapName[] = {'s', 'o', 'u', 'n', 'd', ' ', 'r', 'e',
                              'q', 'u', 'e', 's', 't', 0,   0,   0};
