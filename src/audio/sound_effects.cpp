#include "base_types.h"
#include "audio/sound_player.h"
#include "audio/sound_ids.h"
#include "nnsys/snd/nns_sound_player.h"
#include "nitro/cp/cp_square_root.h"
#include "audio/sound_3d_position.h"

#define SOUND_RANGE_CLASS_5   5
#define SOUND_RANGE_CLASS_7   7
#define SOUND_TRACK_PITCH_SLOPE_FROM 40

#define SOUND_RANGE_LAST_MODE      8
#define SOUND_NUM_SCENE_SLOTS      6
#define SOUND_NUM_UNUSED_SLOTS     2
#define SOUND_NUM_PLAYER_SLOTS     2
#define SOUND_SCENE_SLOTS_PLAYABLE 4

#pragma cplusplus off
u16 g_pan_track_mask = 0xf;
u32 g_sound_near_range = 90;
u32 g_sound_far_range = 550;
int g_seq_player9_slot_count = SOUND_SCENE_SLOTS_PLAYABLE;
#pragma cplusplus on
extern const u32 s_sound_ranges[16] = {
    90, 550, 200, 1500, 200, 750, 150, 400, 40, 400, 90, 1000, 50, 400, 200, 1500,
};
extern void* g_sound2_snd_arc;
extern Sound3dSlot g_seq_player9_slots[];
extern Sound3dSlot g_seq_player_unused_slots[];
extern Sound3dSlot g_seq_player2_slots[];
extern Sound3dSlot g_seq_player_unused_slot;

extern "C" void NNS_SndPlayerStopSeq(NNSSndHandle* handle, int fade);
extern "C" void NNS_SndHandleReleaseSeq(NNSSndHandle* handle);
extern "C" void NNS_SndHandleInit(NNSSndHandle* handle);
extern "C" void* NNS_SndArcGetSeqArcParam(int kind, int id);

extern "C" int sound_distance_to(const FxVec3* v)
{
    s32 tx = v->x >> 12;
    s32 ty = (v->y >> 12) * 2;
    s32 tz = v->z >> 12;
    s32 sum = tx * tx + ty * ty + tz * tz;
    CP_SetSqrt32(sum);
    CP_WaitSqrt();
    return CP_GetSqrtResult32();
}

void set_sound_range(int mode)
{
    const u32* tbl;
    int j;
    if (mode < 0)
        return;
    if (mode > SOUND_RANGE_LAST_MODE)
        return;
    tbl = s_sound_ranges;
    j = mode * 2;
    g_sound_near_range = tbl[j];
    j++;
    g_sound_far_range = tbl[j];
}

extern "C" void sound2_init(void* owner)
{
    int index;
    g_sound2_snd_arc = owner;
    for (index = 0; index < SOUND_NUM_SCENE_SLOTS; index++)
        NNS_SndHandleInit(&g_seq_player9_slots[index].handle);
    for (index = 0; index < SOUND_NUM_UNUSED_SLOTS; index++)
        NNS_SndHandleInit(&g_seq_player_unused_slots[index].handle);
    for (index = 0; index < SOUND_NUM_PLAYER_SLOTS; index++)
        NNS_SndHandleInit(&g_seq_player2_slots[index].handle);
    NNS_SndHandleInit(&g_seq_player_unused_slot.handle);
    set_sound_range(0);
}

extern "C" void set_sound_range1(void)
{
    set_sound_range(1);
}

extern "C" void set_sound_range2(void)
{
    set_sound_range(2);
}

extern "C" void set_sound_range3(void)
{
    set_sound_range(3);
}

extern "C" void set_sound_range4(void)
{
    set_sound_range(4);
}

namespace Audio {
void set_sound_range5()
{
    set_sound_range(SOUND_RANGE_CLASS_5);
}
}

extern "C" void set_sound_range6(void)
{
    set_sound_range(6);
}

namespace Audio {
void set_sound_range7()
{
    set_sound_range(SOUND_RANGE_CLASS_7);
}

void set_sound_range0()
{
    set_sound_range(0);
}
}

