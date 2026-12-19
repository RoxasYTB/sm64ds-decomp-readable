#ifndef DSMT_MENU_SOUND_H
#define DSMT_MENU_SOUND_H

#include "base_types.h"
#include "menu/core/menu_sound_ids.h"

#ifdef __cplusplus
extern "C" {
#endif

extern char gMenuSoundHeapName[];
extern char gMenuSoundRequestHeapName[];
extern int gMenuSoundSeqIds[MENU_SOUND_COUNT];

int MenuSound_Play(int idx);
void MenuSound_StopAll(int arg);

#ifdef __cplusplus
}
#endif

int *MenuSound_UpdateLoops(void);
int MenuSound_StartSeq(int idx);
void MenuSound_Create(void);
void MenuSound_Destroy(void);
void MenuSound_KeepLoop(int idx);
void MenuSound_Stop(int idx, int arg);
void MenuSound_UpdateModulationLoop(int frames, int fadingOut);
void MenuSound_UpdateSpeedLoop(int dx, int dy);
void MenuSound_UpdateTempoLoop(int v);

#endif
