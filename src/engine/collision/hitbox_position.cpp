#include "engine/collision/hitbox_position.h"

extern "C" {
extern unsigned short sPrintGlyphTileBase;
}

dCcPos_c::dCcPos_c()
{
}

dCcPos_c::~dCcPos_c()
{
}

Vector3 &dCcPos_c::GetPos()
{
    return pos;
}

u32 dCcPos_c::GetOwnerID()
{
    return 0;
}

void dCcPos_c::Init(const Vector3 &pos, fx32 radius, fx32 height, u32 flags, u32 vulnFlags) {
    this->pos.x = pos.x;
    this->pos.y = pos.y;
    this->pos.z = pos.z;
    dCc_c::Init(radius, height, flags, vulnFlags);
}

extern "C" void PutPrintGlyph(unsigned short *dst, int glyph) {
    *dst = (sPrintGlyphTileBase + glyph);
}
