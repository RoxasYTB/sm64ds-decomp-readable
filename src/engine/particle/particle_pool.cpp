#include "base_types.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_3d_engine.h"
#include "nitro/gx/gx_3d_immediate.h"
#include "engine/particle/particle_behaviors.h"
#include "engine/particle/particle_pool.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_resource.h"

#define SPL_PARTICLE_SIZE    0x44
#define SPL_DEF_DATA_SIZE    0x38
#define SPL_DEF_OPTIONAL_SIZE 0xc
#define SPL_DEF_OPTIONAL_C_SIZE 8
#define SPL_DEF_CHILD_SIZE   0x14
#define SPL_TEX_MIN_LOG      3

extern "C" {
void* spl_list_pop_front(void* list);
void spl_list_push_front(void* list, void* node);
void* spl_list_erase(void* list, void* node);
void spl_emitter_init(ParticleFx::EffectSystem* system, ParticleFx::EffectSystemDef* definition, FxVec3* position);
void spl_emitter_emit(void* system, void* list);
void spl_manager_do_draw(void* manager);
void spl_emitter_update(void* manager, void* system);
}

typedef ParticleFx::Coordinator::TextureSlot TextureSlot;

struct DefinitionFlags {
    unsigned : 8;
    unsigned has_optional_a : 1;
    unsigned has_optional_b : 1;
    unsigned has_optional_c : 1;
    unsigned has_optional_d : 1;
    unsigned : 4;
    unsigned has_child : 1;
    unsigned : 7;
    unsigned has_acceleration : 1;
    unsigned has_jitter : 1;
    unsigned has_converge : 1;
    unsigned has_turn : 1;
    unsigned has_limit_plane : 1;
    unsigned has_radius_converge : 1;
    unsigned : 2;
};

extern "C" char* spl_manager_new(
        char* (*alloc)(int),
        int num_systems,
        int num_particles,
        int min_polygon_id,
        unsigned short max_polygon_id
)
{
    int i;
    ParticleFx::Coordinator* manager;
    char* system;
    char* particle;
    manager = (ParticleFx::Coordinator*)alloc(sizeof(ParticleFx::Coordinator));
    manager->m_num_systems = num_systems;
    manager->m_num_particles = num_particles;
    manager->m_min_polygon_id = min_polygon_id;
    manager->m_max_polygon_id = max_polygon_id;
    manager->allocator = alloc;
    manager->m_active_systems.count = 0;
    manager->m_free_systems.count = 0;
    manager->m_free_particles.count = 0;
    manager->m_active_systems.head = 0;
    manager->m_free_systems.head = 0;
    manager->m_free_particles.head = 0;
    manager->mPolygonAttr = 0;
    system = alloc(num_systems * sizeof(ParticleFx::EffectSystem));
    for (i = 0; i < num_systems; i++) {
        spl_list_push_front(&manager->m_free_systems, system);
        system += sizeof(ParticleFx::EffectSystem);
    }
    particle = alloc(num_particles * SPL_PARTICLE_SIZE);
    for (i = 0; i < num_particles; i++) {
        spl_list_push_front(&manager->m_free_particles, particle);
        particle += SPL_PARTICLE_SIZE;
    }
    manager->m_definitions = 0;
    manager->mTextures = 0;
    manager->m_num_textures = 0;
    manager->m_num_definitions = manager->m_num_textures;
    return (char*)manager;
}

