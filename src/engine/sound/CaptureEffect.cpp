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

extern "C" int NNS_SndCaptureStartEffect(void *buffer, unsigned int size, int format, int rate,
                                         int interval, void *callback, void *arg);

u16 sTrackFadeTracks[2];
int sTrackFadeSteps[2];
int sTrackFadeTargets[2];
int sTrackFadeVolumes[2];
CaptureEffect gCaptureEffect;

extern "C" void CaptureEffect_Start(void *buffer, int size, int mode) {
    volatile unsigned short fill = 0;
    MI_CpuFill16(&gCaptureEffect.work, fill, sizeof(gCaptureEffect.work));
    gCaptureEffect.kind = mode;
    if (mode == 1)
        SNDi_SetSurroundDecay(0x3000);
    NNS_SndCaptureStartEffect(buffer, size, 0, 32000, 2, (void *)CaptureEffect_Callback, &gCaptureEffect);
}

void CaptureEffect_SetKind(int kind) {
    int current = gCaptureEffect.kind;
    volatile unsigned short fill;
    OSIntrMode savedIRQ;
    if (kind == current)
        return;
    if (current == 1) {
        SNDi_SetSurroundDecay(0);
    }
    savedIRQ = OS_DisableInterrupts();
    fill = 0;
    MI_CpuFill16(&gCaptureEffect.work, fill, sizeof(gCaptureEffect.work));
    gCaptureEffect.kind = kind;
    OS_RestoreInterrupts(savedIRQ);
    if (kind == 1) {
        SNDi_SetSurroundDecay(0x3000);
    }
}

extern "C" void CaptureEffect_Callback(s16 *left, s16 *right, unsigned int len, int format,
                              CaptureEffect *ctx) {
    if (ctx->fn)
        ctx->fn(left, right, len, format, ctx->arg);
    switch (ctx->kind) {
    case 0:
        return;
    case 1:
        CaptureEffect_ApplySurround(left, right, len, ctx);
        return;
    case 2:
        CaptureEffect_ApplyEcho(left, right, len, ctx);
        return;
    }
}

