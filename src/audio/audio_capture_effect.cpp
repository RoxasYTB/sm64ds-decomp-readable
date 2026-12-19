#include "base_types.h"
#include "nnsys/snd/nns_sound_player.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/snd/snd_api.h"
#include "audio/audio_capture_effect.h"
#include "audio/sound_ids.h"

#define SURROUND_CARRY 2
#define ECHO_DELAY_LINE 24

#define CAPTURE_SAMPLE_MIN (-0x8000)
#define CAPTURE_SAMPLE_MAX 0x7fff

#define CAPTURE_SURROUND_DECAY 0x3000
#define CAPTURE_SAMPLE_RATE    32000

#define NUM_MUSIC_TRACK_FADES  2
#define MUSIC_TRACK_VOLUME_MAX 0x7f000
#define WATER_TRACKS_BASE   0x0003
#define WATER_TRACKS_EXTRA  0x3ffc
#define OBAKE_TRACKS        0x0070
#define DUNGEON_TRACKS_MAIN 0x0008
#define DUNGEON_TRACKS_ALT  0x0100

extern "C" int NNS_SndCaptureStartEffect(
        void* buffer, unsigned int size, int format, int rate, int interval, void* callback, void* arg
);

u16 s_track_fade_tracks[NUM_MUSIC_TRACK_FADES];
int s_track_fade_steps[NUM_MUSIC_TRACK_FADES];
int s_track_fade_targets[NUM_MUSIC_TRACK_FADES];
int s_track_fade_volumes[NUM_MUSIC_TRACK_FADES];
AudioCaptureEffect g_capture_effect;

extern "C" void capture_effect_start(void* buffer, int size, int mode)
{
    volatile unsigned short fill = 0;
    MI_CpuFill16(&g_capture_effect.work, fill, sizeof(g_capture_effect.work));
    g_capture_effect.kind = mode;
    if (mode == CAPTURE_EFFECT_SURROUND)
        SNDi_SetSurroundDecay(CAPTURE_SURROUND_DECAY);
    NNS_SndCaptureStartEffect(
            buffer, size, 0, CAPTURE_SAMPLE_RATE, 2, (void*)capture_effect_callback, &g_capture_effect
    );
}

void capture_effect_set_kind(int kind)
{
    int current = g_capture_effect.kind;
    volatile unsigned short fill;
    OSIntrMode saved_irq;
    if (kind == current)
        return;
    if (current == CAPTURE_EFFECT_SURROUND) {
        SNDi_SetSurroundDecay(0);
    }
    saved_irq = OS_DisableInterrupts();
    fill = 0;
    MI_CpuFill16(&g_capture_effect.work, fill, sizeof(g_capture_effect.work));
    g_capture_effect.kind = kind;
    OS_RestoreInterrupts(saved_irq);
    if (kind == CAPTURE_EFFECT_SURROUND) {
        SNDi_SetSurroundDecay(CAPTURE_SURROUND_DECAY);
    }
}

extern "C" void
capture_effect_callback(s16* left, s16* right, unsigned int len, int format, AudioCaptureEffect* ctx)
{
    if (ctx->fn)
        ctx->fn(left, right, len, format, ctx->arg);
    switch (ctx->kind) {
        case CAPTURE_EFFECT_NONE:
            return;
        case CAPTURE_EFFECT_SURROUND:
            capture_effect_apply_surround(left, right, len, ctx);
            return;
        case CAPTURE_EFFECT_ECHO:
            capture_effect_apply_echo(left, right, len, ctx);
            return;
    }
}