extern "C" void spl_manager_load_resources(ParticleFx::Coordinator* manager, char* resource)
{
    int offset = sizeof(ParticleArchiveHeader);
    int i;

    manager->m_num_definitions = ((ParticleArchiveHeader*)resource)->num_definitions;
    manager->m_num_textures = ((ParticleArchiveHeader*)resource)->num_textures;
    manager->m_definitions = (ParticleFx::EffectSystemDef*)manager->allocator(
            manager->m_num_definitions * sizeof(ParticleFx::EffectSystemDef)
    );

    for (i = 0; i < manager->m_num_definitions; i++) {
        ParticleFx::EffectSystemDef* definition = &manager->m_definitions[i];
        definition->data = (ParticleFx::EffectSystemDef::PoolData*)(resource + offset);
        offset += SPL_DEF_DATA_SIZE;
        DefinitionFlags flags = *(DefinitionFlags*)definition->data;

        if (flags.has_optional_a) {
            definition->optional_a = resource + offset;
            offset += SPL_DEF_OPTIONAL_SIZE;
        } else
            definition->optional_a = 0;

        if (flags.has_optional_b) {
            definition->optional_b = resource + offset;
            offset += SPL_DEF_OPTIONAL_SIZE;
        } else
            definition->optional_b = 0;

        if (flags.has_optional_c) {
            definition->optional_c = resource + offset;
            offset += SPL_DEF_OPTIONAL_C_SIZE;
        } else
            definition->optional_c = 0;

        if (flags.has_optional_d) {
            definition->optional_d = resource + offset;
            offset += SPL_DEF_OPTIONAL_SIZE;
        } else
            definition->optional_d = 0;

        if (flags.has_child) {
            definition->child = resource + offset;
            offset += SPL_DEF_CHILD_SIZE;
        } else
            definition->child = 0;

        definition->num_behaviors = flags.has_acceleration + flags.has_jitter + flags.has_converge
                + flags.has_turn + flags.has_limit_plane + flags.has_radius_converge;

        if (definition->num_behaviors != 0) {
            definition->behaviors
                    = (SplBehavior*)manager->allocator(definition->num_behaviors * sizeof(SplBehavior));
            SplBehavior* m_behavior_slot = definition->behaviors;

            if (flags.has_acceleration) {
                m_behavior_slot->object = resource + offset;
                m_behavior_slot->apply_func = spl_behavior_apply_gravity;
                offset += sizeof(SplGravityBehavior);
                m_behavior_slot++;
            }
            if (flags.has_jitter) {
                m_behavior_slot->object = resource + offset;
                m_behavior_slot->apply_func = spl_behavior_apply_random;
                offset += sizeof(SplRandomBehavior);
                m_behavior_slot++;
            }
            if (flags.has_converge) {
                m_behavior_slot->object = resource + offset;
                m_behavior_slot->apply_func = spl_behavior_apply_magnet;
                offset += sizeof(SplMagnetBehavior);
                m_behavior_slot++;
            }
            if (flags.has_turn) {
                m_behavior_slot->object = resource + offset;
                m_behavior_slot->apply_func = spl_behavior_apply_spin;
                offset += sizeof(SplSpinBehavior);
                m_behavior_slot++;
            }
            if (flags.has_limit_plane) {
                m_behavior_slot->object = resource + offset;
                m_behavior_slot->apply_func = spl_behavior_apply_collision_plane;
                offset += sizeof(SplCollisionPlaneBehavior);
                m_behavior_slot++;
            }
            if (flags.has_radius_converge) {
                m_behavior_slot->object = resource + offset;
                m_behavior_slot->apply_func = spl_behavior_apply_convergence;
                offset += sizeof(SplConvergenceBehavior);
                m_behavior_slot++;
            }
        } else {
            definition->behaviors = 0;
        }
    }

    manager->mTextures = (TextureSlot*)manager->allocator(manager->m_num_textures * sizeof(TextureSlot));

    for (i = 0; i < manager->m_num_textures; i++) {
        TextureSlot* texture = &manager->mTextures[i];
        TextureSlot::ResourceSlot* record = (TextureSlot::ResourceSlot*)(resource + offset);
        texture->resource = record;
        texture->width = 1 << (record->params.width_log + SPL_TEX_MIN_LOG);
        texture->height = 1 << (record->params.height_log + SPL_TEX_MIN_LOG);
        texture->params = record->params;
        offset += record->size;
    }
}

extern "C" int spl_manager_upload_textures_ex(ParticleFx::Coordinator* manager, u32 (*allocTexVram)(u32, u32))
{
    int i;
    GX_BeginLoadTex();
    for (i = 0; i < manager->m_num_textures; i++) {
        TextureSlot* texture = &manager->mTextures[i];
        TextureSlot::ResourceSlot* record = texture->resource;
        u32 is_texel4_x4 = record->params.format == GX_TEXFMT_COMP4x4;
        u32 address = allocTexVram(record->texel_size, is_texel4_x4);
        GX_LoadTex(texture->resource + 1, address, record->texel_size);
        texture->texel_address = address;
    }
    GX_EndLoadTex();
    return 1;
}

