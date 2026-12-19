#include "types.h"
#include "Ov007Work.h"
#include "Ov007MenuMem.h"

extern char gWorkHeapName[];

extern void Work_CreateSystems(void);
extern void Work_CreateTextures(void);
extern void Work_CreatePalettes(void);
extern void Work_CreateItemViews(void);
extern void Work_CreateDisplay(void);

void Work_Create(void) {
    gMenuWork = MenuMem_Alloc(gWorkHeapName, sizeof(Ov007Work));
    Work_CreateSystems();
    Work_CreateTextures();
    Work_CreatePalettes();
    Work_CreateItemViews();
    Work_CreateDisplay();
    gMenuWork->pad_184 = 0;
}
