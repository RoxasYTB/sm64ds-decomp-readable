#include "base_types.h"
#include "nitro/hw/io_registers.h"
#include "nitro/mi/mi_dma_transfer.h"
#include "nitro/os/os_cpu_mode.h"

#define GXFIFO_DMA_CHUNK_MAX 0x1d8

#define DMA_CONTROL_DEST_FIXED (2u << 21)
#define GXFIFO_DMA_CONTROL (DMA_CONTROL_ENABLE | DMA_CONTROL_32_BIT | DMA_CONTROL_DEST_FIXED)

void MI_SendGXCommand(u32 dmaNo, const void* src, u32 command_length)
{
    volatile u32* dma_ctrl;
    u32 current_src;
    u32 chunk;

    if (command_length == 0)
        return;

    dma_ctrl = REG_DMA_CNT_PTR(dmaNo);

    while (*dma_ctrl & DMA_CONTROL_ENABLE)
        ;

    current_src = (u32)src;
    while (command_length != 0) {
        chunk = command_length > GXFIFO_DMA_CHUNK_MAX ? GXFIFO_DMA_CHUNK_MAX : command_length;
        MIi_DmaSetParams(dmaNo, current_src, (u32)&REG_GXFIFO, GXFIFO_DMA_CONTROL | (chunk >> 2));
        command_length -= chunk;
        current_src += chunk;
    }

    while (*dma_ctrl & DMA_CONTROL_ENABLE)
        ;
}

typedef struct DMAChannelRegs {
    vu32 src;
    vu32 dest;
    vu32 ctrl;
} DMAChannelRegs;

void MIi_DmaSetParams(u32 channel, u32 src, u32 dest, u32 ctrl)
{
    OSIntrMode state = OS_DisableInterrupts();
    DMAChannelRegs* reg = (DMAChannelRegs*)REG_DMA_BASE + channel;

    reg->src = src;
    reg->dest = dest;
    reg->ctrl = ctrl;

    OS_RestoreInterrupts(state);
}

typedef struct DMAChannelRegsWait {
    u32 src;
    u32 dst;
    u32 cnt;
} DMAChannelRegsWait;

void MIi_DmaSetParams_wait(u32 channel, u32 src, u32 dst, u32 cnt)
{
    volatile DMAChannelRegsWait* reg;
    OSIntrMode saved_state;

    saved_state = OS_DisableInterrupts();

    reg = (DMAChannelRegsWait*)REG_DMA_BASE + channel;
    reg->src = src;
    reg->dst = dst;
    reg->cnt = cnt;

    REG_DMA_BASE[0];
    REG_DMA_BASE[0];

    OS_RestoreInterrupts(saved_state);
}
