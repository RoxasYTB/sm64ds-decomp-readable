#include "types.h"
#include "Ov007Work.h"
#include "Ov007MenuMem.h"

/* "global data": the heap name MenuMem_Alloc is handed (and does not
 * forward) */
extern char gWorkHeapName[];

extern void Work_CreateSystems(void);
extern void Work_CreateTextures(void);
extern void Work_CreatePalettes(void);
extern void Work_CreateItemViews(void);
extern void Work_CreateDisplay(void);

/* Allocates the work block and builds its parts: the settings, textures,
 * palettes, item views and item nodes. */
void Work_Create(void) {
    gMenuWork = MenuMem_Alloc(gWorkHeapName, sizeof(Ov007Work));
    Work_CreateSystems();
    Work_CreateTextures();
    Work_CreatePalettes();
    Work_CreateItemViews();
    Work_CreateDisplay();
    gMenuWork->pad_184 = 0;
}
