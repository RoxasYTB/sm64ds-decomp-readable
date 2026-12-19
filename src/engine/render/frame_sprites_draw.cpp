#include "menu/core/menu_display.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/mi/mi_dma_transfer.h"

#define OAM_DMA_CHANNEL   3
#define OAM_HIDDEN_ENTRY  0xc0
#define OAM_BUFFER_SIZE   0x400

extern int ParticleSprites_Update(void);
extern "C" int OamList_Draw(Ov007OamList *list, void *oam, int slot);
extern void ParticleSprites_CopyAffine(void);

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
