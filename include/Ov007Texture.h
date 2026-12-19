#ifndef OV007_TEXTURE_H
#define OV007_TEXTURE_H

#include "types.h"

#define OV007_TEXTURE_HAS_TEXELS  0x1
#define OV007_TEXTURE_HAS_PALETTE 0x2

typedef struct Ov007Texture {
    u32 flags;
    u32 fmt;
    const void *texSrc;
    u32 texSize;
    u32 texAddr;
    u32 sizeS;
    u32 sizeT;
    const void *plttSrc;
    u32 plttSize;
    u32 plttAddr;
    u16 plttColorCount;
#ifdef __cplusplus
    void ClearRecord();
    void FreeRecord();
    void UploadToVram();
    void BindTexImageParam(u32 texGen, u32 repeat, u32 flip, u32 color0);
#endif
} Ov007Texture;

typedef char Ov007Texture_size_must_be_0x2c[sizeof(Ov007Texture) == 0x2c ? 1 : -1];

#endif
