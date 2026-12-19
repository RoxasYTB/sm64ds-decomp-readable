#ifndef DSMT_MENU_EFFECT_H
#define DSMT_MENU_EFFECT_H

#include "base_types.h"
#include "engine/math/matrix_types.h"

#ifdef __cplusplus
extern "C" {
#endif

extern char gMenuEffectHeapName[];

void MenuEffect_RemoveAll();
void MenuEffect_UploadVram(void);

#ifdef __cplusplus
}
#endif

char *MenuEffect_Alloc(int x);
u32 MenuEffect_AllocPaletteVram(u32 size, u32 fromLowAddress);
u32 MenuEffect_AllocTextureVram(u32 size, u32 isTexel4x4);
void *MenuEffect_GetSystem(int i);
void MenuEffect_Create(void);
void MenuEffect_Destroy(void);
void MenuEffect_Remove(int c);
void MenuEffect_Spawn(int idx, void *pos);
void MenuEffect_UpdateAndDraw(Matrix4x3 *viewMatrix, int update);

#endif
