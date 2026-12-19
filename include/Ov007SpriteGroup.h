#ifndef OV007_SPRITE_GROUP_H
#define OV007_SPRITE_GROUP_H

#include "types.h"
#include "Ov007OamNode.h"

typedef struct Ov007SpriteItem {
    Ov007OamNode *node;
    short half4;
    short half6;
    short half8;
    u8 margin;
} Ov007SpriteItem;

typedef struct Ov007SpriteGroup {
    int *layout;
    Ov007OamNode *root;
    Ov007SpriteItem **items;
    Ov007SpriteItem *extra;
    int word10;
    int word14;
} Ov007SpriteGroup;

typedef char Ov007SpriteItem_size_must_be_0xc[sizeof(Ov007SpriteItem) == 0xc ? 1 : -1];
typedef char Ov007SpriteGroup_size_must_be_0x18[sizeof(Ov007SpriteGroup) == 0x18 ? 1 : -1];

#endif
