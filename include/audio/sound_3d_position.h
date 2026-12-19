#ifndef PRIVATE_SOUND_POSITIONAL_H
#define PRIVATE_SOUND_POSITIONAL_H

#include "base_types.h"
#include "nnsys/snd/nns_sound_player.h"

typedef struct Sound3dSlot {
    NNSSndHandle handle;
    int dist;
} Sound3dSlot;

#ifdef __cplusplus
extern "C" {
#endif

void sound2_init(void*);

void set_sound_range1(void);
void set_sound_range2(void);
void set_sound_range3(void);
void set_sound_range4(void);
void set_sound_range6(void);

void set_player_limits_for_surround(void);
void set_player_limits_for_echo(void);
void set_player_limits_for_no_effect(void);

void sound_set_volume_pan_from_pos(NNSSndHandle*, const FxVec3*);
void sound_set_volume_pan_from_pos_scaled(NNSSndHandle*, const FxVec3*, int);
void sound_set_volume_pan_pitch_from_pos(NNSSndHandle*, const FxVec3*, int);
void sound_slot_set_volume_pan_from_pos(Sound3dSlot*, const FxVec3*);
void sound_set_volume_pan_long_range(NNSSndHandle*, const FxVec3*);
void sound_set_volume_pan_short_range(NNSSndHandle*, const FxVec3*);

int sound_is_in_range(const FxVec3*, int, int);

int sound_select_id_for_pitch(int, int);

Sound3dSlot* sound_pick_voice_slot(const FxVec3*, int, int);

#ifdef __cplusplus
}
#endif

#endif
