#ifndef DSMT_G2D_H
#define DSMT_G2D_H

#include "base_types.h"
#include "engine/model/model_file.h"
#include "menu/gfx2d/bg_layer.h"
#include "menu/core/menu_display.h"
#include "menu/gfx2d/layer_slot.h"
#include "menu/gfx2d/oam_node.h"
#include "menu/gfx2d/palette_buffer.h"
#include "menu/gfx2d/sprite_bank.h"
#include "menu/gfx2d/sprite_group.h"
#include "menu/gfx2d/menu_texture.h"
#include "menu/core/transition_state.h"
#include "nitro/gx/gx_shared.h"

#ifdef __cplusplus
extern "C" {
#endif

extern int gBgMaskBits[];
extern int gSpriteQuadScale;
extern unsigned short gObjHeightTable[][4];
extern unsigned short gObjWidthTable[][4];

void Sprite_SetAnimation(Ov007OamNode *node, int animIndex, int mode, int rev, int frame);
Ov007BgLayer *BgLayer_CreateFromFile(int screenFile, int bg, int priority);
Ov007BgLayer *BgLayer_Create(void *screen, int bg, int priority, u16 width, u16 height);
void BgLayer_Free(void *block);
void BgList_Free(void *block);
void BgScreen_Fill(void *screen, int rows, unsigned short tile);
void BgScreen_SetPalette(unsigned short *entries, int count, int palette);
void CharRecord_Free(void *block);
unsigned short Color_Blend(int fraction, int from, int to);
void LayerSlot_UncoverSubScreen(void);
void OamList_Free(void *block);
int OamList_Draw(Ov007OamList *list, GXOamAttr *oam, int slot);
void OamNode_AddChild(Ov007OamNode *parent, Ov007OamNode *child);
int OamNode_Draw(GXOamAttr *oam, Ov007OamNode *node, int x, int y, int shownIn, unsigned char priorityIn, int mosaicIn, int slot);
void Oam_ClearEntries(int (*words)[2], unsigned count);
void Oam_WriteCellEntry(GXOamAttr *dst, const Ov007CellEntry *src, int xoff, int yoff, unsigned char prio, int flip, int mosaic, int affineIdx);
void PaletteBuf_Blend(int fraction, Ov007PaletteBuf *from, Ov007PaletteBuf *to, Ov007PaletteBuf *out);
void PaletteBuf_Free(void *block);
void Palette_Free(void *block);
void Sprite_EmitCells(int width, int height, fx32 texS, fx32 texT, int repeatU, int repeatV, u16 *tilemap, int texWidth);

#ifdef __cplusplus
}
#endif

void BgScreen_FillTileSequence(u16 *screen, int rows, int palette);
void LayerSlot_LoadThemePalette(void);

#endif
