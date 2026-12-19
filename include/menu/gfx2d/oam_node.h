#ifndef OV007_OAM_NODE_H
#define OV007_OAM_NODE_H

#include "base_types.h"
#include "menu/gfx2d/sprite_bank.h"

#define OAM_PRIORITY_MAX  3
#define OAM_PRIORITY_NONE 4

struct MenuCellAnim;

typedef struct MenuOamNode {
    int x;
    int y;
    int visible;
    int flip;
    int mosaic;
    u8 priority;
    s8 affine_index;
    char pad_16[2];

    MenuCellAnim** anims;
    u8 anim_count;
    u8 anim_index;
    char pad_1e[2];
    int mode;
    int rev;

    int paused;
    short frame;
    short tick;
    int changed;
    struct MenuOamNode* owner;
    struct MenuOamNode* head;
    struct MenuOamNode* next;
    struct MenuOamNode* prev;
#ifdef __cplusplus
    static MenuOamNode* create(int n);
    void destroy();
    void reset();
    void step_anim(MenuCellAnim* anim);
#endif
} MenuOamNode;

typedef struct MenuOamList {
    MenuOamNode* head;
    MenuOamNode* tail;
    char pad_08[4];
#ifdef __cplusplus
    void append(MenuOamNode* node);
    void clear();
    static MenuOamList* create(void);
#endif
} MenuOamList;

typedef char Ov007OamNodeSizeMustBe0x44[sizeof(MenuOamNode) == 0x44 ? 1 : -1];
typedef char Ov007OamListSizeMustBe0xc[sizeof(MenuOamList) == 0xc ? 1 : -1];

#endif
