#ifndef DSMT_ITEM_VIEW_H
#define DSMT_ITEM_VIEW_H

#include "base_types.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/item/item_state.h"
#include "menu/gfx2d/menu_sprite.h"

typedef struct Ov007ItemRow {
    s32 hitBoxIndex;
    u32 flags;
    u8 spriteMode;
    u8 depthIndex;
    char pad_0a[2];
} Ov007ItemRow;

#ifdef __cplusplus
extern "C" {
#endif

extern const Ov007HitBox gItem8HitBoxDe;
extern const Ov007HitBox gItem8HitBoxIt;
extern const Ov007HitBox gItemHitBoxesEs[2];
extern const Ov007HitBox gItemHitBoxes[15];
extern const Ov007ItemLayout gItemLayoutsEs[3];
extern const Ov007ItemLayout gItemLayouts[24];
extern const Ov007ItemRow gItemRows[24];
extern const s16 gNumberSpritePositions[3][2];
extern const s32 gItemDepths[4];
extern const u16 gItemTexSFiles[4];
extern const u16 gItemTexSModes[4];
extern const u16 gItemTexSPanel[8];
extern const u16 gItemTexTFiles[4];
extern const u16 gItemTexTModes[4];
extern const u16 gItemTexTPanel[8];
extern const u8 gItemSpriteSizes[16][2];
extern const u8 gNumberSpriteSizes[4][2];
extern const u8 gNumberSpriteTexS[4];
extern const u8 gNumberSpriteTexT[4];
extern const unsigned char gDigitWidths[12];

int Choice_GetResult(void);
void Choice_Open(int kind);

#ifdef __cplusplus
}
#endif

Ov007Sprite *NumberSprite_Create(int index);

#endif