extern "C" void set_player_limits_for_surround(void)
{
    g_seq_player9_slot_count = SOUND_SCENE_SLOTS_PLAYABLE;
    Audio::SeqPlayer::set_playable_seq_count(NCS_PLAYER_SE_SCENE_TRG, SOUND_SCENE_SLOTS_PLAYABLE);
}

extern "C" void set_player_limits_for_echo(void)
{
    g_seq_player9_slot_count = SOUND_SCENE_SLOTS_PLAYABLE;
    Audio::SeqPlayer::set_playable_seq_count(NCS_PLAYER_SE_SCENE_TRG, SOUND_SCENE_SLOTS_PLAYABLE);
}

extern "C" void set_player_limits_for_no_effect(void)
{
    g_seq_player9_slot_count = SOUND_SCENE_SLOTS_PLAYABLE;
    Audio::SeqPlayer::set_playable_seq_count(NCS_PLAYER_SE_SCENE_TRG, SOUND_SCENE_SLOTS_PLAYABLE);
}

extern "C" void sound_set_volume_pan_from_pos(NNSSndHandle* handle, const FxVec3* p)
{
    int pan = p->x >> 12;
    int far_range = g_sound_far_range;
    int near_range = g_sound_near_range;
    int volume;
    int dist;
    if (handle == 0)
        return;
    if (handle->player == 0)
        return;
    dist = sound_distance_to(p);
    if ((unsigned)dist >= (unsigned)far_range)
        return;
    if ((unsigned)near_range > (unsigned)dist)
        volume = SOUND_VOLUME_MAX;
    else
        volume = (far_range - dist) * 127 / (far_range - near_range);
    NNS_SndPlayerSetVolume(handle, volume);
    pan = pan / 2;
    if (pan > SOUND_PAN_MAX)
        pan = SOUND_PAN_MAX;
    else if (pan < SOUND_PAN_MIN)
        pan = SOUND_PAN_MIN;
    NNS_SndPlayerSetTrackPan(handle, g_pan_track_mask, pan);
}

extern "C" void sound_set_volume_pan_from_pos_scaled(NNSSndHandle* handle, const FxVec3* p, int follow)
{
    int t;
    int a;
    int b = follow >> 12;
    unsigned int n, low_bound, high_bound;
    if (handle == 0)
        return;
    if (handle->player == 0)
        return;
    if (p != 0) {
        a = p->x >> 12;
        n = sound_distance_to(p);
        high_bound = g_sound_far_range;
        if (n < high_bound) {
            low_bound = g_sound_near_range;
            if (low_bound > n) {
                t = SOUND_VOLUME_MAX;
            } else {
                t = (int)((high_bound - n) * SOUND_VOLUME_MAX) / (int)(high_bound - low_bound);
            }
        } else {
            NNS_SndPlayerStopSeq(handle, 0);
        }
    } else {
        t = SOUND_VOLUME_MAX;
        a = 64;
    }
    if (b < 0) {
        t = 24;
    } else if (b <= 40) {
        t = t * (b * 103 / 40 + 24) / 127;
    }
    NNS_SndPlayerSetVolume(handle, t);
    a = a / 2;
    if (a > SOUND_PAN_MAX) {
        a = SOUND_PAN_MAX;
    } else if (a < SOUND_PAN_MIN) {
        a = SOUND_PAN_MIN;
    }
    NNS_SndPlayerSetTrackPan(handle, g_pan_track_mask, a);
}

extern "C" void sound_set_volume_pan_pitch_from_pos(NNSSndHandle* handle, const FxVec3* p, int follow)
{
    int a = p->x >> 12;
    int b = follow >> 12;
    unsigned int n, low_bound, high_bound;
    int t;
    if (handle == 0)
        return;
    if (handle->player == 0)
        return;
    n = sound_distance_to(p);
    high_bound = g_sound_far_range;
    if (n < high_bound) {
        low_bound = g_sound_near_range;
        if (low_bound > n) {
            t = SOUND_VOLUME_MAX;
        } else {
            t = (int)((high_bound - n) * SOUND_VOLUME_MAX) / (int)(high_bound - low_bound);
        }
        if (b < 0) {
            t = SOUND_VOLUME_MAX / 2;
        } else if (b <= 40) {
            t = t * (b * 64 / 40 + 63) / SOUND_VOLUME_MAX;
        }
        NNS_SndPlayerSetVolume(handle, t);
        NNS_SndPlayerSetTrackPitch(handle, 3, (b - SOUND_TRACK_PITCH_SLOPE_FROM) * 2);
        a = a / 2;
        if (a > SOUND_PAN_MAX) {
            a = SOUND_PAN_MAX;
        } else if (a < SOUND_PAN_MIN) {
            a = SOUND_PAN_MIN;
        }
        NNS_SndPlayerSetTrackPan(handle, g_pan_track_mask, a);
        return;
    }
    NNS_SndPlayerStopSeq(handle, 0);
}

