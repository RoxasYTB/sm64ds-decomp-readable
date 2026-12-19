#ifndef OV007_BG_LAYER_H
#define OV007_BG_LAYER_H

#include "base_types.h"

typedef struct Ov007BgLayer {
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
    struct Ov007BgLayer* next;
    struct Ov007BgLayer* prev;
#ifdef __cplusplus
    void Reset();
    void scroll(int x, int y, u16 tile);
    void upload(int engines);
#endif
} Ov007BgLayer;

typedef char Ov007BgLayerSizeMustBe0x38[sizeof(Ov007BgLayer) == 0x38 ? 1 : -1];

#define OV007_BG0 0
#define OV007_BG1 1
#define OV007_BG2 2
#define OV007_BG3 3
#define OV007_NUM_BGS 4
#define BG_LIST_MASK_ALL 0x1f
#define BG_PRIORITY_MAX 3
#define BG_ENGINE_MAIN 1
#define BG_ENGINE_SUB  2

typedef struct Ov007BgList {
    int engines;
    int mask;
    Ov007BgLayer* head;
    Ov007BgLayer* tail;
#ifdef __cplusplus
    void append(Ov007BgLayer* layer);
    void apply();
    void clear();
    static Ov007BgList* create(int engines, int mask);
#endif
} Ov007BgList;

#endif
