#ifndef NITRO_SND_COMMAND_H
#define NITRO_SND_COMMAND_H

#include "base_types.h"

typedef struct SNDCommand {
    struct SNDCommand *next;
    s32 id;
    u32 arg[4];
} SNDCommand;

#ifdef __cplusplus
extern "C" {
#endif

void SND_CommandInit(void);

#ifdef __cplusplus
}
#endif

#endif
