#ifndef OV007_ITEM_H
#define OV007_ITEM_H

#include "types.h"
#include "Ov007MenuState.h"
#include "Ov007OamNode.h"

/* Reconstructed layouts and names, not recovered class identity: the ov007
 * menu's selectable items, all allocated by Item_Create. Two callers
 * build separate sets: ItemNode_Create builds nine from
 * sItemNodeLayouts with no hit box, each paired with its own OAM node;
 * ItemView_Create builds 0x18 item views from gItemLayouts with
 * hit boxes, each paired with an Ov007Sprite. Item_UpdateState ticks an
 * item's state. */

/* An item's own states (Ov007Item::state), stepped by Item_UpdateState. */
enum ItemState {
    ITEM_SHOWN = 0,
    ITEM_HIDDEN = 1,
    ITEM_PRESSED = 2,            /* just tapped (ItemView_Choose); left as is */
    ITEM_SLIDE_IN = 3,           /* slides from its slide offset to its home */
    ITEM_SLIDE_OUT = 4,          /* slides out, then hides */
    ITEM_FADE_IN = 5,
    ITEM_FADE_OUT = 6,
    ITEM_SLIDE_OUT_AND_BACK = 7 /* slides out, then in again */
};

/* The nine item nodes (Ov007Work::itemNodes), those the code tells apart. */
#define ITEM_NODE_BOBBER          0 /* bobs about its home row (ItemNode_UpdateIdleEffects); owns a child node */
#define ITEM_NODE_BANNER          1 /* ItemNode_PlayModeAnim picks its animation by the button layout */
#define ITEM_NODE_UNLISTED        2 /* on no OAM list; the title leave does not slide it out */
#define ITEM_NODE_SUB_LIST_3      3 /* the sub OAM list's other nodes, priority 2 */
#define ITEM_NODE_SUB_LIST_4      4
#define ITEM_NODE_SUB_LIST_5      5
#define ITEM_NODE_SETTINGS_CURSOR 7 /* Settings_HighlightRow moves it beside the row it highlights */
#define ITEM_NODE_OPENING_PROMPT  8 /* slides out when the opening's figure is touched */

/* The banner node's animations (Sprite_SetAnimation), by the button layout that
 * ItemNode_PlayModeAnim shows each for. */
#define BANNER_ANIM_TITLE          0
#define BANNER_ANIM_PICKER_SHOW    1
#define BANNER_ANIM_PICKER_DRAW    2
#define BANNER_ANIM_SETTINGS       3
#define BANNER_ANIM_FILE_ACTIONS   4
#define BANNER_ANIM_FILE_SLOTS     5
#define BANNER_ANIM_RECORDS_PICK   6
#define BANNER_ANIM_COPY_SOURCE    7 /* no file picked yet */
#define BANNER_ANIM_COPY_TARGET    8
#define BANNER_ANIM_ERASE          9

/* Ov007ItemLayout::kind of the item nodes (sItemNodeLayouts), by what
 * ItemNode_PickNextState does with each. */
#define ITEM_NODE_KIND_SLIDES 1 /* slides in and out with the buttons */
#define ITEM_NODE_KIND_SHOWN  5 /* shown with the file actions */

/* Ov007ItemLayout::kind of the item views (gItemLayouts), by the buttons
 * layouts they react to in ItemView_PickItemState. Other values are not
 * told apart there. */
#define ITEM_VIEW_KIND_TITLE       0 /* slides in with the title and out when it is left */
#define ITEM_VIEW_KIND_PICKER      2 /* the face picker's buttons */
#define ITEM_VIEW_KIND_FILE_ACTION 3 /* shown with the file select's action buttons */
#define ITEM_VIEW_KIND_FILE_PAGE   4 /* slides out when a file is being picked */
#define ITEM_VIEW_KIND_TITLE_FADE  6 /* fades in with the title */
#define ITEM_VIEW_KIND_SETTINGS    7 /* slides in with the settings, out with the title */
#define ITEM_VIEW_KIND_SLIDER      8 /* ItemView_UpdateLook: its alpha follows its slide only */

/* The 10-byte layout row an item points at (ItemNode_Create passes
 * sItemNodeLayouts + index * 10, ItemView_Create gItemLayouts
 * + index * 10). Item_ResetPosition seeds the item position from home;
 * Item_SetSlidePosition slides it by slide. */
typedef struct Ov007ItemLayout {
    u16 kind;   /* 0x0: ItemView_UpdateLook switches on it; ItemView_Update skips 0xa */
    s16 homeX;  /* 0x2 */
    s16 homeY;  /* 0x4 */
    s16 slideX; /* 0x6 */
    s16 slideY; /* 0x8 */
} Ov007ItemLayout;

/* The 8-byte record of sItemNodeSprites, one per menu item:
 * ItemNode_Create reads the item's sprite bank and node animation count
 * (OamNode_Create) from it, and uses animIndices for the node's
 * per-animation entries in that bank. */
