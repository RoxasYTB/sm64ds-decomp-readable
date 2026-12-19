//cpp
/* Music track-volume ramps and the sound-capture effect helpers. mwccarm
 * emits the bodies in reverse, so the capture startup function comes first. */
#include "types.h"
#include "nnsys/snd/player.h"
#include "nitro/os/cache.h"
#include "nitro/os/system.h"
#include "nitro/mi/memory.h"
#include "nitro/snd/interface.h"
#include "CaptureEffect.h"
#include "sound_data.h"

#define SURROUND_CARRY 2  /* samples carried between calls (carry[]) */
#define ECHO_DELAY_LINE 24 /* EchoChan echo[24] in CaptureEffect.h */


#define CAPTURE_SAMPLE_MIN (-0x8000) /* the lowest 16-bit PCM sample */
#define CAPTURE_SAMPLE_MAX 0x7fff    /* the highest */

#define CAPTURE_SURROUND_DECAY 0x3000
#define CAPTURE_SAMPLE_RATE    32000

/* Dynamic music: two track groups per sequence ramp to and from silence. */
#define NUM_MUSIC_TRACK_FADES  2
#define MUSIC_TRACK_VOLUME_MAX 0x7f000 /* 0x7f, Q12 */
#define WATER_TRACKS_BASE   0x0003
#define WATER_TRACKS_EXTRA  0x3ffc
#define OBAKE_TRACKS        0x0070
#define DUNGEON_TRACKS_MAIN 0x0008
#define DUNGEON_TRACKS_ALT  0x0100

extern "C" int NNS_SndCaptureStartEffect(void *buffer, unsigned int size, int format, int rate,
                                         int interval, void *callback, void *arg);

u16 sTrackFadeTracks[NUM_MUSIC_TRACK_FADES];
int sTrackFadeSteps[NUM_MUSIC_TRACK_FADES];
int sTrackFadeTargets[NUM_MUSIC_TRACK_FADES];
int sTrackFadeVolumes[NUM_MUSIC_TRACK_FADES];
CaptureEffect gCaptureEffect;

extern "C" void CaptureEffect_Start(void *buffer, int size, int mode) {
    volatile unsigned short fill = 0;
    MI_CpuFill16(&gCaptureEffect.work, fill, sizeof(gCaptureEffect.work));
    gCaptureEffect.kind = mode;
    if (mode == CAPTURE_EFFECT_SURROUND)
        SNDi_SetSurroundDecay(CAPTURE_SURROUND_DECAY);
    NNS_SndCaptureStartEffect(buffer, size, 0, CAPTURE_SAMPLE_RATE, 2, (void *)CaptureEffect_Callback, &gCaptureEffect);
}

void CaptureEffect_SetKind(int kind) {
    int current = gCaptureEffect.kind;
    volatile unsigned short fill;
    OSIntrMode savedIRQ;
    if (kind == current)
        return;
    if (current == CAPTURE_EFFECT_SURROUND) {
        SNDi_SetSurroundDecay(0);
    }
    savedIRQ = OS_DisableInterrupts();
    fill = 0;
    MI_CpuFill16(&gCaptureEffect.work, fill, sizeof(gCaptureEffect.work));
    gCaptureEffect.kind = kind;
    OS_RestoreInterrupts(savedIRQ);
    if (kind == CAPTURE_EFFECT_SURROUND) {
        SNDi_SetSurroundDecay(CAPTURE_SURROUND_DECAY);
    }
}

extern "C" void CaptureEffect_Callback(s16 *left, s16 *right, unsigned int len, int format,
                              CaptureEffect *ctx) {
    if (ctx->fn)
        ctx->fn(left, right, len, format, ctx->arg);
    switch (ctx->kind) {
    case CAPTURE_EFFECT_NONE:
        return;
    case CAPTURE_EFFECT_SURROUND:
        CaptureEffect_ApplySurround(left, right, len, ctx);
        return;
    case CAPTURE_EFFECT_ECHO:
        CaptureEffect_ApplyEcho(left, right, len, ctx);
        return;
    }
}

