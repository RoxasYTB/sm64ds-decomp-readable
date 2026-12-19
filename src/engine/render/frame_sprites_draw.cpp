#include "menu/core/menu_display.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/mi/mi_dma_transfer.h"

#define OAM_DMA_CHANNEL   3
#define OAM_HIDDEN_ENTRY  0xc0
#define OAM_BUFFER_SIZE   0x400

extern int particle_sprites_update(void);
extern "C" int oam_list_draw(Ov007OamList* list, void* oam, int slot);
extern void particle_sprites_copy_affine(void);

void display_draw_oam(Ov007Display* d)
{
    particle_sprites_update();
    MI_DmaFill32(OAM_DMA_CHANNEL, d->oam_main, OAM_HIDDEN_ENTRY, OAM_BUFFER_SIZE);
    MI_DmaFill32(OAM_DMA_CHANNEL, d->oam_sub, OAM_HIDDEN_ENTRY, OAM_BUFFER_SIZE);
    oam_list_draw(d->oam_list_main, d->oam_main, 0);
    oam_list_draw(d->oam_list_sub, d->oam_sub, 0);
    particle_sprites_copy_affine();
    DC_FlushRange(d->oam_main, OAM_BUFFER_SIZE);
    DC_FlushRange(d->oam_sub, OAM_BUFFER_SIZE);
}
