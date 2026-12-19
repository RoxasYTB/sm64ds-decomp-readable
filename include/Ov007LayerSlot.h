#ifndef OV007_LAYER_SLOT_H
#define OV007_LAYER_SLOT_H

#include "types.h"

/* A reconstructed layout and name, not recovered class identity. */

struct Ov007MenuState;
struct Ov007BgLayer;

/* The 0xc-byte layer slot LayerSlot_Create builds around one of the
 * display's BG layers. Work_CreateDisplay keeps the eight in
 * Ov007Work::layerSlots, LayerSlot_Update updates one per frame and
 * LayerSlot_Destroy frees one. */
/* The eight layer slots' indices (Work_CreateDisplay, Ov007LayerSlot::kind), by what
 * LayerSlot_Create and LayerSlot_Update do with each. */
#define LAYER_SLOT_MAIN_FOLLOW   1 /* main list; keeps the loaded screen as its source */
#define LAYER_SLOT_TITLE_SHAKE   2 /* sub list; the title's shaking layer */
#define LAYER_SLOT_SUB_PLAIN_3   3 /* sub list, appended as loaded */
#define LAYER_SLOT_SUB_PLAIN_4   4
#define LAYER_SLOT_FILE_BACKDROP 5 /* sub list; starts blank-filled */
#define LAYER_SLOT_MAIN_TEXT     6 /* main list; MenuText's main message screen */
#define LAYER_SLOT_SUB_TEXT      7 /* sub list; MenuText's sub message screen */
#define LAYER_SCREEN_BYTES       0x800 /* the screen buffer slots 1 and 5 allocate */
#define LAYER_FILL_ROWS          24
#define LAYER_FILL_TILE          0x300 /* the blank tile of the file select backdrop fill; the second fill uses the next one */

typedef struct Ov007LayerSlot {
    struct Ov007MenuState *state; /* 0x00: MenuState_Create(0) */
    struct Ov007BgLayer *layer;   /* 0x04: the layer BgLayer_Scroll scrolls */
    u8 kind;                      /* 0x08: Work_CreateDisplay's slot index, 0..7 */
} Ov007LayerSlot;

typedef char Ov007LayerSlot_size_must_be_0xc[sizeof(Ov007LayerSlot) == 0xc ? 1 : -1];

#endif
