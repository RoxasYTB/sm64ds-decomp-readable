#ifndef NITRO_MI_DMA_H
#define NITRO_MI_DMA_H

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*MIDmaCallback)(void *);

void MI_DmaFill32(unsigned int, void *, unsigned int, unsigned int);
void MI_DmaCopy32(unsigned int, const void *, void *, unsigned int);
void MI_DmaCopy16(unsigned int, const void *, void *, unsigned int);
void MI_DmaFill32Async(unsigned int, void *, unsigned int, unsigned int, MIDmaCallback, void *);
void MI_DmaCopy32Async(unsigned int, const void *, void *, unsigned int, MIDmaCallback, void *);
void MI_WaitDma(unsigned int);
void MI_StopDma(unsigned int);

#define MI_DmaClear32(dmaNo, dest, size) MI_DmaFill32((dmaNo), (dest), 0, (size))
#define MI_DmaClear32Async(dmaNo, dest, size, callback, arg) \
    MI_DmaFill32Async((dmaNo), (dest), 0, (size), (callback), (arg))

void MI_SendGXCommand(unsigned int, const void *, unsigned int);
void MI_SendGXCommandAsync(unsigned int, const void *, unsigned int, MIDmaCallback, void *);

void MIi_DmaSetParams(unsigned int, unsigned int, unsigned int, unsigned int);

#ifdef __cplusplus
}
#endif

#endif