extern "C" void CaptureEffect_ApplySurround(s16 *left, s16 *right, unsigned int len, CaptureEffect *ctx) {
    s16 carry[2];
    int n = len >> 1;
    int i;

    for (i = 0; i < 2; i++) {
        int idx = i + n - SURROUND_CARRY;
        int d = left[idx] - right[idx];
        if (d < CAPTURE_SAMPLE_MIN)
            d = CAPTURE_SAMPLE_MIN;
        else if (d >= (CAPTURE_SAMPLE_MAX + 1))
            d = CAPTURE_SAMPLE_MAX;
        carry[i] = d;
    }

    for (i = n - 1; i >= SURROUND_CARRY; i--) {
        int d = left[i - SURROUND_CARRY] - right[i - SURROUND_CARRY];
        if (d >= 0) {
            int hi = d + left[i];
            left[i] = (hi < (CAPTURE_SAMPLE_MAX + 1)) ? (s16)hi : CAPTURE_SAMPLE_MAX;
            {
                int lo = right[i] - d;
                right[i] = (lo >= CAPTURE_SAMPLE_MIN) ? (s16)lo : CAPTURE_SAMPLE_MIN;
            }
        } else {
            int lo = d + left[i];
            left[i] = (lo >= CAPTURE_SAMPLE_MIN) ? (s16)lo : CAPTURE_SAMPLE_MIN;
            {
                int hi = right[i] - d;
                right[i] = (hi < (CAPTURE_SAMPLE_MAX + 1)) ? (s16)hi : CAPTURE_SAMPLE_MAX;
            }
        }
    }

    for (i = 1; i >= 0; i--) {
        int v = left[i] + ctx->work.history[i];
        if (v < CAPTURE_SAMPLE_MIN)
            v = CAPTURE_SAMPLE_MIN;
        else if (v >= (CAPTURE_SAMPLE_MAX + 1))
            v = CAPTURE_SAMPLE_MAX;
        left[i] = v;
        {
            int w = right[i] - ctx->work.history[i];
            if (w < CAPTURE_SAMPLE_MIN)
                w = CAPTURE_SAMPLE_MIN;
            else if (w >= (CAPTURE_SAMPLE_MAX + 1))
                w = CAPTURE_SAMPLE_MAX;
            right[i] = w;
        }
    }

    for (i = 0; i < 2; i++) {
        ctx->work.history[i] = carry[i];
    }

    DC_FlushRange(left, len);
    DC_FlushRange(right, len);
}

extern "C" void CaptureEffect_ApplyEcho(s16 *p0, s16 *p1, u32 len, CaptureEffect *st) {
    int n = len >> 1;
    int j;
    int pos = 0;
    int rem;
    int shift;
    int i;

    while (n > pos + CAPTURE_ECHO_LENGTH) {
        for (j = 0; j < CAPTURE_ECHO_LENGTH; j++) {
            int idx = j + pos;
            int v0 = p0[idx] + st->work.echo[j].l;
            int v1 = p1[idx] + st->work.echo[j].r;
            int s0 = v0;
            int s1;
            if (v0 < CAPTURE_SAMPLE_MIN) {
                s0 = CAPTURE_SAMPLE_MIN;
            } else if (v0 >= (CAPTURE_SAMPLE_MAX + 1)) {
                s0 = CAPTURE_SAMPLE_MAX;
            }
            p0[idx] = s0;
            s1 = v1;
            if (v1 < CAPTURE_SAMPLE_MIN) {
                s1 = CAPTURE_SAMPLE_MIN;
            } else if (v1 >= (CAPTURE_SAMPLE_MAX + 1)) {
                s1 = CAPTURE_SAMPLE_MAX;
            }
            p1[idx] = s1;
            st->work.echo[j].l = (v1 + 1) >> 2;
            st->work.echo[j].r = (v0 + 1) >> 2;
        }
        pos += CAPTURE_ECHO_LENGTH;
    }

    rem = n - pos;
    for (n = 0; n < rem; n++) {
        int idx = n + pos;
        int v0 = p0[idx] + st->work.echo[n].l;
        int v1 = p1[idx] + st->work.echo[n].r;
        if (v0 < CAPTURE_SAMPLE_MIN) {
            v0 = CAPTURE_SAMPLE_MIN;
        } else if (v0 >= (CAPTURE_SAMPLE_MAX + 1)) {
            v0 = CAPTURE_SAMPLE_MAX;
        }
        p0[idx] = v0;
        if (v1 < CAPTURE_SAMPLE_MIN) {
            v1 = CAPTURE_SAMPLE_MIN;
        } else if (v1 >= (CAPTURE_SAMPLE_MAX + 1)) {
            v1 = CAPTURE_SAMPLE_MAX;
        }
        p1[idx] = v1;
    }

    shift = 24 - rem;
    for (i = 0; i < shift; i++) {
        st->work.echo[i].l = st->work.echo[i + rem].l;
        st->work.echo[i].r = st->work.echo[i + rem].r;
    }

    for (i = 0; i < rem; i++) {
        int idx = i + pos;
        int dst = i + ECHO_DELAY_LINE - rem;
        st->work.echo[dst].l = (p1[idx] + 1) >> 2;
        st->work.echo[dst].r = (p0[idx] + 1) >> 2;
    }

    DC_FlushRange(p0, len);
    DC_FlushRange(p1, len);
}

