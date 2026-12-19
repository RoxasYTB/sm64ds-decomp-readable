#ifndef NITRO_OS_MESSAGE_H
#define NITRO_OS_MESSAGE_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define OS_MESSAGE_NOBLOCK 0
#define OS_MESSAGE_BLOCK 1

typedef void *OSMessage;

typedef struct OSMessageQueue {
    u16 queueSend;
    u16 queueReceive;
    OSMessage *msgArray;
    s32 msgCount;
    s32 firstIndex;
    s32 usedCount;
} OSMessageQueue;

typedef char OSMessageQueue_size_must_be_0x14[sizeof(OSMessageQueue) == 0x14 ? 1 : -1];

void OS_InitMessageQueue(OSMessageQueue *, OSMessage *, s32);
int OS_SendMessage(OSMessageQueue *, OSMessage, s32);
int OS_ReceiveMessage(OSMessageQueue *, OSMessage *, s32);

#ifdef __cplusplus
}
#endif

#endif
