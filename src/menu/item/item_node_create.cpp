#include "base_types.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu_display.h"
#include "menu/item/item_state.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/item/menu_item.h"
#define ITEM_NODE_SUB_PRIORITY 2

Ov007ItemNode *Ov007ItemNode::Create(int index) {
    Ov007ItemNode *itemNode = (Ov007ItemNode *)MenuMem_Alloc(0, sizeof(Ov007ItemNode));
    Ov007Display *display = gMenuWork->display;
    Ov007OamNode *oamNode;
    Ov007SpriteBank **banks;
    int anim;

    itemNode->item = Ov007Item::Create(index, (Ov007ItemLayout *)&sItemNodeLayouts[index], 0);
    oamNode = Ov007OamNode::Create(sItemNodeSpritesAnimCount[index * 8]);
    itemNode->node = oamNode;

    switch (itemNode->item->id) {
    case ITEM_NODE_BOBBER:
        OamNode_AddChild(oamNode, Ov007OamNode::Create(1));
        display->oamListSub->Append(oamNode);
        oamNode->head->x = FX32_CONST(232);
        oamNode->priority = 1;
        break;
    case ITEM_NODE_BANNER:
        display->oamListSub->Append(oamNode);
        oamNode->priority = 0;
        break;
    case ITEM_NODE_UNLISTED:
        oamNode->priority = OAM_PRIORITY_MAX;
        break;
    case ITEM_NODE_SUB_LIST_3:
    case ITEM_NODE_SUB_LIST_4:
    case ITEM_NODE_SUB_LIST_5:
        display->oamListSub->Append(oamNode);
        oamNode->priority = ITEM_NODE_SUB_PRIORITY;
        break;
    case ITEM_NODE_SETTINGS_CURSOR:
        display->oamListMain->Append(oamNode);
        oamNode->priority = 1;
        break;
    case ITEM_NODE_OPENING_PROMPT:
        display->oamListMain->Append(oamNode);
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
