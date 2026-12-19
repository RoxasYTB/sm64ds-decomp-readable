//cpp
/* arm9/Sound2 -- the positional sound helpers.
 *
 * Everything here works out how loud a positioned sound is and where it
 * pans, from its distance to the listener. Sound.cpp is the only caller.
 *
 *   Sound_DistanceTo  a position's distance from the origin (y counted
 *                  twice), through the hardware square-root unit
 *   SetSoundRange  load the near/far audible range for a sound mode
 *   Sound2_Init  store the owner, clear the voice slots, select mode 0
 *   SetSoundRange1..SetSoundRange7, SetSoundRange0
 *                  eight tail-call thunks into SetSoundRange
 *   SetPlayerLimitsForSurround, SetPlayerLimitsForEcho,
 *   SetPlayerLimitsForNoEffect
 *                  set the slot-9 voice count back to four
 *   Sound_SetVolumePanFromPos, Sound_SetVolumePanFromPosScaled,
 *   Sound_SetVolumePanPitchFromPos, SoundSlot_SetVolumePanFromPos,
 *   Sound_SetVolumePanShortRange, Sound_SetVolumePanLongRange
 *                  set a voice's volume from its distance (linear between
 *                  the near and far range, with per-sound overrides) and its
 *                  pan from the position's x
 *   Sound_IsInRange  is the sound inside its audible range?
 *   Sound_SelectIdForPitch  returns its first argument unchanged
 *   Sound_PickVoiceSlot  pick a free (or the weakest) voice slot for a sound
 *
 * Edges: Matrix4x3_FromScaleRotationTranslation below is a matrix builder ModelComponents calls, and
 * MusicTrackFades_Update above starts the CP15/IRQ code. Folded from fourteen
 * shards; Sound_DistanceTo came from the root shard.
 *
 * The three Func_ wrappers are Sound:: entry points the compiler mangles
 * itself; the rest keep their ROM names under C linkage. mwccarm emits .text
 * in reverse source order, so the definitions below run ROM-descending.
 */

#include "types.h"
#include "Sound.h"
#include "sound_data.h"
#include "nnsys/snd/player.h"
#include "nitro/cp/sqrt.h"
#include "private/sound_positional.h"

#define SOUND_RANGE_CLASS_5   5   /* SetSoundRange argument */
#define SOUND_RANGE_CLASS_7   7
#define SOUND_TRACK_PITCH_SLOPE_FROM 40 /* b above this raises the pitch of track 3 by twice the excess */

/* A playing sound is an NNSSndHandle. Its NNSSndSeqPlayer carries the
   (seqNo, seqArcIndex) pair Sound.cpp passes to Sound_IsInRange as (kind, id),
   and the voice priority (prio). The voice slots are SoundSlots
   (private/sound_positional.h). */

#define SOUND_RANGE_LAST_MODE      8
#define SOUND_NUM_SCENE_SLOTS      6 /* gSeqPlayer9Slots */
#define SOUND_NUM_UNUSED_SLOTS     2
#define SOUND_NUM_PLAYER_SLOTS     2 /* gSeqPlayer2Slots */
#define SOUND_SCENE_SLOTS_PLAYABLE 4 /* the slot-9 voice count, all three modes */

/* Pan channel mask, near range, far range, and the slot-9 voice count.
 * Retail stores them in .data, already set to the mode-0 pair. */
#pragma cplusplus off
u16 gPanTrackMask = 0xf;
u32 gSoundNearRange = 90;
u32 gSoundFarRange = 550;
int gSeqPlayer9SlotCount = SOUND_SCENE_SLOTS_PLAYABLE;
#pragma cplusplus on
/* Near/far range pairs for the sound modes SetSoundRange copies. */
extern const u32 sSoundRanges[16] = {
    90, 550, 200, 1500, 200, 750, 150, 400, 40, 400, 90, 1000, 50, 400, 200, 1500,
};
extern void *gSound2SndArc;
/* the registry owner */
extern SoundSlot gSeqPlayer9Slots[];
extern SoundSlot gSeqPlayerUnusedSlots[];
extern SoundSlot gSeqPlayer2Slots[];
extern SoundSlot gSeqPlayerUnusedSlot;

