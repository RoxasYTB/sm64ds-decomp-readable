#ifndef PARTICLE__MANAGER_H
#define PARTICLE__MANAGER_H

#include "base_types.h"

union Matrix4x3;
struct SPLBehavior;

namespace Particle {
struct System;

struct SystemDefinition {
    struct Data {
        u32 flags;
        u32 callbackParam;
        u8 pad_008[0x20];
        u16 callbackValue;
    };

    Data *data;
    void *optionalA;
    void *optionalB;
    void *optionalC;
    void *optionalD;
    void *child;
    SPLBehavior *behaviors;
    u16 numBehaviors;
    u8 pad_01e[2];
};

struct Manager {
    struct SystemList {
        System *head;
        s32 count;
    };

    struct FreeList {
        void *head;
        s32 count;
    };

    struct TextureEntry {
        struct Resource {
            struct Params {
                u32 format : 4;
                u32 widthLog : 4;
                u32 heightLog : 4;
                u32 : 20;
            };

            u8 pad_000[4];
            Params params;
            u32 texelSize;
            u32 paletteOffset;
            u32 paletteSize;
            u8 pad_014[8];
            u32 size;
        };

        Resource *resource;
        u32 texelAddress;
        u32 paletteAddress;
        Resource::Params params;
        u16 width;
        u16 height;
    };

    char *(*allocator)(int);
    SystemList mActiveSystems;
    SystemList mFreeSystems;
    FreeList mFreeParticles;
    SystemDefinition *mDefinitions;
    TextureEntry *mTextures;
    u16 mNumDefinitions;
    u16 mNumTextures;
    u16 mNumSystems;
    u16 mNumParticles;

    u16 mMinPolygonID;
    u16 mMaxPolygonID;

    u32 mPolygonAttr;
    System *mCurrentSystem;
    Matrix4x3 *mDrawMatrix;

    System *AddSystem(int definitionID, Vector3 &position);
};

void SetSelfDestructFlag(u32 definitionID);

typedef char SystemDefinition_size_must_be_0x20[
    sizeof(SystemDefinition) == 0x20 ? 1 : -1];
typedef char TextureEntry_size_must_be_0x14[sizeof(Manager::TextureEntry) == 0x14 ? 1 : -1];
typedef char Manager_size_must_be_0x3c[
    sizeof(Manager) == 0x3c ? 1 : -1];
}

void ParticleManager_DrawAll(Particle::Manager *manager, Matrix4x3 *matrix);
void ParticleManager_FreeSystemParticles(Particle::Manager *manager, Particle::System *system);

#endif
