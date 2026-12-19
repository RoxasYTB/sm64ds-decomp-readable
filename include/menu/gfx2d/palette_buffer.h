#ifndef OV007_PALETTE_BUF_H
#define OV007_PALETTE_BUF_H

#include "base_types.h"

typedef struct MenuPaletteBuf {
    const void* source;
    u16 colors[0x20];
#ifdef __cplusplus
    static MenuPaletteBuf* create(const void* source);
    void load_toon_table();
    void reload();
#endif
} MenuPaletteBuf;

typedef char Ov007PaletteBufSizeMustBe0x44[sizeof(MenuPaletteBuf) == 0x44 ? 1 : -1];

#endif
