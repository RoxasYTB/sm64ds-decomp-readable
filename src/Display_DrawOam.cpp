//cpp
#include "Ov007Display.h"
#include "nitro/os/cache.h"
#include "nitro/mi/dma.h"

#define OAM_DMA_CHANNEL   3
#define OAM_HIDDEN_ENTRY  0xc0  /* the fill word of the OAM buffers: attr0 0x00c0, entries hidden */
#define OAM_BUFFER_SIZE   0x400 /* 128 entries of 8 bytes */

extern int ParticleSprites_Update(void);
extern "C" int OamList_Draw(Ov007OamList *list, void *oam, int slot);
extern void ParticleSprites_CopyAffine(void);

/* Redraws both OAM buffers: steps the particle sprites
 * (ParticleSprites_Update), clears each buffer to hidden entries, draws its
 * node list into it, copies in the affine matrices (ParticleSprites_CopyAffine)
 * and flushes both from the data cache. */
void Display_DrawOam(Ov007Display *d) {
    ParticleSprites_Update();
    MI_DmaFill32(OAM_DMA_CHANNEL, d->oamMain, OAM_HIDDEN_ENTRY, OAM_BUFFER_SIZE);
    MI_DmaFill32(OAM_DMA_CHANNEL, d->oamSub, OAM_HIDDEN_ENTRY, OAM_BUFFER_SIZE);
    OamList_Draw(d->oamListMain, d->oamMain, 0);
    OamList_Draw(d->oamListSub, d->oamSub, 0);
    ParticleSprites_CopyAffine();
    DC_FlushRange(d->oamMain, OAM_BUFFER_SIZE);
    DC_FlushRange(d->oamSub, OAM_BUFFER_SIZE);
}