extern "C" int sound_is_in_range(const FxVec3* pos, int kind, int id)
{
    u32 lim = g_sound_far_range;
    u32 dist;
    if (kind == NCS_SEQARC_SCENE) {
        if (id >= NCS_SE_SCL_BIRD0 && id <= NCS_SE_SCL_BIRD3) {
            lim = 2236;
        } else if (id == NCS_SE_SCL_TELESA) {
            lim = 500;
        } else if (id == NCS_SE_SCL_FALL) {
            lim = 1200;
        } else {
            if (id >= NCS_SE_SCL_PYRAMID_SHAKE_LV && id <= NCS_SE_SCL_PYRAMID_EXPLODE_LV) {
                lim = 900;
            }
        }
    } else if (kind == NCS_SEQARC_VOICE) {
        if (id >= NCS_SE_VO_SLEEP0_Y) {
            if (id <= NCS_SE_VO_SLEEP1) {
                lim = 1100;
            }
        }
    }
    dist = sound_distance_to(pos);
    if (lim < dist) {
        return 0;
    }

    if (g_sound2_snd_arc == 0) {
        return 1;
    }
    NNS_SndArcGetSeqArcParam(kind, id);
    return 1;
}

extern "C" int sound_select_id_for_pitch(int a, int b)
{
    return a;
}

extern "C" void sound_slot_set_volume_pan_from_pos(Sound3dSlot* slot, const FxVec3* p)
{
    int number = g_sound_far_range;
    int den = g_sound_near_range;
    int a = SOUND_VOLUME_MAX;
    int b = 0;
    NNSSndSeqPlayer* s;
    int typ, value;
    int current, argument;
    int half;

    if (slot == 0)
        return;
    s = slot->handle.player;
    if (s == 0)
        return;

    typ = s->seqNo;
    value = s->seq_arc_index;

    if (typ == NCS_SEQARC_SCENE) {
        if (value >= NCS_SE_SCT_PYRAMID_SHAKE && value <= NCS_SE_SCT_PYRAMID_EXPLODE) {
            number = 900;
            den = 200;
            b = 40;
        } else if (value == NCS_SE_SCT_OUTOFPICTURE) {
            b = 120;
            a = SOUND_VOLUME_MAX;
        }
    } else if (typ == NCS_SEQARC_VOICE) {
        if (value >= NCS_SE_VO_SLEEP0 && value <= NCS_SE_VO_SLEEP1) {
            number = 1100;
            den = 200;
        }
    }

    current = slot->dist;
    if ((unsigned)current < (unsigned)den)
        argument = a;
    else
        argument = b + (a - b) * (number - current) / (number - den);
    NNS_SndPlayerSetVolume(&slot->handle, argument);

    half = p->x >> 12;
    half = half / 2;
    if (half > SOUND_PAN_MAX)
        half = SOUND_PAN_MAX;
    else if (half < SOUND_PAN_MIN)
        half = SOUND_PAN_MIN;
    NNS_SndPlayerSetTrackPan(&slot->handle, g_pan_track_mask, half);
}

