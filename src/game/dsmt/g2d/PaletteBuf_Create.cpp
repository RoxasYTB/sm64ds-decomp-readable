#include "types.h"
#include "Ov007PaletteBuf.h"
#include "Ov007MenuMem.h"
#include "dsmt/g2d.h"

Ov007PaletteBuf *Ov007PaletteBuf::Create(const void *source) {
    Ov007PaletteBuf *buf = (Ov007PaletteBuf *)MenuMem_Alloc(0, sizeof(Ov007PaletteBuf));
    buf->source = source;
    buf->Reload();
    return buf;
}
