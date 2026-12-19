#ifndef PLAYER_INPUT_H
#define PLAYER_INPUT_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TouchInfo {
    u8 held;
    u8 edge; 
    u8 x;
    u8 y;
} TouchInfo;

extern TouchInfo gTouchInfo[4];
extern u8 gActivePlayerSlot;

#ifdef __cplusplus
}
#endif

#endif
