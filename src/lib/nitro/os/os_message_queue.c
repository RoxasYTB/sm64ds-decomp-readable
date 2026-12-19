#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_threads.h"
#include "nitro/os/os_message_queue.h"

void OS_InitMessageQueue(OSMessageQueue* mq, OSMessage* msg_array, s32 msg_count)
{
    mq->queue_send = 0;
    mq->queue_receive = 0;
    mq->msg_array = msg_array;
    mq->msg_count = msg_count;
    mq->first_index = 0;
    mq->used_count = 0;
}

int OS_SendMessage(OSMessageQueue* mq, OSMessage message, s32 flag_bits)
{
    OSIntrMode saved_irq = OS_DisableInterrupts();
    while (mq->msg_count <= mq->used_count) {
        if (!(flag_bits & OS_MESSAGE_BLOCK)) {
            OS_RestoreInterrupts(saved_irq);
            return 0;
        }
        OS_SleepThread(&mq->queue_send);
    }
    {
        s32 last_index = (mq->first_index + mq->used_count) % mq->msg_count;
        mq->msg_array[last_index] = message;
        mq->used_count++;
        OS_WakeupThread(&mq->queue_receive);
        OS_RestoreInterrupts(saved_irq);
        return 1;
    }
}

int OS_ReceiveMessage(OSMessageQueue* mq, OSMessage* message, s32 flag_bits)
{
    OSIntrMode saved_irq = OS_DisableInterrupts();
    while (mq->used_count == 0) {
        if (!(flag_bits & OS_MESSAGE_BLOCK)) {
            OS_RestoreInterrupts(saved_irq);
            return 0;
        }
        OS_SleepThread(&mq->queue_receive);
    }
    if (message != 0)
        *message = mq->msg_array[mq->first_index];
    mq->first_index = (mq->first_index + 1) % mq->msg_count;
    mq->used_count--;
    OS_WakeupThread(&mq->queue_send);
    OS_RestoreInterrupts(saved_irq);
    return 1;
}
