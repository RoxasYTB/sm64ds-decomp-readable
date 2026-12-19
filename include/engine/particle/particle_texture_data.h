#ifndef PARTICLE__TEXTURE_H
#define PARTICLE__TEXTURE_H
#include "base_types.h"

namespace Particle {
struct Texture {
    static u32 AllocPalVram(u32 size, bool fromLowAddress);
    static u32 AllocTexVram(u32 size, bool isTexel4x4);
};
}

#endif
