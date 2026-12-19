#include "base_types.h"
#include "nitro/snd/snd_alarms.h"
#include "nitro/snd/snd_commands.h"

extern s32 sSndInitialized;

void SND_Init(void)
{
    if (sSndInitialized)
        return;
    sSndInitialized = 1;
    SND_CommandInit();
    SND_AlarmInit();
}
