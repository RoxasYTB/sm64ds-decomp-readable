#ifndef OV007_PAD_H
#define OV007_PAD_H

#include "base_types.h"

#define PAD_NUM_BUTTONS 12

typedef struct Ov007Pad {
    u16 keys;
    u16 prevKeys;

    u32 heldFrames[PAD_NUM_BUTTONS];

    u32 releasedFrames[PAD_NUM_BUTTONS];

    int inputLock;

    s8 dirX;
    s8 prevDirX;
    s8 dirY;
    s8 prevDirY;
    s8 shoulder;
    s8 prevShoulder;
    char pad_6e[2];
#ifdef __cplusplus
    void Clear();
    void ClearFrameCounts();
    static Ov007Pad *Create(void);
    void Update(u16 *src);
#endif
} Ov007Pad;

static inline int Pad_GetInputLock(const Ov007Pad *pad) {
    return pad->inputLock;
}

typedef char Ov007Pad_size_must_be_0x70[sizeof(Ov007Pad) == 0x70 ? 1 : -1];

#endif