extern "C" void MusicTrackFades_Reset(void) {
    sTrackFadeVolumes[0] = MUSIC_TRACK_VOLUME_MAX;
    sTrackFadeTargets[0] = MUSIC_TRACK_VOLUME_MAX;
    sTrackFadeSteps[0] = 0;
    sTrackFadeVolumes[1] = MUSIC_TRACK_VOLUME_MAX;
    sTrackFadeTargets[1] = MUSIC_TRACK_VOLUME_MAX;
    sTrackFadeSteps[1] = 0;
}

extern const int sTrackFadeStepMode4;
extern const int sTrackFadeStepModes5And6;
extern const int sTrackFadeStepMode2;
extern const int sTrackFadeStepModes0And1;
extern const int sTrackFadeStepMode3;

extern "C" void MusicTrackFades_FadeToMode(NNSSndHandle *a, int mode) {
    NNSSndSeqPlayer *p;
    int id;

    if (a == 0)
        return;
    p = a->player;
    if (p == 0)
        return;

    id = p->seqNo;

    if (mode == MUSIC_TRACK_MODE_WATER_BASE) {
        if (id != NCS_BGM_WATER)
            return;
        sTrackFadeTargets[0] = MUSIC_TRACK_VOLUME_MAX;
        sTrackFadeSteps[0] = sTrackFadeStepModes0And1;
        sTrackFadeTracks[0] = WATER_TRACKS_BASE;
        sTrackFadeTargets[1] = 0;
        sTrackFadeSteps[1] = -sTrackFadeStepModes0And1;
        sTrackFadeTracks[1] = WATER_TRACKS_EXTRA;
    } else if (mode == MUSIC_TRACK_MODE_WATER_SILENT) {
        if (id != NCS_BGM_WATER)
            return;
        sTrackFadeTargets[0] = 0;
        sTrackFadeSteps[0] = -sTrackFadeStepModes0And1;
        sTrackFadeTracks[0] = WATER_TRACKS_BASE;
        sTrackFadeTargets[1] = 0;
        sTrackFadeSteps[1] = -sTrackFadeStepModes0And1;
        sTrackFadeTracks[1] = WATER_TRACKS_EXTRA;
    } else if (mode == MUSIC_TRACK_MODE_WATER_FULL) {
        if (id != NCS_BGM_WATER)
            return;
        sTrackFadeTargets[0] = MUSIC_TRACK_VOLUME_MAX;
        sTrackFadeSteps[0] = sTrackFadeStepMode2;
        sTrackFadeTracks[0] = WATER_TRACKS_BASE;
        sTrackFadeTargets[1] = MUSIC_TRACK_VOLUME_MAX;
        sTrackFadeSteps[1] = sTrackFadeStepMode2;
        sTrackFadeTracks[1] = WATER_TRACKS_EXTRA;
    } else if (mode == MUSIC_TRACK_MODE_OBAKE_ON) {
        if (id != NCS_BGM_OBAKE)
            return;
        sTrackFadeTargets[0] = MUSIC_TRACK_VOLUME_MAX;
        sTrackFadeSteps[0] = sTrackFadeStepMode3;
        sTrackFadeTracks[0] = OBAKE_TRACKS;
    } else if (mode == MUSIC_TRACK_MODE_OBAKE_OFF) {
        if (id != NCS_BGM_OBAKE)
            return;
        sTrackFadeTargets[0] = 0;
        sTrackFadeSteps[0] = -sTrackFadeStepMode4;
        sTrackFadeTracks[0] = OBAKE_TRACKS;
    } else if (mode == MUSIC_TRACK_MODE_DUNGEON_ALT) {
        if (id != NCS_BGM_DUNGEON)
            return;
        sTrackFadeTargets[0] = 0;
        sTrackFadeSteps[0] = -sTrackFadeStepModes5And6;
        sTrackFadeTracks[0] = DUNGEON_TRACKS_MAIN;
        sTrackFadeTargets[1] = MUSIC_TRACK_VOLUME_MAX;
        sTrackFadeSteps[1] = sTrackFadeStepModes5And6;
        sTrackFadeTracks[1] = DUNGEON_TRACKS_ALT;
    } else {
        if (mode != MUSIC_TRACK_MODE_DUNGEON_MAIN)
            return;
        if (id != NCS_BGM_DUNGEON)
            return;
        sTrackFadeTargets[0] = MUSIC_TRACK_VOLUME_MAX;
        sTrackFadeSteps[0] = sTrackFadeStepModes5And6;
        sTrackFadeTracks[0] = DUNGEON_TRACKS_MAIN;
        sTrackFadeTargets[1] = 0;
        sTrackFadeSteps[1] = -sTrackFadeStepModes5And6;
        sTrackFadeTracks[1] = DUNGEON_TRACKS_ALT;
    }
}

