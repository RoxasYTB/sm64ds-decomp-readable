#include "Ov007Display.h"
#include "dsmt/g2d.h"
#include "dsmt/menu.h"

void Ov007Display::ApplyBgLists() {
    bgListMain->Apply();
    bgListSub->Apply();
}
