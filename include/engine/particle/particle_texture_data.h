#ifndef PARTICLE__TEXTURE_H
#define PARTICLE__TEXTURE_H
#include "base_types.h"

namespace ParticleFx {
struct TextureData {
    static u32 alloc_palette_vram(u32 size, bool from_low_address);
    static u32 alloc_texture_vram(u32 size, bool is_texel4_x4);
};
}

#endif
