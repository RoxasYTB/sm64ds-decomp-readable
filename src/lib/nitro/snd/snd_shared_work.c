#include "base_types.h"
#include "nitro/os/os_cache_ops.h"

#define SND_PLAYER_COUNT 16
#define SND_PLAYER_VARIABLE_COUNT 16
#define SND_GLOBAL_VARIABLE_COUNT 16
#define SND_DEFAULT_VARIABLE -1

typedef struct SNDSharedPlayer {
    s16 variable[SND_PLAYER_VARIABLE_COUNT];
    u32 tick_counter;
} SNDSharedPlayer;

typedef struct SNDSharedWork {
    u32 finish_command_tag;
    u32 player_status;
    u16 channel_status;
    u16 capture_status;
    u32 padding[5];
    SNDSharedPlayer player[SND_PLAYER_COUNT];
    s16 global_variable[SND_GLOBAL_VARIABLE_COUNT];
} SNDSharedWork;

extern SNDSharedWork* SNDi_SharedWork;

u32 SND_GetPlayerStatus(void)
{
    DC_InvalidateRange(SNDi_SharedWork, sizeof(SNDSharedWork));
    return SNDi_SharedWork->player_status;
}

u32 SNDi_GetFinishedCommandTag(void)
{
    DC_InvalidateRange(SNDi_SharedWork, sizeof(SNDSharedWork));
    return SNDi_SharedWork->finish_command_tag;
}

void SNDi_InitSharedWork(SNDSharedWork* sw)
{
    int i, j;

    sw->player_status = 0;
    sw->channel_status = 0;
    sw->capture_status = 0;
    sw->finish_command_tag = 0;

    for (i = 0; i < SND_PLAYER_COUNT; i++) {
        sw->player[i].tick_counter = 0;
        for (j = 0; j < SND_PLAYER_VARIABLE_COUNT; j++)
            sw->player[i].variable[j] = SND_DEFAULT_VARIABLE;
    }

    for (j = 0; j < SND_GLOBAL_VARIABLE_COUNT; j++)
        sw->global_variable[j] = SND_DEFAULT_VARIABLE;

    DC_FlushRange(sw, sizeof(SNDSharedWork));
}