extern "C" void capture_effect_apply_surround(s16* left, s16* right, unsigned int len, AudioCaptureEffect* ctx)
{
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

extern "C" void capture_effect_apply_echo(s16* p0, s16* p1, u32 len, AudioCaptureEffect* state_value)
{
    int n = len >> 1;
    int j;
    int pos = 0;
    int rem;
    int shift;
    int i;

    while (n > pos + CAPTURE_ECHO_LENGTH) {
        for (j = 0; j < CAPTURE_ECHO_LENGTH; j++) {
            int idx = j + pos;
            int v0 = p0[idx] + state_value->work.echo[j].l;
            int v1 = p1[idx] + state_value->work.echo[j].r;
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
            state_value->work.echo[j].l = (v1 + 1) >> 2;
            state_value->work.echo[j].r = (v0 + 1) >> 2;
        }
        pos += CAPTURE_ECHO_LENGTH;
    }

    rem = n - pos;
    for (n = 0; n < rem; n++) {
        int idx = n + pos;
        int v0 = p0[idx] + state_value->work.echo[n].l;
        int v1 = p1[idx] + state_value->work.echo[n].r;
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
        state_value->work.echo[i].l = state_value->work.echo[i + rem].l;
        state_value->work.echo[i].r = state_value->work.echo[i + rem].r;
    }

    for (i = 0; i < rem; i++) {
        int idx = i + pos;
        int dst = i + ECHO_DELAY_LINE - rem;
        state_value->work.echo[dst].l = (p1[idx] + 1) >> 2;
        state_value->work.echo[dst].r = (p0[idx] + 1) >> 2;
    }

    DC_FlushRange(p0, len);
    DC_FlushRange(p1, len);
}

extern "C" void music_track_fades_reset(void)
{
    s_track_fade_volumes[0] = MUSIC_TRACK_VOLUME_MAX;
    s_track_fade_targets[0] = MUSIC_TRACK_VOLUME_MAX;
    s_track_fade_steps[0] = 0;
    s_track_fade_volumes[1] = MUSIC_TRACK_VOLUME_MAX;
    s_track_fade_targets[1] = MUSIC_TRACK_VOLUME_MAX;
    s_track_fade_steps[1] = 0;
}

extern const int s_track_fade_step_mode4;
extern const int s_track_fade_step_modes5_and6;
extern const int s_track_fade_step_mode2;
extern const int s_track_fade_step_modes0_and1;
extern const int s_track_fade_step_mode3;

extern "C" void music_track_fades_fade_to_mode(NNSSndHandle* a, int mode)
{
    NNSSndSeqPlayer* p;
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
        s_track_fade_targets[0] = MUSIC_TRACK_VOLUME_MAX;
        s_track_fade_steps[0] = s_track_fade_step_modes0_and1;
        s_track_fade_tracks[0] = WATER_TRACKS_BASE;
        s_track_fade_targets[1] = 0;
        s_track_fade_steps[1] = -s_track_fade_step_modes0_and1;
        s_track_fade_tracks[1] = WATER_TRACKS_EXTRA;
    } else if (mode == MUSIC_TRACK_MODE_WATER_SILENT) {
        if (id != NCS_BGM_WATER)
            return;
        s_track_fade_targets[0] = 0;
        s_track_fade_steps[0] = -s_track_fade_step_modes0_and1;
        s_track_fade_tracks[0] = WATER_TRACKS_BASE;
        s_track_fade_targets[1] = 0;
        s_track_fade_steps[1] = -s_track_fade_step_modes0_and1;
        s_track_fade_tracks[1] = WATER_TRACKS_EXTRA;
    } else if (mode == MUSIC_TRACK_MODE_WATER_FULL) {
        if (id != NCS_BGM_WATER)
            return;
        s_track_fade_targets[0] = MUSIC_TRACK_VOLUME_MAX;
        s_track_fade_steps[0] = s_track_fade_step_mode2;
        s_track_fade_tracks[0] = WATER_TRACKS_BASE;
        s_track_fade_targets[1] = MUSIC_TRACK_VOLUME_MAX;
        s_track_fade_steps[1] = s_track_fade_step_mode2;
        s_track_fade_tracks[1] = WATER_TRACKS_EXTRA;
    } else if (mode == MUSIC_TRACK_MODE_OBAKE_ON) {
        if (id != NCS_BGM_OBAKE)
            return;
        s_track_fade_targets[0] = MUSIC_TRACK_VOLUME_MAX;
        s_track_fade_steps[0] = s_track_fade_step_mode3;
        s_track_fade_tracks[0] = OBAKE_TRACKS;
    } else if (mode == MUSIC_TRACK_MODE_OBAKE_OFF) {
        if (id != NCS_BGM_OBAKE)
            return;
        s_track_fade_targets[0] = 0;
        s_track_fade_steps[0] = -s_track_fade_step_mode4;
        s_track_fade_tracks[0] = OBAKE_TRACKS;
    } else if (mode == MUSIC_TRACK_MODE_DUNGEON_ALT) {
        if (id != NCS_BGM_DUNGEON)
            return;
        s_track_fade_targets[0] = 0;
        s_track_fade_steps[0] = -s_track_fade_step_modes5_and6;
        s_track_fade_tracks[0] = DUNGEON_TRACKS_MAIN;
        s_track_fade_targets[1] = MUSIC_TRACK_VOLUME_MAX;
        s_track_fade_steps[1] = s_track_fade_step_modes5_and6;
        s_track_fade_tracks[1] = DUNGEON_TRACKS_ALT;
    } else {
        if (mode != MUSIC_TRACK_MODE_DUNGEON_MAIN)
            return;
        if (id != NCS_BGM_DUNGEON)
            return;
        s_track_fade_targets[0] = MUSIC_TRACK_VOLUME_MAX;
        s_track_fade_steps[0] = s_track_fade_step_modes5_and6;
        s_track_fade_tracks[0] = DUNGEON_TRACKS_MAIN;
        s_track_fade_targets[1] = 0;
        s_track_fade_steps[1] = -s_track_fade_step_modes5_and6;
        s_track_fade_tracks[1] = DUNGEON_TRACKS_ALT;
    }
}

