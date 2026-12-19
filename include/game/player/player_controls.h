#ifndef PLAYER_INPUT_H
#define PLAYER_INPUT_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TouchSample {
    u8 held;
    u8 edge;
    u8 x;
    u8 y;
} TouchSample;

extern TouchSample g_touch_info[4];
extern u8 g_active_player_slot;

#ifdef __cplusplus
}
#endif

#endif
