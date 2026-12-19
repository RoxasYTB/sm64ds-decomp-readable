#ifndef PRIVATE_PARTICLE_RESOURCE_HEADER_H
#define PRIVATE_PARTICLE_RESOURCE_HEADER_H

#include "base_types.h"

typedef struct ParticleResourceHeader {
    char magic[4];
    u8 pad_04[4];
    u16 numDefinitions;
    u16 numTextures;
    u8 pad_0c[0xc];
    u32 residentSize;
    u8 pad_1c[4];
} ParticleResourceHeader;

typedef char
    ParticleResourceHeader_size_must_be_0x20[sizeof(ParticleResourceHeader) == 0x20 ? 1 : -1];

#endif
