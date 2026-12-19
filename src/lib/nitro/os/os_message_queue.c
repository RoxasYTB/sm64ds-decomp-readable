#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_threads.h"
#include "nitro/os/os_message_queue.h"

void OS_InitMessageQueue(OSMessageQueue* mq, OSMessage* msgArray, s32 msgCount)
{
    mq->queueSend = 0;
    mq->queueReceive = 0;
    mq->msgArray = msgArray;
    mq->msgCount = msgCount;
    mq->firstIndex = 0;
    mq->usedCount = 0;
}

int OS_SendMessage(OSMessageQueue* mq, OSMessage message, s32 flag_bits)
{
    OSIntrMode saved_irq = OS_DisableInterrupts();
    while (mq->msgCount <= mq->usedCount) {
        if (!(flag_bits & OS_MESSAGE_BLOCK)) {
            OS_RestoreInterrupts(saved_irq);
            return 0;
        }
        OS_SleepThread(&mq->queueSend);
    }
    {
        s32 last_index = (mq->firstIndex + mq->usedCount) % mq->msgCount;
        mq->msgArray[last_index] = message;
        mq->usedCount++;
        OS_WakeupThread(&mq->queueReceive);
        OS_RestoreInterrupts(saved_irq);
        return 1;
    }
}

int OS_ReceiveMessage(OSMessageQueue* mq, OSMessage* message, s32 flag_bits)
{
    OSIntrMode saved_irq = OS_DisableInterrupts();
    while (mq->usedCount == 0) {
        if (!(flag_bits & OS_MESSAGE_BLOCK)) {
            OS_RestoreInterrupts(saved_irq);
            return 0;
        }
        OS_SleepThread(&mq->queueReceive);
    }
    if (message != 0)
        *message = mq->msgArray[mq->firstIndex];
    mq->firstIndex = (mq->firstIndex + 1) % mq->msgCount;
    mq->usedCount--;
    OS_WakeupThread(&mq->queueSend);
    OS_RestoreInterrupts(saved_irq);
    return 1;
}
