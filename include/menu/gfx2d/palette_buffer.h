#ifndef OV007_PALETTE_BUF_H
#define OV007_PALETTE_BUF_H

#include "base_types.h"

typedef struct Ov007PaletteBuf {
    const void *source;
    u16 colors[0x20];
#ifdef __cplusplus
    static Ov007PaletteBuf *create(const void *source);
    void load_toon_table();
    void reload();
#endif
} Ov007PaletteBuf;

typedef char Ov007PaletteBufSizeMustBe0x44[sizeof(Ov007PaletteBuf) == 0x44 ? 1 : -1];

#endif
