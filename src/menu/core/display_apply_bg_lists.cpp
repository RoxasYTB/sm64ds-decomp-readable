#include "menu/core/menu_display.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu.h"

void Ov007Display::ApplyBgLists() {
    bgListMain->Apply();
    bgListSub->Apply();
}
