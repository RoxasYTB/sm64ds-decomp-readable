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

typedef void (*CaptureEffectCallback)(void*, void*, unsigned int, int, int);

typedef struct EchoChannel {
    int l;
    int r;
} EchoChannel;

typedef union AudioCaptureWork {
    int history[2];
    EchoChannel echo[24];
} AudioCaptureWork;

typedef char CaptureEffectWorkSizeMustBe0xc0[sizeof(AudioCaptureWork) == 0xc0 ? 1 : -1];

typedef struct AudioCaptureEffect {
    int kind;
    CaptureEffectCallback fn;
    int arg;
    AudioCaptureWork work;
} AudioCaptureEffect;

typedef char CaptureEffectSizeMustBe0xcc[sizeof(AudioCaptureEffect) == 0xcc ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif
extern AudioCaptureEffect g_capture_effect;

void capture_effect_callback(short*, short*, unsigned int, int, AudioCaptureEffect*);
void capture_effect_apply_surround(short*, short*, unsigned int, AudioCaptureEffect*);
void capture_effect_apply_echo(short*, short*, unsigned int, AudioCaptureEffect*);
#ifdef __cplusplus
}
#endif

#endif
