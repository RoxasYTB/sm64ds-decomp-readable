#ifndef OV007_PALETTE_BUF_H
#define OV007_PALETTE_BUF_H

#include "base_types.h"

typedef struct Ov007PaletteBuf {
    const void *source;
    u16 colors[0x20];
#ifdef __cplusplus
    static Ov007PaletteBuf *Create(const void *source);
    void LoadToonTable();
    void Reload();
#endif
} Ov007PaletteBuf;

typedef char Ov007PaletteBuf_size_must_be_0x44[sizeof(Ov007PaletteBuf) == 0x44 ? 1 : -1];

#endif
