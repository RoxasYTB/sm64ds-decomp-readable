#include "base_types.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu_display.h"
#include "menu/item/item_state.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/item/menu_item.h"
#define ITEM_NODE_SUB_PRIORITY 2

MenuItemNode* MenuItemNode::create(int index)
{
    MenuItemNode* item_node = (MenuItemNode*)menu_mem_alloc(0, sizeof(MenuItemNode));
    MenuDisplay* display = g_menu_work->display;
    MenuOamNode* oam_node;
    MenuSpriteBank** banks;
    int anim;

    item_node->item = MenuItem::create(index, (MenuItemLayout*)&s_item_node_layouts[index], 0);
    oam_node = MenuOamNode::create(s_item_node_sprites_anim_count[index * 8]);
    item_node->node = oam_node;

    switch (item_node->item->id) {
        case ITEM_NODE_BOBBER:
            oam_node_add_child(oam_node, MenuOamNode::create(1));
            display->oam_list_sub->append(oam_node);
            oam_node->head->x = FX32_CONST(232);
            oam_node->priority = 1;
            break;
        case ITEM_NODE_BANNER:
            display->oam_list_sub->append(oam_node);
            oam_node->priority = 0;
            break;
        case ITEM_NODE_UNLISTED:
            oam_node->priority = OAM_PRIORITY_MAX;
            break;
        case ITEM_NODE_SUB_LIST_3:
        case ITEM_NODE_SUB_LIST_4:
        case ITEM_NODE_SUB_LIST_5:
            display->oam_list_sub->append(oam_node);
            oam_node->priority = ITEM_NODE_SUB_PRIORITY;
            break;
        case ITEM_NODE_SETTINGS_CURSOR:
            display->oam_list_main->append(oam_node);
            oam_node->priority = 1;
            break;
        case ITEM_NODE_OPENING_PROMPT:
            display->oam_list_main->append(oam_node);
            oam_node->priority = 0;
            break;
    }

    banks = display->sprite_banks;
    for (anim = 0; anim < oam_node->anim_count; anim++) {
        u16 id = item_node->item->id;
        const MenuNodeSprites* entry = &s_item_node_sprites[id];
        int bank = entry->bank;

        if (id == ITEM_NODE_BANNER && anim >= BANNER_ANIM_FILE_ACTIONS) {
            bank = 1;
        } else if (id == 0) {
            oam_node->head->anims[anim] = &banks[bank]->anims[entry->anim_indices[anim]];
            sprite_set_animation(oam_node->head, 0, 0, 0, 0);
        }

        oam_node->anims[anim] = &banks[bank]->anims[entry->anim_indices[anim]];
    }

    sprite_set_animation(item_node->node, 0, 0, 0, 0);
    return item_node;
}
