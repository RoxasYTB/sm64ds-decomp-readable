#ifndef OV007_BG_LAYER_H
#define OV007_BG_LAYER_H

#include "base_types.h"

typedef struct MenuBgLayer {
    int bg;
    int priority;
    int visible;

    int dirty;
    void* screen;
    void* source;
    int screen_offset;
    u16 width;
    u16 height;
    int fine_scroll_x;
    int fine_scroll_y;
    int scroll_x;
    int scroll_y;
    struct MenuBgLayer* next;
    struct MenuBgLayer* prev;
#ifdef __cplusplus
    void reset();
    void scroll(int x, int y, u16 tile);
    void upload(int engines);
#endif
} MenuBgLayer;

typedef char Ov007BgLayerSizeMustBe0x38[sizeof(MenuBgLayer) == 0x38 ? 1 : -1];

#define OV007_BG0 0
#define OV007_BG1 1
#define OV007_BG2 2
#define OV007_BG3 3
#define OV007_NUM_BGS 4
#define BG_LIST_MASK_ALL 0x1f
#define BG_PRIORITY_MAX 3
#define BG_ENGINE_MAIN 1
#define BG_ENGINE_SUB  2

typedef struct MenuBgList {
    int engines;
    int mask;
    MenuBgLayer* head;
    MenuBgLayer* tail;
#ifdef __cplusplus
    void append(MenuBgLayer* layer);
    void apply();
    void clear();
    static MenuBgList* create(int engines, int mask);
#endif
} MenuBgList;

#endif
