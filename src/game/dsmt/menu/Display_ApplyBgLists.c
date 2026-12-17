#include "Ov007Display.h"

extern void BgList_Apply(Ov007BgList *list);

/* Applies the main and sub BG layer lists (BgList_Apply). */
void Display_ApplyBgLists(Ov007Display *display) {
    BgList_Apply(display->bgListMain);
    BgList_Apply(display->bgListSub);
}
