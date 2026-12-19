#ifndef DSMT_CURSOR_H
#define DSMT_CURSOR_H

#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/gfx2d/menu_sprite.h"
#include "nitro/spi/spi_touch_panel.h"

#ifdef __cplusplus
extern "C" {
#endif

extern short gCursorModeShadowOffsets[12];
extern unsigned char gCursorModeShadowPolygonIds[8];
extern unsigned char gCursorModeSizes[12];
extern unsigned char gCursorModeTexCoords[12];
extern unsigned char gCursorModeTextures[8];
extern short gCursorModeShadowOffsetsY[];
extern unsigned char gCursorModeSizesHeight[];
extern unsigned char gCursorModeTexCoordsT[];

Ov007MenuState *Cursor_GetState(void);

#ifdef __cplusplus
}
#endif

int Cursor_NextState(void);
void Cursor_Create(void);
void Cursor_Destroy(void);
void Cursor_Draw(void);
void Cursor_GetModeOffset(int mode, s16 *dx, s16 *dy);
void Cursor_SetSpriteMode(Ov007Sprite *sprite, int idx);
void Cursor_TouchItem(TPData *sample);
void Cursor_Update(TPData *sample);
void Cursor_UpdateMode(void);
void Cursor_UpdateParked(void);
void Cursor_UpdateState(void);

#endif
