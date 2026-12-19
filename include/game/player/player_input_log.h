#ifndef PRIVATE_PLAYER_INPUT_RECORD_H
#define PRIVATE_PLAYER_INPUT_RECORD_H

#include "nitro/spi/spi_touch_panel.h"

#define INPUT_RECORD_WAITING        0x0001
#define INPUT_RECORD_HANDSHAKE      0x1000
#define INPUT_RECORD_LOAD_SIGNAL    0x2000
#define INPUT_RECORD_LOAD_REQUEST   0x4000
#define INPUT_RECORD_PRESENT        0x8000

typedef struct PlayerInputRecord {
    s32 frame;
    TPData touch;

    u16 flags;
    u16 keys;
    u16 inputYaw;

    u8 settings[0x11];
    u8 pad23;
} PlayerInputRecord;

typedef char PlayerInputRecord_size_must_be_0x24[sizeof(PlayerInputRecord) == 0x24 ? 1 : -1];

extern PlayerInputRecord gLocalInputRecord;
extern PlayerInputRecord gPlayerInputRecords[4];

#endif
