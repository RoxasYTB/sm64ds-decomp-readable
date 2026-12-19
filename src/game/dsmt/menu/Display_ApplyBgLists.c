#include "Ov007Display.h"

extern void BgList_Apply(Ov007BgList *list);

void Display_ApplyBgLists(Ov007Display *display) {
    BgList_Apply(display->bgListMain);
    BgList_Apply(display->bgListSub);
}
