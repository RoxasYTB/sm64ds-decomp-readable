#include "Ov007Display.h"

extern void BgList_Apply(Ov007BgList *list);

/* Applies the main and sub BG layer lists (BgList_Apply). */
void Display_ApplyBgLists(Ov007Display *d) {
    BgList_Apply(d->bgListMain);
    BgList_Apply(d->bgListSub);
}
