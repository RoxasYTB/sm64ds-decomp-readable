#ifndef PARTICLE__MANAGER_H
#define PARTICLE__MANAGER_H

#include "base_types.h"

union Mat4x3;
struct SplBehavior;

namespace ParticleFx {
struct EffectSystem;

struct EffectSystemDef {
    struct PoolData {
        u32 flags;
        u32 callback_param;
        u8 pad_008[0x20];
        u16 callback_value;
    };

    PoolData* data;
    void* optional_a;
    void* optional_b;
    void* optional_c;
    void* optional_d;
    void* child;
    SplBehavior* behaviors;
    u16 num_behaviors;
    u8 pad_01e[2];
};

struct Coordinator {
    struct EffectSystemList {
        EffectSystem* head;
        s32 count;
    };

    struct ParticleFreeList {
        void* head;
        s32 count;
    };

    struct TextureSlot {
        struct ResourceSlot {
            struct ResourceParams {
                u32 format : 4;
                u32 width_log : 4;
                u32 height_log : 4;
                u32 : 20;
            };

            u8 pad_000[4];
            ResourceParams params;
            u32 texel_size;
            u32 palette_offset;
            u32 palette_size;
            u8 pad_014[8];
            u32 size;
        };

        ResourceSlot* resource;
        u32 texel_address;
        u32 palette_address;
        ResourceSlot::ResourceParams params;
        u16 width;
        u16 height;
    };

    char* (*allocator)(int);
    EffectSystemList m_active_systems;
    EffectSystemList m_free_systems;
    ParticleFreeList m_free_particles;
    EffectSystemDef* m_definitions;
    TextureSlot* mTextures;
    u16 m_num_definitions;
    u16 m_num_textures;
    u16 m_num_systems;
    u16 m_num_particles;

    u16 m_min_polygon_id;
    u16 m_max_polygon_id;

    u32 mPolygonAttr;
    EffectSystem* mCurrentSystem;
    Mat4x3* mDrawMatrix;

    EffectSystem* add_system(int definition_id, FxVec3& position);
};

void set_self_destruct_flag(u32 definition_id);

typedef char SystemDefinitionSizeMustBe0x20[sizeof(EffectSystemDef) == 0x20 ? 1 : -1];
typedef char TextureEntrySizeMustBe0x14[sizeof(Coordinator::TextureSlot) == 0x14 ? 1 : -1];
typedef char ManagerSizeMustBe0x3c[sizeof(Coordinator) == 0x3c ? 1 : -1];
}

void particle_manager_draw_all(ParticleFx::Coordinator* manager, Mat4x3* matrix);
void particle_manager_free_system_particles(ParticleFx::Coordinator* manager, ParticleFx::EffectSystem* system);

#endif
