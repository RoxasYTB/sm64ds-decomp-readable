#ifndef OV007_SPRITE_GROUP_H
#define OV007_SPRITE_GROUP_H

#include "base_types.h"
#include "menu/gfx2d/oam_node.h"

typedef struct MenuSpriteItem {
    MenuOamNode* node;
    short unread_4;
    short unread_6;
    short unread_8;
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
    int unread_10;
    int unread_14;
#ifdef __cplusplus
    void add_to_list(MenuOamList* list);
    static MenuSpriteGroup* create(int* layout, int extra_anims);
    void destroy();
#endif
} MenuSpriteGroup;

typedef char Ov007SpriteItemSizeMustBe0xc[sizeof(MenuSpriteItem) == 0xc ? 1 : -1];
typedef char Ov007SpriteGroupSizeMustBe0x18[sizeof(MenuSpriteGroup) == 0x18 ? 1 : -1];

#endif
