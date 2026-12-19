#include "types.h"
#include "Ov007Work.h"
#include "Ov007Display.h"
#include "Ov007Item.h"
#include "Ov007MenuMem.h"
#define ITEM_NODE_SUB_PRIORITY 2

extern const Ov007ItemLayout sItemNodeLayouts[];
extern const u8 sItemNodeSpritesAnimCount[];

extern Ov007Item *Item_Create(int id, Ov007ItemLayout *layout, Ov007HitBox *hitBox);
extern Ov007OamNode *OamNode_Create(int n);
extern void OamNode_AddChild(Ov007OamNode *parent, Ov007OamNode *child);
extern void OamList_Append(Ov007OamList *list, Ov007OamNode *node);
extern void Sprite_SetAnimation(Ov007OamNode *node, int animIndex, int mode, int rev, int frame);

extern const Ov007NodeSprites sItemNodeSprites[];

Ov007ItemNode *ItemNode_Create(int index) {
    Ov007ItemNode *itemNode = MenuMem_Alloc(0, sizeof(Ov007ItemNode));
    Ov007Display *display = gMenuWork->display;
    Ov007OamNode *oamNode;
    Ov007SpriteBank **banks;
    int anim;

    itemNode->item = Item_Create(index, (Ov007ItemLayout *)&sItemNodeLayouts[index], 0);
    oamNode = OamNode_Create(sItemNodeSpritesAnimCount[index * 8]);
    itemNode->node = oamNode;

    switch (itemNode->item->id) {
    case ITEM_NODE_BOBBER:
        OamNode_AddChild(oamNode, OamNode_Create(1));
        OamList_Append(display->oamListSub, oamNode);
        oamNode->head->x = FX32_CONST(232);
        oamNode->priority = 1;
        break;
    case ITEM_NODE_BANNER:
        OamList_Append(display->oamListSub, oamNode);
        oamNode->priority = 0;
        break;
    case ITEM_NODE_UNLISTED:
        oamNode->priority = OAM_PRIORITY_MAX;
        break;
    case ITEM_NODE_SUB_LIST_3:
    case ITEM_NODE_SUB_LIST_4:
    case ITEM_NODE_SUB_LIST_5:
        OamList_Append(display->oamListSub, oamNode);
        oamNode->priority = ITEM_NODE_SUB_PRIORITY;
        break;
    case ITEM_NODE_SETTINGS_CURSOR:
        OamList_Append(display->oamListMain, oamNode);
        oamNode->priority = 1;
        break;
    case ITEM_NODE_OPENING_PROMPT:
        OamList_Append(display->oamListMain, oamNode);
        oamNode->priority = 0;
        break;
    }

    banks = display->spriteBanks;
    for (anim = 0; anim < oamNode->animCount; anim++) {
        u16 id = itemNode->item->id;
        const Ov007NodeSprites *entry = &sItemNodeSprites[id];
        int bank = entry->bank;

        if (id == ITEM_NODE_BANNER && anim >= BANNER_ANIM_FILE_ACTIONS) {
            bank = 1;
        } else if (id == 0) {
            oamNode->head->anims[anim] = &banks[bank]->anims[entry->animIndices[anim]];
            Sprite_SetAnimation(oamNode->head, 0, 0, 0, 0);
        }

        oamNode->anims[anim] = &banks[bank]->anims[entry->animIndices[anim]];
    }

    Sprite_SetAnimation(itemNode->node, 0, 0, 0, 0);
    return itemNode;
}
