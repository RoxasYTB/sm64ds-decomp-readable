#ifndef CAPTUREEFFECT_H
#define CAPTUREEFFECT_H
#define CAPTURE_EFFECT_NONE     0
#define CAPTURE_EFFECT_SURROUND 1 /* CaptureEffect_ApplySurround */
#define CAPTURE_EFFECT_ECHO     2 /* CaptureEffect_ApplyEcho */
#define CAPTURE_ECHO_LENGTH     24 /* CaptureEffectWork.echo */
/* MusicTrackFades modes, by sequence. */
#define MUSIC_TRACK_MODE_WATER_BASE   0 /* NCS_BGM_WATER: tracks 0-1 only */
#define MUSIC_TRACK_MODE_WATER_SILENT 1
#define MUSIC_TRACK_MODE_WATER_FULL   2
#define MUSIC_TRACK_MODE_OBAKE_ON     3 /* NCS_BGM_OBAKE: tracks 4-6 */
#define MUSIC_TRACK_MODE_OBAKE_OFF    4
#define MUSIC_TRACK_MODE_DUNGEON_ALT  5 /* NCS_BGM_DUNGEON: track 8 instead of 3 */
#define MUSIC_TRACK_MODE_DUNGEON_MAIN 6

/* The sound-capture effect at gCaptureEffect. CaptureEffect_Start starts the
 * capture with CaptureEffect_Callback as its callback and &gCaptureEffect as the
 * callback's argument; CaptureEffect_SetKind switches the kind. On each captured
 * buffer CaptureEffect_Callback runs the optional user callback, then the built-in
 * effect for kind: 0 none, 1 the stereo widener CaptureEffect_ApplySurround, 2 the
 * cross-echo CaptureEffect_ApplyEcho. Both effects keep their state in work, which
 * is cleared (0xc0 bytes) whenever the kind changes. Plain C types: some
 * users do not include types.h. */

/* The capture callback's shape: left and right buffers, length in bytes,
 * format, then the argument. */
typedef void (*CaptureEffectCallback)(void *, void *, unsigned int, int, int);

/* One entry of the cross-echo's delay line. */
typedef struct EchoChan {
    int l; /* 0x0 */
    int r; /* 0x4 */
} EchoChan;

typedef union CaptureEffectWork {
    int history[2];    /* kind 1: the previous buffer's last two L-R differences */
    EchoChan echo[24]; /* kind 2: the 24-sample delay line */
} CaptureEffectWork;

typedef char CaptureEffectWork_size_must_be_0xc0[sizeof(CaptureEffectWork) == 0xc0 ? 1 : -1];

typedef struct CaptureEffect {
    int kind;                 /* 0x00 -- 0 none, 1 CaptureEffect_ApplySurround, 2 CaptureEffect_ApplyEcho */
    CaptureEffectCallback fn; /* 0x04 -- the user callback, run first when set */
    int arg;                  /* 0x08 -- its last argument */
    CaptureEffectWork work;   /* 0x0c */
} CaptureEffect;

typedef char CaptureEffect_size_must_be_0xcc[sizeof(CaptureEffect) == 0xcc ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif
extern CaptureEffect gCaptureEffect;

void CaptureEffect_Callback(short *, short *, unsigned int, int, CaptureEffect *);
void CaptureEffect_ApplySurround(short *, short *, unsigned int, CaptureEffect *);
void CaptureEffect_ApplyEcho(short *, short *, unsigned int, CaptureEffect *);
#ifdef __cplusplus
}
#endif

#endif
