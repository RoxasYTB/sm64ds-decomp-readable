#include "engine/collision/hitbox_position.h"

extern "C" {
extern unsigned short s_print_glyph_tile_base;
}

dCcPos_c::dCcPos_c()
{ }

dCcPos_c::~dCcPos_c()
{ }

Vector3& dCcPos_c::get_pos()
{
    return pos;
}

u32 dCcPos_c::get_owner_id()
{
    return 0;
}

void dCcPos_c::init(const Vector3& pos, fx32 radius, fx32 height, u32 flags, u32 vuln_flags)
{
    this->pos.x = pos.x;
    this->pos.y = pos.y;
    this->pos.z = pos.z;
    dCc_c::init(radius, height, flags, vuln_flags);
}

extern "C" void put_print_glyph(unsigned short* dst, int glyph)
{
    *dst = (s_print_glyph_tile_base + glyph);
}