/* The per-track volume deltas, one constant per ramp above. */
const int sTrackFadeStepMode4 = 0x1451;
const int sTrackFadeStepModes5And6 = 0x1451;
const int sTrackFadeStepMode2 = 0x0a28;
const int sTrackFadeStepModes0And1 = 0x1451;
const int sTrackFadeStepMode3 = 0xcb33;

extern "C" void MusicTrackFades_SetMode(NNSSndHandle *a, int mode) {
    int i;
    int id;
    NNSSndSeqPlayer *p;

    if (a == 0)
        return;
    p = a->player;
    if (p == 0)
        return;

    id = p->seqNo;

    if (mode == MUSIC_TRACK_MODE_WATER_BASE) {
        if (id != NCS_BGM_WATER)
            return;
        sTrackFadeVolumes[0] = MUSIC_TRACK_VOLUME_MAX;
        sTrackFadeSteps[0] = 0;
        sTrackFadeTracks[0] = WATER_TRACKS_BASE;
        sTrackFadeVolumes[1] = 0;
        sTrackFadeSteps[1] = 0;
        sTrackFadeTracks[1] = WATER_TRACKS_EXTRA;
    } else if (mode == MUSIC_TRACK_MODE_WATER_SILENT) {
        if (id != NCS_BGM_WATER)
            return;
        sTrackFadeVolumes[0] = 0;
        sTrackFadeSteps[0] = 0;
        sTrackFadeTracks[0] = WATER_TRACKS_BASE;
        sTrackFadeVolumes[1] = 0;
        sTrackFadeSteps[1] = 0;
        sTrackFadeTracks[1] = WATER_TRACKS_EXTRA;
    } else if (mode == MUSIC_TRACK_MODE_WATER_FULL) {
        if (id != NCS_BGM_WATER)
            return;
        sTrackFadeVolumes[0] = MUSIC_TRACK_VOLUME_MAX;
        sTrackFadeSteps[0] = 0;
        sTrackFadeTracks[0] = WATER_TRACKS_BASE;
        sTrackFadeVolumes[1] = MUSIC_TRACK_VOLUME_MAX;
        sTrackFadeSteps[1] = 0;
        sTrackFadeTracks[1] = WATER_TRACKS_EXTRA;
    } else if (mode == MUSIC_TRACK_MODE_OBAKE_ON) {
        if (id != NCS_BGM_OBAKE)
            return;
        sTrackFadeVolumes[0] = MUSIC_TRACK_VOLUME_MAX;
        sTrackFadeSteps[0] = 0;
        sTrackFadeTracks[0] = OBAKE_TRACKS;
        sTrackFadeSteps[1] = 0;
        sTrackFadeTracks[1] = 0;
    } else if (mode == MUSIC_TRACK_MODE_OBAKE_OFF) {
        if (id != NCS_BGM_OBAKE)
            return;
        sTrackFadeVolumes[0] = 0;
        sTrackFadeSteps[0] = 0;
        sTrackFadeTracks[0] = OBAKE_TRACKS;
        sTrackFadeSteps[1] = 0;
        sTrackFadeTracks[1] = 0;
    } else if (mode == MUSIC_TRACK_MODE_DUNGEON_ALT) {
        if (id != NCS_BGM_DUNGEON)
            return;
        sTrackFadeVolumes[0] = 0;
        sTrackFadeSteps[0] = 0;
        sTrackFadeTracks[0] = DUNGEON_TRACKS_MAIN;
        sTrackFadeVolumes[1] = MUSIC_TRACK_VOLUME_MAX;
        sTrackFadeSteps[1] = 0;
        sTrackFadeTracks[1] = DUNGEON_TRACKS_ALT;
    } else {
        if (mode != MUSIC_TRACK_MODE_DUNGEON_MAIN)
            return;
        if (id != NCS_BGM_DUNGEON)
            return;
        sTrackFadeVolumes[0] = MUSIC_TRACK_VOLUME_MAX;
        sTrackFadeSteps[0] = 0;
        sTrackFadeTracks[0] = DUNGEON_TRACKS_MAIN;
        sTrackFadeVolumes[1] = 0;
        sTrackFadeSteps[1] = 0;
        sTrackFadeTracks[1] = DUNGEON_TRACKS_ALT;
    }

    for (i = 0; i < NUM_MUSIC_TRACK_FADES; i++) {
        if (sTrackFadeVolumes[i] < 0)
            sTrackFadeVolumes[i] = 0;
        else if (sTrackFadeVolumes[i] > MUSIC_TRACK_VOLUME_MAX)
            sTrackFadeVolumes[i] = MUSIC_TRACK_VOLUME_MAX;
        NNS_SndPlayerSetTrackVolume(a, sTrackFadeTracks[i], sTrackFadeVolumes[i] >> 12);
        if (sTrackFadeVolumes[i] == 0)
            NNS_SndPlayerSetTrackMute(a, sTrackFadeTracks[i], 1);
    }
}

