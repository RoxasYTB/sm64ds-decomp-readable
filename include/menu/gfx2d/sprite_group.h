#ifndef OV007_SPRITE_GROUP_H
#define OV007_SPRITE_GROUP_H

#include "base_types.h"
#include "menu/gfx2d/oam_node.h"

typedef struct Ov007SpriteItem {
    Ov007OamNode *node;
    short half4;
    short half6;
    short half8;
    u8 margin;
#ifdef __cplusplus
    static Ov007SpriteItem *Create(int animCount);
    void CullOffscreen();
    void Destroy();
    void Reset();
#endif
} Ov007SpriteItem;

struct Ov007OamList;

typedef struct Ov007SpriteGroup {
    int *layout;
    Ov007OamNode *root;
    Ov007SpriteItem **items;
    Ov007SpriteItem *extra;
    int word10;
    int word14;
#ifdef __cplusplus
    void AddToList(Ov007OamList *list);
    static Ov007SpriteGroup *Create(int *layout, int extraAnims);
    void Destroy();
#endif
} Ov007SpriteGroup;

typedef char Ov007SpriteItem_size_must_be_0xc[sizeof(Ov007SpriteItem) == 0xc ? 1 : -1];
typedef char Ov007SpriteGroup_size_must_be_0x18[sizeof(Ov007SpriteGroup) == 0x18 ? 1 : -1];

#endif
