#ifndef DSMT_ITEM_H
#define DSMT_ITEM_H

#include "base_types.h"
#include "menu/item/item_state.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const Ov007ItemLayout sItemNodeLayouts[];
extern const Ov007NodeSprites sItemNodeSprites[];
extern const u8 sItemNodeSpritesAnimCount[];

int ItemView_PlayChooseSound(int button);
void ItemView_RequestItemState(int id, int index, short state);

#ifdef __cplusplus
}
#endif


#endif
