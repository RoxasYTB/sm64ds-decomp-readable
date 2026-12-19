#include "Ov007Work.h"
#include "dsmt/menu.h"

void Display_Upload(void) {
    gMenuWork->display->CopyOamBuffers();
    gMenuWork->display->ApplyBgLists();
}