extern "C" void NNS_SndPlayerStopSeq(NNSSndHandle *handle, int v);
extern "C" void NNS_SndHandleReleaseSeq(NNSSndHandle *handle);
extern "C" void NNS_SndHandleInit(NNSSndHandle *handle);
extern "C" void *NNS_SndArcGetSeqArcParam(int kind, int id);

extern "C" int Sound_DistanceTo(const Vector3 *v) {
    int tx = v->x >> 12;
    int ty = (v->y >> 12) * 2;
    int tz = v->z >> 12;
    int sum = tx * tx + ty * ty + tz * tz;
    CP_SetSqrt32(sum);
    CP_WaitSqrt();
    return CP_GetSqrtResult32();
}

/* Copies pair mode (0..8) from sSoundRanges into the near/far range. */
void SetSoundRange(int mode) {
    const u32 *tbl;
    int j;
    if (mode < 0)
        return;
    if (mode > SOUND_RANGE_LAST_MODE)
        return;
    tbl = sSoundRanges;
    j = mode * 2;
    gSoundNearRange = tbl[j];
    j++;
    gSoundFarRange = tbl[j];
}

extern "C" void Sound2_Init(void *owner) {
    int i;
    gSound2SndArc = owner;
    for (i = 0; i < SOUND_NUM_SCENE_SLOTS; i++)
        NNS_SndHandleInit(&gSeqPlayer9Slots[i].handle);
    for (i = 0; i < SOUND_NUM_UNUSED_SLOTS; i++)
        NNS_SndHandleInit(&gSeqPlayerUnusedSlots[i].handle);
    for (i = 0; i < SOUND_NUM_PLAYER_SLOTS; i++)
        NNS_SndHandleInit(&gSeqPlayer2Slots[i].handle);
    NNS_SndHandleInit(&gSeqPlayerUnusedSlot.handle);
    SetSoundRange(0);
}

extern "C" void SetSoundRange1(void) {
    SetSoundRange(1);
}

extern "C" void SetSoundRange2(void) {
    SetSoundRange(2);
}

extern "C" void SetSoundRange3(void) {
    SetSoundRange(3);
}

extern "C" void SetSoundRange4(void) {
    SetSoundRange(4);
}

namespace Sound {

void SetSoundRange5() {
    SetSoundRange(SOUND_RANGE_CLASS_5);
}

}

extern "C" void SetSoundRange6(void) {
    SetSoundRange(6);
}

namespace Sound {

void SetSoundRange7() {
    SetSoundRange(SOUND_RANGE_CLASS_7);
}

void SetSoundRange0() {
    SetSoundRange(0);
}

}

extern "C" void SetPlayerLimitsForSurround(void) {
    gSeqPlayer9SlotCount = SOUND_SCENE_SLOTS_PLAYABLE;
    Sound::Player::SetPlayableSeqCount(NCS_PLAYER_SE_SCENE_TRG, SOUND_SCENE_SLOTS_PLAYABLE);
}

extern "C" void SetPlayerLimitsForEcho(void) {
    gSeqPlayer9SlotCount = SOUND_SCENE_SLOTS_PLAYABLE;
    Sound::Player::SetPlayableSeqCount(NCS_PLAYER_SE_SCENE_TRG, SOUND_SCENE_SLOTS_PLAYABLE);
}

extern "C" void SetPlayerLimitsForNoEffect(void) {
    gSeqPlayer9SlotCount = SOUND_SCENE_SLOTS_PLAYABLE;
    Sound::Player::SetPlayableSeqCount(NCS_PLAYER_SE_SCENE_TRG, SOUND_SCENE_SLOTS_PLAYABLE);
}

extern "C" void Sound_SetVolumePanFromPos(NNSSndHandle *handle, const Vector3 *p) {
    int pan = p->x >> 12;
    int farRange = gSoundFarRange;
    int nearRange = gSoundNearRange;
    int volume;
    int dist;
    if (handle == 0)
        return;
    if (handle->player == 0)
        return;
    dist = Sound_DistanceTo(p);
    if ((unsigned)dist >= (unsigned)farRange)
        return;
    if ((unsigned)nearRange > (unsigned)dist)
        volume = SOUND_VOLUME_MAX;
    else
        volume = (farRange - dist) * 127 / (farRange - nearRange);
    NNS_SndPlayerSetVolume(handle, volume);
    pan = pan / 2;
    if (pan > SOUND_PAN_MAX)
        pan = SOUND_PAN_MAX;
    else if (pan < SOUND_PAN_MIN)
        pan = SOUND_PAN_MIN;
    NNS_SndPlayerSetTrackPan(handle, gPanTrackMask, pan);
}

