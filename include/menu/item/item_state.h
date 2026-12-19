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
    s16 home_x;
    s16 home_y;
    s16 slide_x;
    s16 slide_y;
} Ov007ItemLayout;

typedef struct Ov007NodeSprites {
    u8 bank;
    u8 anim_count;
    char pad_02[2];
    const u8* anim_indices;
} Ov007NodeSprites;

typedef struct Ov007HitBox {
    char pad_00[4];
    s32 min_x;
    s32 min_y;
    s32 max_x;
    s32 max_y;
} Ov007HitBox;

typedef struct Ov007Item {
    u16 id;
    s16 half02;
    Ov007MenuState* state;
    s32 pos_x;
    s32 pos_y;

    s32 fade;

    s32 slide_out;
    s32 wiggle_timer;
    s32 wiggle_frames;

    s32 visible;
    Ov007ItemLayout* layout;
    Ov007HitBox* hit_box;
#ifdef __cplusplus
    static Ov007Item* create(int id, Ov007ItemLayout* layout, Ov007HitBox* hit_box);
    void destroy();
    int get_state_progress(int flag, int lo, int hi);
    void reset_position();
    void set_slide_position(int t);
    void update_state();
#endif
} Ov007Item;

typedef struct Ov007ItemNode {
    Ov007Item* item;
    Ov007OamNode* node;
#ifdef __cplusplus
    static Ov007ItemNode* create(int index);
    void destroy();
    int pick_next_state();
    void play_mode_anim();
    void Update();
    void update_idle_effects();
    void update_wiggle();
#endif
} Ov007ItemNode;

struct Ov007Sprite;
struct Ov007Tween;

struct Ov007Camera;

typedef struct Ov007ItemView {
    Ov007Item* item;
    struct Ov007Sprite* sprite;
    s32 pad_08;
    s32 slide_t;
    struct Ov007Tween* slide_tween;
    s16 slide_from_x;
    s16 slide_from_y;
    s16 slide_to_x;
    s16 slide_to_y;
#ifdef __cplusplus
    void item_view_handle_touch(void* touch);
    void choose();
    static Ov007ItemView* create(int id);
    void destroy();
    void Draw(Ov007Camera* camera);
    void draw_number(int number);
    int pick_item_state();
    void reset_sprite(Ov007Camera* camera);
    void try_choose();
    void Update();
    void update_chosen();
    void update_file_slot();
    void update_idle();
    void update_look();
#endif
} Ov007ItemView;

typedef char Ov007ItemLayoutSizeMustBe0xa[sizeof(Ov007ItemLayout) == 0xa ? 1 : -1];
typedef char Ov007NodeSpritesSizeMustBe0x8[sizeof(Ov007NodeSprites) == 0x8 ? 1 : -1];
typedef char Ov007HitBoxSizeMustBe0x14[sizeof(Ov007HitBox) == 0x14 ? 1 : -1];
typedef char Ov007ItemSizeMustBe0x2c[sizeof(Ov007Item) == 0x2c ? 1 : -1];
typedef char Ov007ItemNodeSizeMustBe0x8[sizeof(Ov007ItemNode) == 0x8 ? 1 : -1];
typedef char Ov007ItemViewSizeMustBe0x1c[sizeof(Ov007ItemView) == 0x1c ? 1 : -1];

#endif
