#ifndef OV007_LAYER_SLOT_H
#define OV007_LAYER_SLOT_H

#include "base_types.h"

struct MenuMenuState;
struct MenuBgLayer;

#define LAYER_SLOT_MAIN_FOLLOW   1
#define LAYER_SLOT_TITLE_SHAKE   2
#define LAYER_SLOT_SUB_PLAIN_3   3
#define LAYER_SLOT_SUB_PLAIN_4   4
#define LAYER_SLOT_FILE_BACKDROP 5
#define LAYER_SLOT_MAIN_TEXT     6
#define LAYER_SLOT_SUB_TEXT      7
#define LAYER_SCREEN_BYTES       0x800
#define LAYER_FILL_ROWS          24
#define LAYER_FILL_TILE          0x300

typedef struct MenuLayerSlot {
    struct MenuMenuState* state;
    struct MenuBgLayer* layer;
    u8 kind;
#ifdef __cplusplus
    static MenuLayerSlot* create(int type, MenuBgLayer* layer);
    void destroy();
    void refresh_frame();
#endif
} MenuLayerSlot;

typedef char Ov007LayerSlotSizeMustBe0xc[sizeof(MenuLayerSlot) == 0xc ? 1 : -1];

#endif