void MusicTrackFades_Update(NNSSndHandle *c) {
    s32 t[4]; // t[0] 0, t[1] MUSIC_TRACK_VOLUME_MAX, t[2] and t[3] 0
    s32 i;
    s32 a;
    s32 e;
    s32 w;
    s32 flag;

    if (c == 0) {
        return;
    }
    if (c->player == 0) {
        return;
    }

    t[0] = 0;
    t[1] = MUSIC_TRACK_VOLUME_MAX;
    t[2] = 0;
    t[3] = 0;

    for (i = 0; i < NUM_MUSIC_TRACK_FADES; i++) {
        flag = 0;
        a = sTrackFadeSteps[i];
        if (a > 0) {
            e = sTrackFadeVolumes[i];
            if (e == 0) {
                flag = 1;
            }
            sTrackFadeVolumes[i] = sTrackFadeVolumes[i] + a;
            if (sTrackFadeVolumes[i] >= sTrackFadeTargets[i]) {
                sTrackFadeVolumes[i] = sTrackFadeTargets[i];
                sTrackFadeSteps[i] = t[0];
            }
        } else if (a < 0) {
            sTrackFadeVolumes[i] = sTrackFadeVolumes[i] + a;
            if (sTrackFadeVolumes[i] <= sTrackFadeTargets[i]) {
                sTrackFadeVolumes[i] = sTrackFadeTargets[i];
                sTrackFadeSteps[i] = 0;
            }
        } else {
            continue;
        }

        w = sTrackFadeVolumes[i];
        if (w > MUSIC_TRACK_VOLUME_MAX) {
            sTrackFadeVolumes[i] = t[1];
        } else if (w < 0) {
            sTrackFadeVolumes[i] = t[2];
            NNS_SndPlayerSetTrackMute(c, sTrackFadeTracks[i], 1);
        }
        if (flag != 0) {
            NNS_SndPlayerSetTrackMute(c, sTrackFadeTracks[i], t[3]);
        }
        NNS_SndPlayerSetTrackVolume(c, sTrackFadeTracks[i], sTrackFadeVolumes[i] >> 12);
    }
}
