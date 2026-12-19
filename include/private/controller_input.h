#ifndef PRIVATE_CONTROLLER_INPUT_H
#define PRIVATE_CONTROLLER_INPUT_H

#include "types.h"

/* The per-player input records, four of each (gActivePlayerSlot indexes
 * them; see PlayerInput.h). Plain C types: some consumers are C.
 *
 * PadData is the 4-byte key word pair at gPadData (pressed is the
 * gPadDataPressed lane). dScStage_c::CheckInput reads both into the
 * controller record below.
 *
 * ControllerInput is the 0x18-byte record at gControllerInputs. CheckInput
 * fills it from the pad and the touch screen every frame and ResetInput
 * clears it; SetControllerMode and InitControllerMode write its mode byte.
 * The layout is CheckInput's; d_s_stage_methods.cpp still
 * carries it as its local PadData and CamInput. */
/* ControllerInput::mode, the save file's controllerMode (the pause and VS
 * control pages, InitControllerMode). */
#define CONTROLLER_MODE_STANDARD  0
#define CONTROLLER_MODE_TOUCH     1
#define CONTROLLER_MODE_DUAL_HAND 2

typedef struct PadData {
    u16 held;    /* 0x00 */
    u16 pressed; /* 0x02 */
} PadData;

typedef struct ControllerInput {
    s16 dx;      /* 0x00 */
    s16 dy;      /* 0x02 */
    u16 held;    /* 0x04 */
    u16 pressed; /* 0x06 */
    s16 mag;     /* 0x08 */
    s16 nx;      /* 0x0a */
    s16 ny;      /* 0x0c */
    s16 ang;     /* 0x0e */
    u8 tx;       /* 0x10 */
    u8 ty;       /* 0x11 */
    u8 delay;    /* 0x12 */
    u8 cnt;      /* 0x13 */
    u8 touching; /* 0x14 */
    u8 pad_15;
    u8 mode; /* 0x16 */
    u8 pad_17;
} ControllerInput;

typedef char ControllerInput_size_must_be_0x18[sizeof(ControllerInput) == 0x18 ? 1 : -1];

/* ControllerInput::held / pressed bits: game actions, after the button map of
   the control mode (gButtonMapsByControlMode), not raw PAD_ keys. Both camera
   buttons held together add CAM_CENTER. */
#define PLAYER_INPUT_ATTACK      0x0001
#define PLAYER_INPUT_JUMP        0x0002
#define PLAYER_INPUT_CAM_RIGHT   0x0100
#define PLAYER_INPUT_CAM_LEFT    0x0200
#define PLAYER_INPUT_CROUCH      0x0400
#define PLAYER_INPUT_DASH        0x0800
#define PLAYER_INPUT_CAM_CENTER  0x4000
#define PLAYER_INPUT_CAMERA_VIEW 0x8000   /* UpdateCameraMode: near/far camera */

#endif