typedef struct Ov007NodeSprites {
    u8 bank;      /* 0x00: index into the display's spriteBanks */
    u8 animCount; /* 0x01: the node's animation count (OamNode_Create) */
    char pad_02[2];
    const u8 *animIndices; /* 0x04: per animation, its index in the bank */
} Ov007NodeSprites;

/* The 0x14-byte touch rectangles ItemView_Create points an item's
 * hitBox at (gItemHitBoxes, gItemHitBoxesEs, ...): pixel offsets
 * from the sprite's screen position. No reader of the first word found. */
typedef struct Ov007HitBox {
    char pad_00[4];
    s32 minX; /* 0x04 */
    s32 minY; /* 0x08 */
    s32 maxX; /* 0x0c */
    s32 maxY; /* 0x10 */
} Ov007HitBox;

/* The 0x2c-byte item Item_Create allocates. */
typedef struct Ov007Item {
    u16 id;     /* 0x00: ItemView_Create's index (Item_Create's first argument) */
    s16 half02; /* 0x02: cleared by Item_Create; no reader found */
    Ov007MenuState *state; /* 0x04: MenuState_Create(1); ticked by Item_UpdateState */
    s32 posX;              /* 0x08: Q12; Item_ResetPosition seeds it from the layout's home */
    s32 posY;              /* 0x0c: Q12 */
    /* 0x10: Q12; Item_UpdateState eases it in states 5/6, and the item is
     * selectable once it is fully faded in (>= 0x1000) */
    s32 fade;
    /* 0x14: Q12; Item_UpdateState eases it in states 3/4/7, and
     * Item_SetSlidePosition slides the item by its square */
    s32 slideOut;
    s32 wiggleTimer;  /* 0x18: Item_UpdateState counts it down */
    s32 wiggleFrames; /* 0x1c: the wiggle's length; ItemNode_UpdateIdleEffects arms 0x3c */
    /* 0x20: shown. ItemNode_Update copies it to the OAM node's
     * visible. Only while it is set does ItemView_Update run
     * ItemView_UpdateLook, ItemView_Draw draw the sprite and
     * MeshScene_Update step the swing. Item_Create seeds it,
     * Item_UpdateState sets it on entry to states 0 and 3-7 and clears
     * it on entry to state 1, and ItemNode_UpdateIdleEffects toggles it for item 7 */
    s32 visible;
    Ov007ItemLayout *layout; /* 0x24: Item_Create's second argument */
    Ov007HitBox *hitBox;     /* 0x28: its third */
} Ov007Item;

/* The 8-byte record ItemNode_Create builds: an item and the OAM node
 * drawn for it. Work_CreateDisplay keeps nine in Ov007Work::itemNodes. */
typedef struct Ov007ItemNode {
    Ov007Item *item;    /* 0x00: Item_Create */
    Ov007OamNode *node; /* 0x04: OamNode_Create; Sprite_SetAnimation's target */
} Ov007ItemNode;

struct Ov007Sprite;
struct Ov007Tween;

/* The 0x1c-byte record ItemView_Create returns (freed by
 * ItemView_Destroy, stored in Ov007Work's itemViews by
 * Work_CreateItemViews): an item, its sprite, and the slide
 * ItemView_UpdateFileSlot moves it along, from slideFrom to slideTo by slideT. */
typedef struct Ov007ItemView {
    Ov007Item *item;               /* 0x00 */
    struct Ov007Sprite *sprite;    /* 0x04: Sprite_Create */
    s32 pad_08;                    /* 0x08: cleared by ItemView_Create; no reader found */
    s32 slideT;                    /* 0x0c: slideTween output, 0..0x1000 */
    struct Ov007Tween *slideTween; /* 0x10: Tween_Create, bound to slideT */
    s16 slideFromX;                /* 0x14 */
    s16 slideFromY;                /* 0x16 */
    s16 slideToX;                  /* 0x18 */
    s16 slideToY;                  /* 0x1a */
#ifdef __cplusplus
    void ItemView_HandleTouch(void *touch);
#endif
} Ov007ItemView;

typedef char Ov007ItemLayout_size_must_be_0xa[sizeof(Ov007ItemLayout) == 0xa ? 1 : -1];
typedef char Ov007NodeSprites_size_must_be_0x8[sizeof(Ov007NodeSprites) == 0x8 ? 1 : -1];
typedef char Ov007HitBox_size_must_be_0x14[sizeof(Ov007HitBox) == 0x14 ? 1 : -1];
typedef char Ov007Item_size_must_be_0x2c[sizeof(Ov007Item) == 0x2c ? 1 : -1];
typedef char Ov007ItemNode_size_must_be_0x8[sizeof(Ov007ItemNode) == 0x8 ? 1 : -1];
typedef char Ov007ItemView_size_must_be_0x1c[sizeof(Ov007ItemView) == 0x1c ? 1 : -1];

#endif
