#include "Ov007Work.h"

extern void Display_CopyOamBuffers(struct Ov007Display *d);
extern void Display_ApplyBgLists(struct Ov007Display *d);

void Display_Upload(void) {
    Display_CopyOamBuffers(gMenuWork->display);
    Display_ApplyBgLists(gMenuWork->display);
}
