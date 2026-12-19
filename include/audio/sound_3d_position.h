#ifndef PRIVATE_SOUND_POSITIONAL_H
#define PRIVATE_SOUND_POSITIONAL_H

#include "base_types.h"
#include "nnsys/snd/nns_sound_player.h"

typedef struct SoundSlot {
    NNSSndHandle handle;
    int dist;
} SoundSlot;

#ifdef __cplusplus
extern "C" {
#endif

void sound2_init(void *);

void set_sound_range1(void);
void set_sound_range2(void);
void set_sound_range3(void);
void set_sound_range4(void);
void set_sound_range6(void);

void set_player_limits_for_surround(void);
void set_player_limits_for_echo(void);
void set_player_limits_for_no_effect(void);

void sound_set_volume_pan_from_pos(NNSSndHandle *, const Vector3 *);
void sound_set_volume_pan_from_pos_scaled(NNSSndHandle *, const Vector3 *, int);
void sound_set_volume_pan_pitch_from_pos(NNSSndHandle *, const Vector3 *, int);
void sound_slot_set_volume_pan_from_pos(SoundSlot *, const Vector3 *);
void sound_set_volume_pan_long_range(NNSSndHandle *, const Vector3 *);
void sound_set_volume_pan_short_range(NNSSndHandle *, const Vector3 *);

int sound_is_in_range(const Vector3 *, int, int);

int sound_select_id_for_pitch(int, int);

SoundSlot *sound_pick_voice_slot(const Vector3 *, int, int);

#ifdef __cplusplus
}
#endif

#endif
