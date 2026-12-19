#ifndef PRIVATE_PARTICLE_RESOURCE_HEADER_H
#define PRIVATE_PARTICLE_RESOURCE_HEADER_H

#include "base_types.h"

typedef struct ParticleArchiveHeader {
    char magic[4];
    u8 pad_04[4];
    u16 num_definitions;
    u16 num_textures;
    u8 pad_0c[0xc];
    u32 resident_size;
    u8 pad_1c[4];
} ParticleArchiveHeader;

typedef char ParticleResourceHeaderSizeMustBe0x20[sizeof(ParticleArchiveHeader) == 0x20 ? 1 : -1];

#endif
