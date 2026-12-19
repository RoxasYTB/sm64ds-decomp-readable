#ifndef SYSTEM_OVERLAY_H
#define SYSTEM_OVERLAY_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

extern int OVERLAY_0_ID;
extern int OVERLAY_1_ID;
extern int OVERLAY_2_ID;
extern int OVERLAY_3_ID;
extern int OVERLAY_4_ID;
extern int OVERLAY_5_ID;
extern int OVERLAY_6_ID;
extern int OVERLAY_7_ID;
extern int OVERLAY_60_ID;
extern int OVERLAY_75_ID;
extern int OVERLAY_98_ID;
extern int OVERLAY_100_ID;
extern int OVERLAY_102_ID;

extern u8 gOverlay75Loaded;
extern int gKeptSceneOverlay;

int IsMinigameActorID(unsigned int);
int GetSceneOverlayID(int);
void LoadOverlayGroup(int);
void UnloadOverlayGroup(int);
int LoadSceneOverlayBeforeCreate(int);
void KeepSceneOverlayAfterDelete(int);
void RunSceneOverlayHooks(int);
void InstallSceneOverlayHooks(void);

#ifdef __cplusplus
}
#endif

#endif
