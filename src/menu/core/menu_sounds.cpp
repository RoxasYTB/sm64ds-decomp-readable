#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "nnsys/snd/nns_sound_player.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/progress_fraction.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu_sound_ids.h"
#include "audio/sound_ids.h"
#include "menu/core/menu_sounds.h"

#define MENU_SOUND_ALL_TRACKS     0xf
#define MENU_SOUND_MAX_VOLUME     0x7f
#define MENU_SOUND_STOP_FADE      5
#define MENU_SOUND_TEMPO_NORMAL   0x100

#define SPEEDLOOP_SMOOTH_WEIGHT   1000
#define SPEEDLOOP_QUIET_SPEED     5000
#define SPEEDLOOP_LOUD_SPEED      7000
#define SPEEDLOOP_PITCH_MAX_SPEED FX32_CONST(5)
#define SPEEDLOOP_PITCH_DROP      0x300
#define SPEEDLOOP_HOLD_FRAMES     3

#define MODLOOP_DEPTH_RAMP_FRAMES 180
#define MODLOOP_SPEED_RAMP_FRAMES 120
#define MODLOOP_FADE_OUT_FRAMES   30
#define MODLOOP_DEPTH_MAX         0x7f
#define MODLOOP_SPEED_RANGE       0x23
#define MODLOOP_SPEED_MIN         5

int g_speed_loop_loud_frames;
int g_speed_loop_quiet_frames;
int g_speed_loop_update_count;
int g_speed_loop_input_y;
int g_speed_loop_input_x;
int* g_menu_sound_loop_requests;
NNSSndHandle* g_menu_sound_handles;

int menu_sound_start_seq(int idx)
{
    NNS_SndHandleInit(&g_menu_sound_handles[idx]);
    return NNS_SndArcPlayerStartSeqArc(
            &g_menu_sound_handles[idx], NCS_SEQARC_SYSTEM, g_menu_sound_seq_ids[idx]
    );
}

void menu_sound_create(void)
{
    int i;
    int j;

    g_menu_sound_handles
            = (NNSSndHandle*)menu_mem_alloc(g_menu_sound_heap_name, MENU_SOUND_COUNT * sizeof(NNSSndHandle));
    g_menu_sound_loop_requests
            = (int*)menu_mem_alloc(g_menu_sound_request_heap_name, MENU_SOUND_LOOP_COUNT * sizeof(int));

    for (i = 0; i < MENU_SOUND_COUNT; i++)
        NNS_SndHandleInit(&g_menu_sound_handles[i]);

    for (j = 0; j < MENU_SOUND_LOOP_COUNT; j++)
        g_menu_sound_loop_requests[j] = 0;
}

void menu_sound_destroy(void)
{
    int i;
    for (i = 0; i < MENU_SOUND_COUNT; i++) {
        if (g_menu_sound_handles[i].player != 0) {
            NNS_SndPlayerStopSeq(&g_menu_sound_handles[i], MENU_SOUND_STOP_FADE);
        }
        NNS_SndHandleReleaseSeq(&g_menu_sound_handles[i]);
    }
    if (g_menu_sound_loop_requests != 0) {
        menu_mem_free(g_menu_sound_loop_requests);
        g_menu_sound_loop_requests = 0;
    }
    if (g_menu_sound_handles != 0) {
        menu_mem_free(g_menu_sound_handles);
        g_menu_sound_handles = 0;
    }
}

int* menu_sound_update_loops(void)
{
    int* arr;
    int i;
    int sound;
    for (i = 0; i < MENU_SOUND_LOOP_COUNT; i++) {
        sound = i + MENU_SOUND_FIRST_LOOP;
        if (g_menu_sound_loop_requests[i] == 0) {
            if (g_menu_sound_handles[sound].player != 0) {
                NNS_SndPlayerStopSeq(&g_menu_sound_handles[sound], 1);

                if (i == MENU_SOUND_TITLE_DRAWLINE) {
                    g_speed_loop_input_x = 0;
                    g_speed_loop_input_y = 0;
                    g_speed_loop_update_count = 0;
                }
            }
        }
        arr = g_menu_sound_loop_requests;
        arr[i] = 0;
    }
    return arr;
}

int menu_sound_play(int idx)
{
    return menu_sound_start_seq(idx);
}

void menu_sound_stop(int idx, int arg)
{
    if (g_menu_sound_handles[idx].player == 0)
        return;
    NNS_SndPlayerStopSeq(&g_menu_sound_handles[idx], arg);
}

void menu_sound_keep_loop(int idx)
{
    if (g_menu_sound_handles[idx].player == 0) {
        menu_sound_start_seq(idx);
    }
    g_menu_sound_loop_requests[idx - MENU_SOUND_FIRST_LOOP] = 1;
}

static inline int blend_fx(int from, int to, int t)
{
    return (int)(((s64)(FX32_CONST(1.0) - t) * from + (s64)t * to) >> 12);
}

