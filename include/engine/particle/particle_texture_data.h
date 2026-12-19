#ifndef PARTICLE__TEXTURE_H
#define PARTICLE__TEXTURE_H
#include "base_types.h"

namespace Particle {
struct Texture {
    static u32 AllocPalVram(u32 size, bool from_low_address);
    static u32 AllocTexVram(u32 size, bool is_texel4_x4);
};
}

#endif
