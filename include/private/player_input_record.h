#ifndef PRIVATE_PLAYER_INPUT_RECORD_H
#define PRIVATE_PLAYER_INPUT_RECORD_H

#include "nitro/spi/tp.h"

/* One frame's input as the link exchanges it, 0x24 bytes. Link_Step
 * samples this console's into gLocalInputRecord every frame; gPlayerInputRecords holds
 * the four players' (Link_Init clears all 0x90 bytes). The layout is
 * Link_Step's. Every user is in src/engine/link/Link.cpp. */
/* PlayerInputRecord.flags bits. */
#define INPUT_RECORD_WAITING        0x0001 /* waiting for the others: Link_Init, the profile exchange */
#define INPUT_RECORD_HANDSHAKE      0x1000 /* Link_RaiseHandshakeFlag, Link_PollHandshake */
#define INPUT_RECORD_LOAD_SIGNAL    0x2000 /* player 0: every present child asked to load */
#define INPUT_RECORD_LOAD_REQUEST   0x4000 /* Link_RaiseLoadRequest, Link_DropLoadRequest */
#define INPUT_RECORD_PRESENT        0x8000 /* set every frame by Link_Step */

typedef struct PlayerInputRecord {
    s32 frame;    /* 0x00 -- counted up once per frame by Link_Step */
    TPData touch; /* 0x04 -- the calibrated sample ReadTouchPanel returns */
    /* 0x0c -- 0x8000 set every frame (Link_Step), 0x4000 the load request
     * (Link_RaiseLoadRequest, Link_DropLoadRequest), 0x1000 the link handshake
     * (Link_RaiseHandshakeFlag, Link_PollHandshake), bit 0 a handshake wait (Link_Init) */
    u16 flags;
    u16 keys;          /* 0x0e -- pressed buttons */
    u16 inputYaw;      /* 0x10 -- the camera's input yaw (Link_SetLocalInputYaw) */
    /* 0x12 -- the link settings bytes (LinkSettings.h: GetLinkByte,
     * SetLinkByte); the last is the desync check (LINK_BYTE_SYNC_*) */
    u8 settings[0x11];
    u8 pad23; /* 0x23 -- never read or written */
} PlayerInputRecord;

typedef char PlayerInputRecord_size_must_be_0x24[sizeof(PlayerInputRecord) == 0x24 ? 1 : -1];

extern PlayerInputRecord gLocalInputRecord;    /* this console's */
extern PlayerInputRecord gPlayerInputRecords[4]; /* the four players' */

#endif