extern "C" int spl_manager_upload_palettes_ex(
        ParticleFx::Coordinator* manager, unsigned int (*allocPalVram)(unsigned int, unsigned int)
)
{
    int i;

    GX_BeginLoadTexPltt();

    for (i = 0; i < manager->m_num_textures; i++) {
        TextureSlot* texture = &manager->mTextures[i];
        TextureSlot::ResourceSlot* record = texture->resource;
        unsigned int address = 0;

        if (record->palette_size != 0) {
            unsigned int from_low_address = record->params.format == GX_TEXFMT_PLTT4;
            address = allocPalVram(record->palette_size, from_low_address);
            GX_LoadTexPltt((char*)texture->resource + record->palette_offset, address, record->palette_size);
        }
        texture->palette_address = address;
    }

    GX_EndLoadTexPltt();
    return 1;
}

extern "C" void spl_manager_update(ParticleFx::Coordinator* manager)
{
    ParticleFx::EffectSystem* system = manager->m_active_systems.head;
    ParticleFx::EffectSystem* next;
    if (system == 0)
        return;
    do {
        ParticleFx::EffectSystemDef::PoolData* data = system->m_definition->data;
        next = system->next;
        if (system->skip_update == 0) {
            spl_emitter_update(manager, system);
        }
        if (((data->flags << 17) >> 31 != 0 && data->callback_value != 0 && system->age > data->callback_value)
            || system->terminate != 0) {
            if (system->particles.count == 0 && system->particles2.count == 0) {
                spl_list_push_front(
                        &manager->m_free_systems, spl_list_erase(&manager->m_active_systems, system)
                );
            }
        }
        system = next;
    } while (next != 0);
}

void particle_manager_draw_all(ParticleFx::Coordinator* manager, Mat4x3* matrix)
{
    ParticleFx::EffectSystem* system;
    G3X_AlphaBlend(true);
    manager->mDrawMatrix = matrix;
    system = manager->m_active_systems.head;
    if (system == 0)
        return;
    do {
        manager->mCurrentSystem = system;
        if (system->skip_draw == 0) {
            spl_manager_do_draw(manager);
        }
        system = system->next;
    } while (system != 0);
}

namespace ParticleFx {
EffectSystem* Coordinator::add_system(int definition_id, FxVec3& position)
{
    EffectSystem* result;
    EffectSystem* system;

    result = 0;
    if (m_free_systems.head != 0) {
        system = (EffectSystem*)spl_list_pop_front(&m_free_systems);
        result = system;
        spl_emitter_init(system, &m_definitions[definition_id], &position);

        system->polygon_ids.min = m_min_polygon_id;
        system->polygon_ids.max = m_max_polygon_id;
        system->polygon_ids.current = system->polygon_ids.min;
        system->polygon_ids.spare_bits = 0;

        spl_list_push_front(&m_active_systems, system);
        if ((system->m_definition->data->flags << 17) >> 31)
            result = 0;
    }

    return result;
}
}

void particle_manager_free_system_particles(ParticleFx::Coordinator* manager, ParticleFx::EffectSystem* system)
{
    void* particle;
    particle = spl_list_pop_front(&system->particles);
    while (particle != 0) {
        spl_list_push_front(&manager->m_free_particles, particle);
        particle = spl_list_pop_front(&system->particles);
    }
    particle = spl_list_pop_front(&system->particles2);
    while (particle != 0) {
        spl_list_push_front(&manager->m_free_particles, particle);
        particle = spl_list_pop_front(&system->particles2);
    }
    spl_list_erase(&manager->m_active_systems, system);
    spl_list_push_front(&manager->m_free_systems, system);
}

void particle_manager_emit(ParticleFx::Coordinator* manager, ParticleFx::EffectSystem* system)
{
    spl_emitter_emit(system, &manager->m_free_particles);
}