extern "C" Sound3dSlot* sound_pick_voice_slot(const FxVec3* v, int kind, int id)
{
    u32 lim;
    void* elem;
    u8 typ;
    u32 pri;
    int index;
    u32 dist;
    u32 p;
    u32 best_pri;
    u32 best_dist_value;
    int best_idx_value;
    int pick;
    int total;
    Sound3dSlot* table;

    lim = g_sound_far_range;
    best_idx_value = -1;
    pick = best_idx_value;
    best_pri = 0xff;
    best_dist_value = 0;

    elem = NNS_SndArcGetSeqArcParam(kind, id);
    if (elem == 0) {
        return 0;
    }

    typ = ((u8*)elem)[5];
    pri = ((u8*)elem)[4];

    switch (typ) {
        case NCS_PLAYER_SE_PLAYER_TRG:
            total = SOUND_NUM_PLAYER_SLOTS;
            table = g_seq_player2_slots;
            break;
        case NCS_PLAYER_SE_SCENE_TRG:
            total = g_seq_player9_slot_count;
            table = g_seq_player9_slots;
            break;
        default:
            return 0;
    }

    dist = sound_distance_to(v);

    if (id >= NCS_SE_SCT_PYRAMID_SHAKE && id <= NCS_SE_SCT_PYRAMID_EXPLODE) {
        lim = 900;
    }
    if (dist > lim) {
        return 0;
    }

    for (index = 0; index < total; index++) {
        if (table[index].handle.player == 0)
            pick = index;
    }

    if (pick < 0) {
        for (index = 0; index < total; index++) {
            p = table[index].handle.player->prio;
            if (best_pri > p) {
                best_pri = p;
                best_idx_value = index;
                best_dist_value = table[index].dist;
            } else if (best_pri == p) {
                if (best_dist_value < (u32)table[index].dist) {
                    best_dist_value = table[index].dist;
                    best_idx_value = index;
                }
            }
        }

        if (pri > best_pri) {
            pick = best_idx_value;
        } else if (pri == best_pri && dist <= best_dist_value) {
            pick = best_idx_value;
        }
    }

    if (pick < 0) {
        return 0;
    }
    if (pick >= 0 && pick < total) {
        NNS_SndPlayerStopSeq(&table[pick].handle, 1);
        NNS_SndHandleReleaseSeq(&table[pick].handle);
        table[pick].dist = dist;
        return &table[pick];
    }
    return 0;
}

extern "C" void sound_set_volume_pan_long_range(NNSSndHandle* handle, const FxVec3* pos)
{
    int pan = pos->x >> 12;
    unsigned int dist;
    u16 id;
    int volume;
    if (handle == 0)
        return;
    if (handle->player == 0)
        return;
    dist = sound_distance_to(pos);
    id = handle->player->seq_arc_index;
    if (id == NCS_SE_SCL_FALL) {
        if (dist > 1200)
            volume = 0;
        else if (dist <= 100)
            volume = SOUND_VOLUME_MAX;
        else
            volume = (int)(1200 - dist) * 127 / 1100;
    } else {
        if (dist >= 2236)
            volume = 0;
        else if (dist < 1000)
            volume = SOUND_VOLUME_MAX;
        else
            volume = (int)(2236 - dist) * 127 / 1236;
    }
    NNS_SndPlayerSetVolume(handle, volume);
    pan = pan >> 4;
    if (pan > SOUND_PAN_MAX)
        pan = SOUND_PAN_MAX;
    else if (pan < SOUND_PAN_MIN)
        pan = SOUND_PAN_MIN;
    if (id == NCS_SE_SCL_BIRD3) {
        NNS_SndPlayerSetTrackPan(handle, 1, pan);
    } else {
        NNS_SndPlayerSetTrackPan(handle, g_pan_track_mask, pan);
    }
}

extern "C" void sound_set_volume_pan_short_range(NNSSndHandle* handle, const FxVec3* pos)
{
    int pan = pos->x >> 12;
    unsigned int dist;
    int volume;
    if (handle == 0)
        return;
    if (handle->player == 0)
        return;
    dist = sound_distance_to(pos);
    if (dist >= 500) {
        volume = 30;
    } else if (dist < 20) {
        volume = SOUND_VOLUME_MAX;
    } else {
        volume = (int)(500 - dist) * 97 / 480 + 30;
    }
    NNS_SndPlayerSetVolume(handle, volume);
    pan = pan >> 2;
    if (pan > SOUND_PAN_MAX)
        pan = SOUND_PAN_MAX;
    else if (pan < SOUND_PAN_MIN)
        pan = SOUND_PAN_MIN;
    NNS_SndPlayerSetTrackPan(handle, g_pan_track_mask, pan);
}
