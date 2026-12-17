//cpp
#include "Ov007Display.h"
#include "nitro/os/cache.h"
#include "nitro/mi/dma.h"

extern int ParticleSprites_Update(void);
extern "C" int func_ov007_020c0b20(Ov007OamList *list, void *oam, int slot);
extern void ParticleSprites_CopyAffine(void);

/* Redraws both OAM buffers: steps the particle sprites
 * (ParticleSprites_Update), clears each buffer to hidden entries, draws its
 * node list into it, copies in the affine matrices (ParticleSprites_CopyAffine)
 * and flushes both from the data cache. */
void Display_DrawOam(Ov007Display *d) {
    ParticleSprites_Update();
    MI_DmaFill32(3, d->oamMain, 0xc0, 0x400);
    MI_DmaFill32(3, d->oamSub, 0xc0, 0x400);
    func_ov007_020c0b20(d->oamListMain, d->oamMain, 0);
    func_ov007_020c0b20(d->oamListSub, d->oamSub, 0);
    ParticleSprites_CopyAffine();
    DC_FlushRange(d->oamMain, 0x400);
    DC_FlushRange(d->oamSub, 0x400);
}
