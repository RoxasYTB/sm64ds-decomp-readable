#ifndef OV007_OAM_NODE_H
#define OV007_OAM_NODE_H

#include "base_types.h"
#include "menu/gfx2d/sprite_bank.h"

#define OAM_PRIORITY_MAX  3
#define OAM_PRIORITY_NONE 4

struct Ov007CellAnim;

typedef struct Ov007OamNode {
    int x;
    int y;
    int visible;
    int flip;
    int mosaic;
    u8 priority;
    s8 affineIndex;
    char pad_16[2];

    Ov007CellAnim **anims;
    u8 animCount;
    u8 animIndex;
    char pad_1e[2];
    int mode;
    int rev;

    int paused;
    short frame;
    short tick;
    int changed;
    struct Ov007OamNode *owner;
    struct Ov007OamNode *head;
    struct Ov007OamNode *next;
    struct Ov007OamNode *prev;
#ifdef __cplusplus
    static Ov007OamNode *Create(int n);
    void Destroy();
    void Reset();
    void StepAnim(Ov007CellAnim *anim);
#endif
} Ov007OamNode;

typedef struct Ov007OamList {
    Ov007OamNode *head;
    Ov007OamNode *tail;
    char pad_08[4];
#ifdef __cplusplus
    void Append(Ov007OamNode *node);
    void Clear();
    static Ov007OamList *Create(void);
#endif
} Ov007OamList;

typedef char Ov007OamNode_size_must_be_0x44[sizeof(Ov007OamNode) == 0x44 ? 1 : -1];
typedef char Ov007OamList_size_must_be_0xc[sizeof(Ov007OamList) == 0xc ? 1 : -1];

#endif