void menu_sound_update_speed_loop(int dx, int dy)
{
    int x = blend_fx(g_speed_loop_input_x, dx << 12, SPEEDLOOP_SMOOTH_WEIGHT);
    int y = blend_fx(g_speed_loop_input_y, dy << 12, SPEEDLOOP_SMOOTH_WEIGHT);
    int length_sq;
    int speed;
    int loudness;
    int active;
    NNSSndHandle* handle;
    int volume;
    int t;

    g_speed_loop_input_y = y;
    length_sq = FX_MUL(x, x) + FX_MUL(y, y);
    g_speed_loop_input_x = x;

    speed = FX_Sqrt(length_sq);

    if (speed <= SPEEDLOOP_QUIET_SPEED) {
        loudness = 0;
    } else if (speed >= SPEEDLOOP_LOUD_SPEED) {
        loudness = FX32_CONST(1.0);
    } else {
        loudness = FX_Div(speed - SPEEDLOOP_QUIET_SPEED, SPEEDLOOP_LOUD_SPEED - SPEEDLOOP_QUIET_SPEED);
    }

    if (g_menu_sound_handles[MENU_SOUND_TITLE_DRAWLINE].player == 0) {
        g_speed_loop_quiet_frames = 0;
        g_speed_loop_loud_frames = 0;
    }

    active = (loudness >= FX32_CONST(0.5)) ? FX32_CONST(1.0) : 0;

    if (active > 0) {
        g_speed_loop_loud_frames = g_speed_loop_loud_frames + 1;
    } else {
        g_speed_loop_quiet_frames = g_speed_loop_quiet_frames + 1;
    }

    if (g_speed_loop_loud_frames > SPEEDLOOP_HOLD_FRAMES) {
        g_speed_loop_loud_frames = SPEEDLOOP_HOLD_FRAMES;
        g_speed_loop_quiet_frames = 0;
        active = FX32_CONST(1.0);
    } else if (g_speed_loop_quiet_frames > SPEEDLOOP_HOLD_FRAMES) {
        active = 0;
        g_speed_loop_quiet_frames = SPEEDLOOP_HOLD_FRAMES;
        g_speed_loop_loud_frames = 0;
    }

    volume = (active * MENU_SOUND_MAX_VOLUME) >> 12;

    if (speed <= SPEEDLOOP_QUIET_SPEED) {
        t = 0;
    } else if (speed >= SPEEDLOOP_PITCH_MAX_SPEED) {
        t = FX32_CONST(1.0);
    } else {
        t = FX_Div(speed - SPEEDLOOP_QUIET_SPEED, SPEEDLOOP_PITCH_MAX_SPEED - SPEEDLOOP_QUIET_SPEED);
    }

    handle = &g_menu_sound_handles[MENU_SOUND_TITLE_DRAWLINE];
    menu_sound_keep_loop(MENU_SOUND_TITLE_DRAWLINE);
    NNS_SndPlayerSetVolume(handle, volume);
    NNS_SndPlayerSetTrackPitch(
            handle, MENU_SOUND_ALL_TRACKS, -(((FX32_CONST(1.0) - t) * SPEEDLOOP_PITCH_DROP) >> 12)
    );

    g_speed_loop_update_count = g_speed_loop_update_count + 1;
}

static inline int scale_div(int v, int range, int scale)
{
    int q;
    q = progress_ratio(v, range);
    return (q * scale) >> 12;
}

void menu_sound_update_modulation_loop(int frames, int fading_out)
{
    NNSSndHandle* handle = &g_menu_sound_handles[MENU_SOUND_FACE_SUCK_LV];
    int depth, speed;

    if (fading_out == 0) {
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
    menu_sound_keep_loop(MENU_SOUND_FACE_SUCK_LV);
    NNS_SndPlayerSetTrackModDepth(handle, MENU_SOUND_ALL_TRACKS, depth);
    NNS_SndPlayerSetTrackModSpeed(handle, MENU_SOUND_ALL_TRACKS, speed);
}

void menu_sound_update_tempo_loop(int v)
{
    NNSSndHandle* handle = &g_menu_sound_handles[MENU_SOUND_FACE_REV_LV];
    menu_sound_keep_loop(MENU_SOUND_FACE_REV_LV);
    int shift = (v << 8) >> 12;
    NNS_SndPlayerSetTempoRatio(handle, shift + MENU_SOUND_TEMPO_NORMAL);
    NNS_SndPlayerSetTrackPitch(handle, MENU_SOUND_ALL_TRACKS, shift);
}

void menu_sound_stop_all(int arg)
{
    int i;
    for (i = 0; i < MENU_SOUND_COUNT; i++) {
        if (g_menu_sound_handles[i].player != 0) {
            NNS_SndPlayerStopSeq(&g_menu_sound_handles[i], arg);
        }
    }
}

int g_menu_sound_seq_ids[MENU_SOUND_COUNT] = {
    105, 104, 106, 107, 108, 277, 35,  118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 14,
    117, 98,  99,  100, 101, 102, 103, 30,  147, 145, 146, 135, 144, 136, 137, 138, 139, 142, 143,
    111, 112, 113, 148, 149, 129, 130, 131, 132, 133, 109, 110, 114, 115, 116, 97,  134, 140, 141,
};
char g_menu_sound_heap_name[] = { 's', 'o', 'u', 'n', 'd', 0 };
char g_menu_sound_request_heap_name[]
        = { 's', 'o', 'u', 'n', 'd', ' ', 'r', 'e', 'q', 'u', 'e', 's', 't', 0, 0, 0 };
