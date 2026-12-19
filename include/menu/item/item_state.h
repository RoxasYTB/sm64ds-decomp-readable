#ifndef OV007_ITEM_H
#define OV007_ITEM_H

#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/gfx2d/oam_node.h"

enum ItemState {
    ITEM_SHOWN = 0,
    ITEM_HIDDEN = 1,
    ITEM_PRESSED = 2,
    ITEM_SLIDE_IN = 3,
    ITEM_SLIDE_OUT = 4,
    ITEM_FADE_IN = 5,
    ITEM_FADE_OUT = 6,
    ITEM_SLIDE_OUT_AND_BACK = 7
};

#define ITEM_NODE_BOBBER          0
#define ITEM_NODE_BANNER          1
#define ITEM_NODE_UNLISTED        2
#define ITEM_NODE_SUB_LIST_3      3
#define ITEM_NODE_SUB_LIST_4      4
#define ITEM_NODE_SUB_LIST_5      5
#define ITEM_NODE_SETTINGS_CURSOR 7
#define ITEM_NODE_OPENING_PROMPT  8

#define BANNER_ANIM_TITLE          0
#define BANNER_ANIM_PICKER_SHOW    1
#define BANNER_ANIM_PICKER_DRAW    2
#define BANNER_ANIM_SETTINGS       3
#define BANNER_ANIM_FILE_ACTIONS   4
#define BANNER_ANIM_FILE_SLOTS     5
#define BANNER_ANIM_RECORDS_PICK   6
#define BANNER_ANIM_COPY_SOURCE    7
#define BANNER_ANIM_COPY_TARGET    8
#define BANNER_ANIM_ERASE          9

#define ITEM_NODE_KIND_SLIDES 1
#define ITEM_NODE_KIND_SHOWN  5

#define ITEM_VIEW_KIND_TITLE       0
#define ITEM_VIEW_KIND_PICKER      2
#define ITEM_VIEW_KIND_FILE_ACTION 3
#define ITEM_VIEW_KIND_FILE_PAGE   4
#define ITEM_VIEW_KIND_TITLE_FADE  6
#define ITEM_VIEW_KIND_SETTINGS    7
#define ITEM_VIEW_KIND_SLIDER      8

typedef struct Ov007ItemLayout {
    u16 kind;
    s16 homeX;
    s16 homeY;
    s16 slideX;
    s16 slideY;
} Ov007ItemLayout;

typedef struct Ov007NodeSprites {
    u8 bank;
    u8 animCount;
    char pad_02[2];
    const u8 *animIndices;
} Ov007NodeSprites;

typedef struct Ov007HitBox {
    char pad_00[4];
    s32 minX;
    s32 minY;
    s32 maxX;
    s32 maxY;
} Ov007HitBox;

typedef struct Ov007Item {
    u16 id;
    s16 half02;
    Ov007MenuState *state;
    s32 posX;
    s32 posY;

    s32 fade;

    s32 slideOut;
    s32 wiggleTimer;
    s32 wiggleFrames;

    s32 visible;
    Ov007ItemLayout *layout;
    Ov007HitBox *hitBox;
#ifdef __cplusplus
    static Ov007Item *Create(int id, Ov007ItemLayout *layout, Ov007HitBox *hitBox);
    void Destroy();
    int GetStateProgress(int flag, int lo, int hi);
    void ResetPosition();
    void SetSlidePosition(int t);
    void UpdateState();
#endif
} Ov007Item;

typedef struct Ov007ItemNode {
    Ov007Item *item;
    Ov007OamNode *node;
#ifdef __cplusplus
    static Ov007ItemNode *Create(int index);
    void Destroy();
    int PickNextState();
    void PlayModeAnim();
    void Update();
    void UpdateIdleEffects();
    void UpdateWiggle();
#endif
} Ov007ItemNode;

struct Ov007Sprite;
struct Ov007Tween;

struct Ov007Camera;

typedef struct Ov007ItemView {
    Ov007Item *item;
    struct Ov007Sprite *sprite;
    s32 pad_08;
    s32 slideT;
    struct Ov007Tween *slideTween;
    s16 slideFromX;
    s16 slideFromY;
    s16 slideToX;
    s16 slideToY;
#ifdef __cplusplus
    void ItemView_HandleTouch(void *touch);
    void Choose();
    static Ov007ItemView *Create(int id);
    void Destroy();
    void Draw(Ov007Camera *camera);
    void DrawNumber(int number);
    int PickItemState();
    void ResetSprite(Ov007Camera *camera);
    void TryChoose();
    void Update();
    void UpdateChosen();
    void UpdateFileSlot();
    void UpdateIdle();
    void UpdateLook();
#endif
} Ov007ItemView;

typedef char Ov007ItemLayout_size_must_be_0xa[sizeof(Ov007ItemLayout) == 0xa ? 1 : -1];
typedef char Ov007NodeSprites_size_must_be_0x8[sizeof(Ov007NodeSprites) == 0x8 ? 1 : -1];
typedef char Ov007HitBox_size_must_be_0x14[sizeof(Ov007HitBox) == 0x14 ? 1 : -1];
typedef char Ov007Item_size_must_be_0x2c[sizeof(Ov007Item) == 0x2c ? 1 : -1];
typedef char Ov007ItemNode_size_must_be_0x8[sizeof(Ov007ItemNode) == 0x8 ? 1 : -1];
typedef char Ov007ItemView_size_must_be_0x1c[sizeof(Ov007ItemView) == 0x1c ? 1 : -1];

#endif
