#include "Ov007PaletteBuf.h"

#include "nitro/gx/g3x.h"
#include "dsmt/g2d.h"

void Ov007PaletteBuf::LoadToonTable() {
    G3X_SetToonTable(colors);
}
