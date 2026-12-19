#ifndef CAPTUREEFFECT_H
#define CAPTUREEFFECT_H
#define CAPTURE_EFFECT_NONE     0
#define CAPTURE_EFFECT_SURROUND 1
#define CAPTURE_EFFECT_ECHO     2
#define CAPTURE_ECHO_LENGTH     24
#define MUSIC_TRACK_MODE_WATER_BASE   0
#define MUSIC_TRACK_MODE_WATER_SILENT 1
#define MUSIC_TRACK_MODE_WATER_FULL   2
#define MUSIC_TRACK_MODE_OBAKE_ON     3
#define MUSIC_TRACK_MODE_OBAKE_OFF    4
#define MUSIC_TRACK_MODE_DUNGEON_ALT  5
#define MUSIC_TRACK_MODE_DUNGEON_MAIN 6

typedef void (*CaptureEffectCallback)(void *, void *, unsigned int, int, int);

typedef struct EchoChan {
    int l;
    int r;
} EchoChan;

typedef union CaptureEffectWork {
    int history[2];
    EchoChan echo[24];
} CaptureEffectWork;

typedef char CaptureEffectWork_size_must_be_0xc0[sizeof(CaptureEffectWork) == 0xc0 ? 1 : -1];

typedef struct CaptureEffect {
    int kind;
    CaptureEffectCallback fn;
    int arg;
    CaptureEffectWork work;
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