const int s_track_fade_step_mode4 = 0x1451;
const int s_track_fade_step_modes5_and6 = 0x1451;
const int s_track_fade_step_mode2 = 0x0a28;
const int s_track_fade_step_modes0_and1 = 0x1451;
const int s_track_fade_step_mode3 = 0xcb33;

extern "C" void music_track_fades_set_mode(NNSSndHandle* a, int mode)
{
    int i;
    int id;
    NNSSndSeqPlayer* p;

    if (a == 0)
        return;
    p = a->player;
    if (p == 0)
        return;

    id = p->seqNo;

    if (mode == MUSIC_TRACK_MODE_WATER_BASE) {
        if (id != NCS_BGM_WATER)
            return;
        s_track_fade_volumes[0] = MUSIC_TRACK_VOLUME_MAX;
        s_track_fade_steps[0] = 0;
        s_track_fade_tracks[0] = WATER_TRACKS_BASE;
        s_track_fade_volumes[1] = 0;
        s_track_fade_steps[1] = 0;
        s_track_fade_tracks[1] = WATER_TRACKS_EXTRA;
    } else if (mode == MUSIC_TRACK_MODE_WATER_SILENT) {
        if (id != NCS_BGM_WATER)
            return;
        s_track_fade_volumes[0] = 0;
        s_track_fade_steps[0] = 0;
        s_track_fade_tracks[0] = WATER_TRACKS_BASE;
        s_track_fade_volumes[1] = 0;
        s_track_fade_steps[1] = 0;
        s_track_fade_tracks[1] = WATER_TRACKS_EXTRA;
    } else if (mode == MUSIC_TRACK_MODE_WATER_FULL) {
        if (id != NCS_BGM_WATER)
            return;
        s_track_fade_volumes[0] = MUSIC_TRACK_VOLUME_MAX;
        s_track_fade_steps[0] = 0;
        s_track_fade_tracks[0] = WATER_TRACKS_BASE;
        s_track_fade_volumes[1] = MUSIC_TRACK_VOLUME_MAX;
        s_track_fade_steps[1] = 0;
        s_track_fade_tracks[1] = WATER_TRACKS_EXTRA;
    } else if (mode == MUSIC_TRACK_MODE_OBAKE_ON) {
        if (id != NCS_BGM_OBAKE)
            return;
        s_track_fade_volumes[0] = MUSIC_TRACK_VOLUME_MAX;
        s_track_fade_steps[0] = 0;
        s_track_fade_tracks[0] = OBAKE_TRACKS;
        s_track_fade_steps[1] = 0;
        s_track_fade_tracks[1] = 0;
    } else if (mode == MUSIC_TRACK_MODE_OBAKE_OFF) {
        if (id != NCS_BGM_OBAKE)
            return;
        s_track_fade_volumes[0] = 0;
        s_track_fade_steps[0] = 0;
        s_track_fade_tracks[0] = OBAKE_TRACKS;
        s_track_fade_steps[1] = 0;
        s_track_fade_tracks[1] = 0;
    } else if (mode == MUSIC_TRACK_MODE_DUNGEON_ALT) {
        if (id != NCS_BGM_DUNGEON)
            return;
        s_track_fade_volumes[0] = 0;
        s_track_fade_steps[0] = 0;
        s_track_fade_tracks[0] = DUNGEON_TRACKS_MAIN;
        s_track_fade_volumes[1] = MUSIC_TRACK_VOLUME_MAX;
        s_track_fade_steps[1] = 0;
        s_track_fade_tracks[1] = DUNGEON_TRACKS_ALT;
    } else {
        if (mode != MUSIC_TRACK_MODE_DUNGEON_MAIN)
            return;
        if (id != NCS_BGM_DUNGEON)
            return;
        s_track_fade_volumes[0] = MUSIC_TRACK_VOLUME_MAX;
        s_track_fade_steps[0] = 0;
        s_track_fade_tracks[0] = DUNGEON_TRACKS_MAIN;
        s_track_fade_volumes[1] = 0;
        s_track_fade_steps[1] = 0;
        s_track_fade_tracks[1] = DUNGEON_TRACKS_ALT;
    }

    for (i = 0; i < NUM_MUSIC_TRACK_FADES; i++) {
        if (s_track_fade_volumes[i] < 0)
            s_track_fade_volumes[i] = 0;
        else if (s_track_fade_volumes[i] > MUSIC_TRACK_VOLUME_MAX)
            s_track_fade_volumes[i] = MUSIC_TRACK_VOLUME_MAX;
        NNS_SndPlayerSetTrackVolume(a, s_track_fade_tracks[i], s_track_fade_volumes[i] >> 12);
        if (s_track_fade_volumes[i] == 0)
            NNS_SndPlayerSetTrackMute(a, s_track_fade_tracks[i], 1);
    }
}

