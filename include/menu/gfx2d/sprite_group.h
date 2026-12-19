#ifndef OV007_SPRITE_GROUP_H
#define OV007_SPRITE_GROUP_H

#include "base_types.h"
#include "menu/gfx2d/oam_node.h"

typedef struct MenuSpriteItem {
    MenuOamNode* node;
    short half4;
    short half6;
    short half8;
    u8 margin;
#ifdef __cplusplus
    static MenuSpriteItem* create(int anim_count);
    void cull_offscreen();
    void destroy();
    void reset();
#endif
} MenuSpriteItem;

struct MenuOamList;

typedef struct MenuSpriteGroup {
    int* layout;
    MenuOamNode* root;
    MenuSpriteItem** items;
    MenuSpriteItem* extra;
    int word10;
    int word14;
#ifdef __cplusplus
    void add_to_list(MenuOamList* list);
    static MenuSpriteGroup* create(int* layout, int extra_anims);
    void destroy();
#endif
} MenuSpriteGroup;

typedef char Ov007SpriteItemSizeMustBe0xc[sizeof(MenuSpriteItem) == 0xc ? 1 : -1];
typedef char Ov007SpriteGroupSizeMustBe0x18[sizeof(MenuSpriteGroup) == 0x18 ? 1 : -1];

#endif
