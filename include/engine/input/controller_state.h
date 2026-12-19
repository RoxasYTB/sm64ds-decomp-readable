#ifndef PRIVATE_CONTROLLER_INPUT_H
#define PRIVATE_CONTROLLER_INPUT_H

#include "base_types.h"

#define CONTROLLER_MODE_STANDARD  0
#define CONTROLLER_MODE_TOUCH     1
#define CONTROLLER_MODE_DUAL_HAND 2

typedef struct PadData {
    u16 held;
    u16 pressed;
} PadData;

typedef struct ControllerInput {
    s16 dx;
    s16 dy;
    u16 held;
    u16 pressed;
    s16 mag;
    s16 nx;
    s16 ny;
    s16 ang;
    u8 tx;
    u8 ty;
    u8 delay;
    u8 cnt;
    u8 touching;
    u8 pad_15;
    u8 mode;
    u8 pad_17;
} ControllerInput;

typedef char ControllerInput_size_must_be_0x18[sizeof(ControllerInput) == 0x18 ? 1 : -1];

#define PLAYER_INPUT_ATTACK      0x0001
#define PLAYER_INPUT_JUMP        0x0002
#define PLAYER_INPUT_CAM_RIGHT   0x0100
#define PLAYER_INPUT_CAM_LEFT    0x0200
#define PLAYER_INPUT_CROUCH      0x0400
#define PLAYER_INPUT_DASH        0x0800
#define PLAYER_INPUT_CAM_CENTER  0x4000
#define PLAYER_INPUT_CAMERA_VIEW 0x8000

#endif