extern "C" void CaptureEffect_ApplySurround(s16 *left, s16 *right, unsigned int len, CaptureEffect *ctx) {
    s16 carry[2];
    int n = len >> 1;
    int i;

    for (i = 0; i < 2; i++) {
        int idx = i + n - 2;
        int d = left[idx] - right[idx];
        if (d < -0x8000)
            d = -0x8000;
        else if (d >= 0x8000)
            d = 0x7fff;
        carry[i] = d;
    }

    for (i = n - 1; i >= 2; i--) {
        int d = left[i - 2] - right[i - 2];
        if (d >= 0) {
            int hi = d + left[i];
            left[i] = (hi < 0x8000) ? (s16)hi : 0x7fff;
            {
                int lo = right[i] - d;
                right[i] = (lo >= -0x8000) ? (s16)lo : -0x8000;
            }
        } else {
            int lo = d + left[i];
            left[i] = (lo >= -0x8000) ? (s16)lo : -0x8000;
            {
                int hi = right[i] - d;
                right[i] = (hi < 0x8000) ? (s16)hi : 0x7fff;
            }
        }
    }

    for (i = 1; i >= 0; i--) {
        int v = left[i] + ctx->work.history[i];
        if (v < -0x8000)
            v = -0x8000;
        else if (v >= 0x8000)
            v = 0x7fff;
        left[i] = v;
        {
            int w = right[i] - ctx->work.history[i];
            if (w < -0x8000)
                w = -0x8000;
            else if (w >= 0x8000)
                w = 0x7fff;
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

    while (n > pos + 24) {
        for (j = 0; j < 24; j++) {
            int idx = j + pos;
            int v0 = p0[idx] + st->work.echo[j].l;
            int v1 = p1[idx] + st->work.echo[j].r;
            int s0 = v0;
            int s1;
            if (v0 < -0x8000) {
                s0 = -0x8000;
            } else if (v0 >= 0x8000) {
                s0 = 0x7fff;
            }
            p0[idx] = s0;
            s1 = v1;
            if (v1 < -0x8000) {
                s1 = -0x8000;
            } else if (v1 >= 0x8000) {
                s1 = 0x7fff;
            }
            p1[idx] = s1;
            st->work.echo[j].l = (v1 + 1) >> 2;
            st->work.echo[j].r = (v0 + 1) >> 2;
        }
        pos += 24;
    }

    rem = n - pos;
    for (n = 0; n < rem; n++) {
        int idx = n + pos;
        int v0 = p0[idx] + st->work.echo[n].l;
        int v1 = p1[idx] + st->work.echo[n].r;
        if (v0 < -0x8000) {
            v0 = -0x8000;
        } else if (v0 >= 0x8000) {
            v0 = 0x7fff;
        }
        p0[idx] = v0;
        if (v1 < -0x8000) {
            v1 = -0x8000;
        } else if (v1 >= 0x8000) {
            v1 = 0x7fff;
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
        int dst = i + 24 - rem;
        st->work.echo[dst].l = (p1[idx] + 1) >> 2;
        st->work.echo[dst].r = (p0[idx] + 1) >> 2;
    }

    DC_FlushRange(p0, len);
    DC_FlushRange(p1, len);
}

extern "C" void MusicTrackFades_Reset(void) {
    sTrackFadeVolumes[0] = 0x7f000;
    sTrackFadeTargets[0] = 0x7f000;
    sTrackFadeSteps[0] = 0;
    sTrackFadeVolumes[1] = 0x7f000;
    sTrackFadeTargets[1] = 0x7f000;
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

    if (mode == 0) {
        if (id != 0x3b)
            return;
        sTrackFadeTargets[0] = 0x7f000;
        sTrackFadeSteps[0] = sTrackFadeStepModes0And1;
        sTrackFadeTracks[0] = 3;
        sTrackFadeTargets[1] = 0;
        sTrackFadeSteps[1] = -sTrackFadeStepModes0And1;
        sTrackFadeTracks[1] = 0x3ffc;
    } else if (mode == 1) {
        if (id != 0x3b)
            return;
        sTrackFadeTargets[0] = 0;
        sTrackFadeSteps[0] = -sTrackFadeStepModes0And1;
        sTrackFadeTracks[0] = 3;
        sTrackFadeTargets[1] = 0;
        sTrackFadeSteps[1] = -sTrackFadeStepModes0And1;
        sTrackFadeTracks[1] = 0x3ffc;
    } else if (mode == 2) {
        if (id != 0x3b)
            return;
        sTrackFadeTargets[0] = 0x7f000;
        sTrackFadeSteps[0] = sTrackFadeStepMode2;
        sTrackFadeTracks[0] = 3;
        sTrackFadeTargets[1] = 0x7f000;
        sTrackFadeSteps[1] = sTrackFadeStepMode2;
        sTrackFadeTracks[1] = 0x3ffc;
    } else if (mode == 3) {
        if (id != 0x3d)
            return;
        sTrackFadeTargets[0] = 0x7f000;
        sTrackFadeSteps[0] = sTrackFadeStepMode3;
        sTrackFadeTracks[0] = 0x70;
    } else if (mode == 4) {
        if (id != 0x3d)
            return;
        sTrackFadeTargets[0] = 0;
        sTrackFadeSteps[0] = -sTrackFadeStepMode4;
        sTrackFadeTracks[0] = 0x70;
    } else if (mode == 5) {
        if (id != 0x3e)
            return;
        sTrackFadeTargets[0] = 0;
        sTrackFadeSteps[0] = -sTrackFadeStepModes5And6;
        sTrackFadeTracks[0] = 8;
        sTrackFadeTargets[1] = 0x7f000;
        sTrackFadeSteps[1] = sTrackFadeStepModes5And6;
        sTrackFadeTracks[1] = 0x100;
    } else {
        if (mode != 6)
            return;
        if (id != 0x3e)
            return;
        sTrackFadeTargets[0] = 0x7f000;
        sTrackFadeSteps[0] = sTrackFadeStepModes5And6;
        sTrackFadeTracks[0] = 8;
        sTrackFadeTargets[1] = 0;
        sTrackFadeSteps[1] = -sTrackFadeStepModes5And6;
        sTrackFadeTracks[1] = 0x100;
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

    if (mode == 0) {
        if (id != 0x3b)
            return;
        sTrackFadeVolumes[0] = 0x7f000;
        sTrackFadeSteps[0] = 0;
        sTrackFadeTracks[0] = 3;
        sTrackFadeVolumes[1] = 0;
        sTrackFadeSteps[1] = 0;
        sTrackFadeTracks[1] = 0x3ffc;
    } else if (mode == 1) {
        if (id != 0x3b)
            return;
        sTrackFadeVolumes[0] = 0;
        sTrackFadeSteps[0] = 0;
        sTrackFadeTracks[0] = 3;
        sTrackFadeVolumes[1] = 0;
        sTrackFadeSteps[1] = 0;
        sTrackFadeTracks[1] = 0x3ffc;
    } else if (mode == 2) {
        if (id != 0x3b)
            return;
        sTrackFadeVolumes[0] = 0x7f000;
        sTrackFadeSteps[0] = 0;
        sTrackFadeTracks[0] = 3;
        sTrackFadeVolumes[1] = 0x7f000;
        sTrackFadeSteps[1] = 0;
        sTrackFadeTracks[1] = 0x3ffc;
    } else if (mode == 3) {
        if (id != 0x3d)
            return;
        sTrackFadeVolumes[0] = 0x7f000;
        sTrackFadeSteps[0] = 0;
        sTrackFadeTracks[0] = 0x70;
        sTrackFadeSteps[1] = 0;
        sTrackFadeTracks[1] = 0;
    } else if (mode == 4) {
        if (id != 0x3d)
            return;
        sTrackFadeVolumes[0] = 0;
        sTrackFadeSteps[0] = 0;
        sTrackFadeTracks[0] = 0x70;
        sTrackFadeSteps[1] = 0;
        sTrackFadeTracks[1] = 0;
    } else if (mode == 5) {
        if (id != 0x3e)
            return;
        sTrackFadeVolumes[0] = 0;
        sTrackFadeSteps[0] = 0;
        sTrackFadeTracks[0] = 8;
        sTrackFadeVolumes[1] = 0x7f000;
        sTrackFadeSteps[1] = 0;
        sTrackFadeTracks[1] = 0x100;
    } else {
        if (mode != 6)
            return;
        if (id != 0x3e)
            return;
        sTrackFadeVolumes[0] = 0x7f000;
        sTrackFadeSteps[0] = 0;
        sTrackFadeTracks[0] = 8;
        sTrackFadeVolumes[1] = 0;
        sTrackFadeSteps[1] = 0;
        sTrackFadeTracks[1] = 0x100;
    }

    for (i = 0; i < 2; i++) {
        if (sTrackFadeVolumes[i] < 0)
            sTrackFadeVolumes[i] = 0;
        else if (sTrackFadeVolumes[i] > 0x7f000)
            sTrackFadeVolumes[i] = 0x7f000;
        NNS_SndPlayerSetTrackVolume(a, sTrackFadeTracks[i], sTrackFadeVolumes[i] >> 12);
        if (sTrackFadeVolumes[i] == 0)
            NNS_SndPlayerSetTrackMute(a, sTrackFadeTracks[i], 1);
    }
}

void MusicTrackFades_Update(NNSSndHandle *c) {
    s32 t[4];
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
    t[1] = 0x7f000;
    t[2] = 0;
    t[3] = 0;

    for (i = 0; i < 2; i++) {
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
        if (w > 0x7f000) {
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
