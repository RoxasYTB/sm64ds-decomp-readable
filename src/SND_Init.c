#include "types.h"
#include "nitro/snd/alarm.h"
#include "nitro/snd/command.h"

extern s32 sSndInitialized;

void SND_Init(void) {
    if (sSndInitialized)
        return;
    sSndInitialized = 1;
    SND_CommandInit();
    SND_AlarmInit();
}
