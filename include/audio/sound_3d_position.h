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

void Sound2_Init(void *);

void SetSoundRange1(void);
void SetSoundRange2(void);
void SetSoundRange3(void);
void SetSoundRange4(void);
void SetSoundRange6(void);

void SetPlayerLimitsForSurround(void);
void SetPlayerLimitsForEcho(void);
void SetPlayerLimitsForNoEffect(void);

void Sound_SetVolumePanFromPos(NNSSndHandle *, const Vector3 *);
void Sound_SetVolumePanFromPosScaled(NNSSndHandle *, const Vector3 *, int);
void Sound_SetVolumePanPitchFromPos(NNSSndHandle *, const Vector3 *, int);
void SoundSlot_SetVolumePanFromPos(SoundSlot *, const Vector3 *);
void Sound_SetVolumePanLongRange(NNSSndHandle *, const Vector3 *);
void Sound_SetVolumePanShortRange(NNSSndHandle *, const Vector3 *);

int Sound_IsInRange(const Vector3 *, int, int);

int Sound_SelectIdForPitch(int, int);

SoundSlot *Sound_PickVoiceSlot(const Vector3 *, int, int);

#ifdef __cplusplus
}
#endif

#endif
