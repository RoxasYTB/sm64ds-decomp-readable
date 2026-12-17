#include "Ov007Work.h"

extern void Display_CopyOamBuffers(struct Ov007Display *d);
extern void Display_ApplyBgLists(struct Ov007Display *d);

/* The display hook Menu_UpdateDisplay calls: Display_CopyOamBuffers loads the
 * display record's two OAM buffers and Display_ApplyBgLists uploads its main
 * and sub BG layer lists. */
void Display_Upload(void) {
    Display_CopyOamBuffers(gMenuWork->display);
    Display_ApplyBgLists(gMenuWork->display);
}
