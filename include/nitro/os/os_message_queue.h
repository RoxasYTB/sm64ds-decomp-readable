#ifndef NITRO_OS_MESSAGE_H
#define NITRO_OS_MESSAGE_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define OS_MESSAGE_NOBLOCK 0
#define OS_MESSAGE_BLOCK 1

typedef void* OSMessage;

typedef struct OSMessageQueue {
    u16 queue_send;
    u16 queue_receive;
    OSMessage* msg_array;
    s32 msg_count;
    s32 first_index;
    s32 used_count;
} OSMessageQueue;

typedef char OSMessageQueueSizeMustBe0x14[sizeof(OSMessageQueue) == 0x14 ? 1 : -1];

void OS_InitMessageQueue(OSMessageQueue*, OSMessage*, s32);
int OS_SendMessage(OSMessageQueue*, OSMessage, s32);
int OS_ReceiveMessage(OSMessageQueue*, OSMessage*, s32);

#ifdef __cplusplus
}
#endif

#endif