void music_track_fades_update(NNSSndHandle* c)
{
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
    t[1] = MUSIC_TRACK_VOLUME_MAX;
    t[2] = 0;
    t[3] = 0;

    for (i = 0; i < NUM_MUSIC_TRACK_FADES; i++) {
        flag = 0;
        a = s_track_fade_steps[i];
        if (a > 0) {
            e = s_track_fade_volumes[i];
            if (e == 0) {
                flag = 1;
            }
            s_track_fade_volumes[i] = s_track_fade_volumes[i] + a;
            if (s_track_fade_volumes[i] >= s_track_fade_targets[i]) {
                s_track_fade_volumes[i] = s_track_fade_targets[i];
                s_track_fade_steps[i] = t[0];
            }
        } else if (a < 0) {
            s_track_fade_volumes[i] = s_track_fade_volumes[i] + a;
            if (s_track_fade_volumes[i] <= s_track_fade_targets[i]) {
                s_track_fade_volumes[i] = s_track_fade_targets[i];
                s_track_fade_steps[i] = 0;
            }
        } else {
            continue;
        }

        w = s_track_fade_volumes[i];
        if (w > MUSIC_TRACK_VOLUME_MAX) {
            s_track_fade_volumes[i] = t[1];
        } else if (w < 0) {
            s_track_fade_volumes[i] = t[2];
            NNS_SndPlayerSetTrackMute(c, s_track_fade_tracks[i], 1);
        }
        if (flag != 0) {
            NNS_SndPlayerSetTrackMute(c, s_track_fade_tracks[i], t[3]);
        }
        NNS_SndPlayerSetTrackVolume(c, s_track_fade_tracks[i], s_track_fade_volumes[i] >> 12);
    }
}
