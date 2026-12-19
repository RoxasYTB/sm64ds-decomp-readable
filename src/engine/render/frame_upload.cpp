#include "menu/core/menu_work.h"
#include "menu/core/menu.h"

void Display_Upload(void) {
    gMenuWork->display->CopyOamBuffers();
    gMenuWork->display->ApplyBgLists();
}
