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
    void *optional_a;
    void *optional_b;
    void *optional_c;
    void *optional_d;
    void *child;
    SPLBehavior *behaviors;
    u16 num_behaviors;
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
                u32 width_log : 4;
                u32 height_log : 4;
                u32 : 20;
            };

            u8 pad_000[4];
            Params params;
            u32 texel_size;
            u32 palette_offset;
            u32 palette_size;
            u8 pad_014[8];
            u32 size;
        };

        Resource *resource;
        u32 texel_address;
        u32 palette_address;
        Resource::Params params;
        u16 width;
        u16 height;
    };

    char *(*allocator)(int);
    SystemList m_active_systems;
    SystemList m_free_systems;
    FreeList m_free_particles;
    SystemDefinition *m_definitions;
    TextureEntry *mTextures;
    u16 m_num_definitions;
    u16 m_num_textures;
    u16 m_num_systems;
    u16 m_num_particles;

    u16 m_min_polygon_id;
    u16 m_max_polygon_id;

    u32 mPolygonAttr;
    System *mCurrentSystem;
    Matrix4x3 *mDrawMatrix;

    System *add_system(int definition_id, Vector3 &position);
};

void set_self_destruct_flag(u32 definition_id);

typedef char SystemDefinitionSizeMustBe0x20[
    sizeof(SystemDefinition) == 0x20 ? 1 : -1];
typedef char TextureEntrySizeMustBe0x14[sizeof(Manager::TextureEntry) == 0x14 ? 1 : -1];
typedef char ManagerSizeMustBe0x3c[
    sizeof(Manager) == 0x3c ? 1 : -1];
}

void particle_manager_draw_all(Particle::Manager *manager, Matrix4x3 *matrix);
void particle_manager_free_system_particles(Particle::Manager *manager, Particle::System *system);

#endif
