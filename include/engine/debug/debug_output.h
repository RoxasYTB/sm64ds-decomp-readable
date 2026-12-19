#ifndef SYSTEM_DEBUG_H
#define SYSTEM_DEBUG_H

#include "base_types.h"

#define ACTOR_DEBUG_NAME_COUNT 0x188
#define STAGE_DEBUG_NAME_COUNT 0x34

#define DEBUG_FONT_LOADED_OFFSET 0x345

#ifdef __cplusplus
extern "C" {
#endif

extern char gDebugSettings[];

extern char *ACTOR_DEBUG_NAMES[ACTOR_DEBUG_NAME_COUNT];
extern char *STAGE_DEBUG_NAMES[STAGE_DEBUG_NAME_COUNT];
extern char sActorDebugNameError[8];
extern char sStageDebugNameNotStage[12];

void SetDebugFontLoaded(void);
void ClearDebugFontLoaded(void);
void DebugFontBootStub(void);

char *GetActorDebugName(unsigned int);
char *GetStageDebugName(void);

#ifdef __cplusplus
}
#endif

#endif
