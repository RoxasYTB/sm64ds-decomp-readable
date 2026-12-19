#ifndef DSMT_ITEM_H
#define DSMT_ITEM_H

#include "base_types.h"
#include "menu/item/item_state.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const Ov007ItemLayout s_item_node_layouts[];
extern const Ov007NodeSprites s_item_node_sprites[];
extern const u8 s_item_node_sprites_anim_count[];

int item_view_play_choose_sound(int button);
void item_view_request_item_state(int id, int index, short state);

#ifdef __cplusplus
}
#endif


#endif
