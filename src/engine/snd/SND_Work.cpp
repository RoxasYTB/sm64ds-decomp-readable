#include "types.h"
#include "nitro/os/cache.h"

extern "C" {
#define SND_PLAYER_COUNT 16
#define SND_PLAYER_VARIABLE_COUNT 16
#define SND_GLOBAL_VARIABLE_COUNT 16
#define SND_DEFAULT_VARIABLE -1

typedef struct SNDSharedPlayer {
    s16 variable[SND_PLAYER_VARIABLE_COUNT];
    u32 tickCounter;
} SNDSharedPlayer;

typedef struct SNDSharedWork {
    u32 finishCommandTag;
    u32 playerStatus;
    u16 channelStatus;
    u16 captureStatus;
    u32 padding[5];
    SNDSharedPlayer player[SND_PLAYER_COUNT];
    s16 globalVariable[SND_GLOBAL_VARIABLE_COUNT];
} SNDSharedWork;

extern SNDSharedWork *SNDi_SharedWork;

u32 SND_GetPlayerStatus(void) {
    DC_InvalidateRange(SNDi_SharedWork, sizeof(SNDSharedWork));
    return SNDi_SharedWork->playerStatus;
}

u32 SNDi_GetFinishedCommandTag(void) {
    DC_InvalidateRange(SNDi_SharedWork, sizeof(SNDSharedWork));
    return SNDi_SharedWork->finishCommandTag;
}

void SNDi_InitSharedWork(SNDSharedWork *sw) {
    int i, j;

    sw->playerStatus = 0;
    sw->channelStatus = 0;
    sw->captureStatus = 0;
    sw->finishCommandTag = 0;

    for (i = 0; i < SND_PLAYER_COUNT; i++) {
        sw->player[i].tickCounter = 0;
        for (j = 0; j < SND_PLAYER_VARIABLE_COUNT; j++)
            sw->player[i].variable[j] = SND_DEFAULT_VARIABLE;
    }

    for (j = 0; j < SND_GLOBAL_VARIABLE_COUNT; j++)
        sw->globalVariable[j] = SND_DEFAULT_VARIABLE;

    DC_FlushRange(sw, sizeof(SNDSharedWork));
}
}