extern "C" void Sound_SetVolumePanFromPosScaled(NNSSndHandle *handle, const Vector3 *p, int q) {
    int t;
    int a;
    int b = q >> 12;
    unsigned int n, lo, hi;
    if (handle == 0)
        return;
    if (handle->player == 0)
        return;
    if (p != 0) {
        a = p->x >> 12;
        n = Sound_DistanceTo(p);
        hi = gSoundFarRange;
        if (n < hi) {
            lo = gSoundNearRange;
            if (lo > n) {
                t = SOUND_VOLUME_MAX;
            } else {
                t = (int)((hi - n) * SOUND_VOLUME_MAX) / (int)(hi - lo);
            }
        } else {
            NNS_SndPlayerStopSeq(handle, 0);
        }
    } else {
        t = SOUND_VOLUME_MAX;
        a = 64;
    }
    if (b < 0) {
        t = 24; // volume 24 for b < 0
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
    NNS_SndPlayerSetTrackPan(handle, gPanTrackMask, a);
}

extern "C" void Sound_SetVolumePanPitchFromPos(NNSSndHandle *handle, const Vector3 *p, int q) {
    int a = p->x >> 12;
    int b = q >> 12;
    unsigned int n, lo, hi;
    int t;
    if (handle == 0)
        return;
    if (handle->player == 0)
        return;
    n = Sound_DistanceTo(p);
    hi = gSoundFarRange;
    if (n < hi) {
        lo = gSoundNearRange;
        if (lo > n) {
            t = SOUND_VOLUME_MAX;
        } else {
            t = (int)((hi - n) * SOUND_VOLUME_MAX) / (int)(hi - lo);
        }
        if (b < 0) {
            t = SOUND_VOLUME_MAX / 2;
        } else if (b <= 40) { // b runs from 0 to 40 over the first part of its range
            t = t * (b * 64 / 40 + 63) / SOUND_VOLUME_MAX; // volume scales from 63 up to 127 over b = 0..40, as a fraction of 127
        }
        NNS_SndPlayerSetVolume(handle, t);
        NNS_SndPlayerSetTrackPitch(handle, 3, (b - SOUND_TRACK_PITCH_SLOPE_FROM) * 2); // track 3: the third track of the sequence
        a = a / 2;
        if (a > SOUND_PAN_MAX) {
            a = SOUND_PAN_MAX;
        } else if (a < SOUND_PAN_MIN) {
            a = SOUND_PAN_MIN;
        }
        NNS_SndPlayerSetTrackPan(handle, gPanTrackMask, a);
        return;
    }
    NNS_SndPlayerStopSeq(handle, 0);
}

extern "C" int Sound_IsInRange(const Vector3 *pos, int kind, int id) {
    u32 lim = gSoundFarRange;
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
    dist = Sound_DistanceTo(pos);
    if (lim < dist) {
        return 0;
    }

    if (gSound2SndArc == 0) {
        return 1;
    }
    NNS_SndArcGetSeqArcParam(kind, id);
    return 1;
}

extern "C" int Sound_SelectIdForPitch(int a, int b) {
    return a;
}

extern "C" void SoundSlot_SetVolumePanFromPos(SoundSlot *slot, const Vector3 *p) {
    int num = gSoundFarRange;
    int den = gSoundNearRange;
    int a = SOUND_VOLUME_MAX;
    int b = 0;
    NNSSndSeqPlayer *s;
    int typ, val;
    int cur, arg;
    int half;

    if (slot == 0)
        return;
    s = slot->handle.player;
    if (s == 0)
        return;

    typ = s->seqNo;
    val = s->seqArcIndex;

    if (typ == NCS_SEQARC_SCENE) {
        if (val >= NCS_SE_SCT_PYRAMID_SHAKE && val <= NCS_SE_SCT_PYRAMID_EXPLODE) {
            num = 900;
            den = 200;
            b = 40;
        } else if (val == NCS_SE_SCT_OUTOFPICTURE) {
            b = 120;
            a = SOUND_VOLUME_MAX;
        }
    } else if (typ == NCS_SEQARC_VOICE) {
        if (val >= NCS_SE_VO_SLEEP0 && val <= NCS_SE_VO_SLEEP1) {
            num = 1100;
            den = 200;
        }
    }

    cur = slot->dist;
    if ((unsigned)cur < (unsigned)den)
        arg = a;
    else
        arg = b + (a - b) * (num - cur) / (num - den);
    NNS_SndPlayerSetVolume(&slot->handle, arg);

    half = p->x >> 12;
    half = half / 2;
    if (half > SOUND_PAN_MAX)
        half = SOUND_PAN_MAX;
    else if (half < SOUND_PAN_MIN)
        half = SOUND_PAN_MIN;
    NNS_SndPlayerSetTrackPan(&slot->handle, gPanTrackMask, half);
}

extern "C" SoundSlot *Sound_PickVoiceSlot(const Vector3 *v, int kind, int id) {
    u32 lim;
    void *elem;
    u8 typ;
    u32 pri;
    int i;
    u32 dist;
    u32 p;
    u32 best_pri;
    u32 best_dist;
    int best_idx;
    int pick;
    int count;
    SoundSlot *table;

    lim = gSoundFarRange;
    best_idx = -1;
    pick = best_idx;
    best_pri = 0xff;
    best_dist = 0;

    elem = NNS_SndArcGetSeqArcParam(kind, id);
    if (elem == 0) {
        return 0;
    }

    typ = ((u8 *)elem)[5];
    pri = ((u8 *)elem)[4];

    switch (typ) {
    case NCS_PLAYER_SE_PLAYER_TRG:
        count = SOUND_NUM_PLAYER_SLOTS;
        table = gSeqPlayer2Slots;
        break;
    case NCS_PLAYER_SE_SCENE_TRG:
        count = gSeqPlayer9SlotCount;
        table = gSeqPlayer9Slots;
        break;
    default:
        return 0;
    }

    dist = Sound_DistanceTo(v);

    if (id >= NCS_SE_SCT_PYRAMID_SHAKE && id <= NCS_SE_SCT_PYRAMID_EXPLODE) {
        lim = 900;
    }
    if (dist > lim) {
        return 0;
    }

    for (i = 0; i < count; i++) {
        if (table[i].handle.player == 0)
            pick = i;
    }

    if (pick < 0) {
        for (i = 0; i < count; i++) {
            p = table[i].handle.player->prio;
            if (best_pri > p) {
                best_pri = p;
                best_idx = i;
                best_dist = table[i].dist;
            } else if (best_pri == p) {
                if (best_dist < (u32)table[i].dist) {
                    best_dist = table[i].dist;
                    best_idx = i;
                }
            }
        }

        if (pri > best_pri) {
            pick = best_idx;
        } else if (pri == best_pri && dist <= best_dist) {
            pick = best_idx;
        }
    }

    if (pick < 0) {
        return 0;
    }
    if (pick >= 0 && pick < count) {
        NNS_SndPlayerStopSeq(&table[pick].handle, 1);
        NNS_SndHandleReleaseSeq(&table[pick].handle);
        table[pick].dist = dist;
        return &table[pick];
    }
    return 0;
}

extern "C" void Sound_SetVolumePanLongRange(NNSSndHandle *handle, const Vector3 *pos) {
    int pan = pos->x >> 12;
    unsigned int dist;
    u16 id;
    int volume;
    if (handle == 0)
        return;
    if (handle->player == 0)
        return;
    dist = Sound_DistanceTo(pos);
    id = handle->player->seqArcIndex;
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
        NNS_SndPlayerSetTrackPan(handle, gPanTrackMask, pan);
    }
}

extern "C" void Sound_SetVolumePanShortRange(NNSSndHandle *handle, const Vector3 *pos) {
    int pan = pos->x >> 12;
    unsigned int dist;
    int volume;
    if (handle == 0)
        return;
    if (handle->player == 0)
        return;
    dist = Sound_DistanceTo(pos);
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
    NNS_SndPlayerSetTrackPan(handle, gPanTrackMask, pan);
}
