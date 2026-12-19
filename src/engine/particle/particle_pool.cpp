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
void *SPLList_PopFront(void *list);
void SPLList_PushFront(void *list, void *node);
void *SPLList_Erase(void *list, void *node);
void SPLEmitter_Init(Particle::System *system, Particle::SystemDefinition *definition,
                     Vector3 *position);
void SPLEmitter_Emit(void *system, void *list);
void SPLManager_DoDraw(void *manager);
void SPLEmitter_Update(void *manager, void *system);
}

typedef Particle::Manager::TextureEntry TextureEntry;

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

extern "C" char *spl_manager_new(char *(*alloc)(int), int num_systems, int num_particles,
                                int min_polygon_id, unsigned short max_polygon_id) {
    int i;
    Particle::Manager *manager;
    char *system;
    char *particle;
    manager = (Particle::Manager *)alloc(sizeof(Particle::Manager));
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
    system = alloc(num_systems * sizeof(Particle::System));
    for (i = 0; i < num_systems; i++) {
        SPLList_PushFront(&manager->m_free_systems, system);
        system += sizeof(Particle::System);
    }
    particle = alloc(num_particles * SPL_PARTICLE_SIZE);
    for (i = 0; i < num_particles; i++) {
        SPLList_PushFront(&manager->m_free_particles, particle);
        particle += SPL_PARTICLE_SIZE;
    }
    manager->m_definitions = 0;
    manager->mTextures = 0;
    manager->m_num_textures = 0;
    manager->m_num_definitions = manager->m_num_textures;
    return (char *)manager;
}

extern "C" void spl_manager_load_resources(Particle::Manager *manager, char *resource) {
    int offset = sizeof(ParticleResourceHeader);
    int i;

    manager->m_num_definitions = ((ParticleResourceHeader *)resource)->num_definitions;
    manager->m_num_textures = ((ParticleResourceHeader *)resource)->num_textures;
    manager->m_definitions = (Particle::SystemDefinition *)manager->allocator(
        manager->m_num_definitions * sizeof(Particle::SystemDefinition));

    for (i = 0; i < manager->m_num_definitions; i++) {
        Particle::SystemDefinition *definition = &manager->m_definitions[i];
        definition->data = (Particle::SystemDefinition::Data *)(resource + offset);
        offset += SPL_DEF_DATA_SIZE;
        DefinitionFlags flags = *(DefinitionFlags *)definition->data;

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

        definition->num_behaviors = flags.has_acceleration + flags.has_jitter + flags.has_converge +
                                   flags.has_turn + flags.has_limit_plane + flags.has_radius_converge;

        if (definition->num_behaviors != 0) {
            definition->behaviors =
                (SPLBehavior *)manager->allocator(definition->num_behaviors * sizeof(SPLBehavior));
            SPLBehavior *behavior = definition->behaviors;

            if (flags.has_acceleration) {
                behavior->object = resource + offset;
                behavior->apply_func = spl_behavior_apply_gravity;
                offset += sizeof(SPLGravityBehavior);
                behavior++;
            }
            if (flags.has_jitter) {
                behavior->object = resource + offset;
                behavior->apply_func = spl_behavior_apply_random;
                offset += sizeof(SPLRandomBehavior);
                behavior++;
            }
            if (flags.has_converge) {
                behavior->object = resource + offset;
                behavior->apply_func = spl_behavior_apply_magnet;
                offset += sizeof(SPLMagnetBehavior);
                behavior++;
            }
            if (flags.has_turn) {
                behavior->object = resource + offset;
                behavior->apply_func = spl_behavior_apply_spin;
                offset += sizeof(SPLSpinBehavior);
                behavior++;
            }
            if (flags.has_limit_plane) {
                behavior->object = resource + offset;
                behavior->apply_func = spl_behavior_apply_collision_plane;
                offset += sizeof(SPLCollisionPlaneBehavior);
                behavior++;
            }
            if (flags.has_radius_converge) {
                behavior->object = resource + offset;
                behavior->apply_func = spl_behavior_apply_convergence;
                offset += sizeof(SPLConvergenceBehavior);
                behavior++;
            }
        } else {
            definition->behaviors = 0;
        }
    }

    manager->mTextures =
        (TextureEntry *)manager->allocator(manager->m_num_textures * sizeof(TextureEntry));

    for (i = 0; i < manager->m_num_textures; i++) {
        TextureEntry *texture = &manager->mTextures[i];
        TextureEntry::Resource *record = (TextureEntry::Resource *)(resource + offset);
        texture->resource = record;
        texture->width = 1 << (record->params.width_log + SPL_TEX_MIN_LOG);
        texture->height = 1 << (record->params.height_log + SPL_TEX_MIN_LOG);
        texture->params = record->params;
        offset += record->size;
    }
}

extern "C" int spl_manager_upload_textures_ex(Particle::Manager *manager,
                                           u32 (*allocTexVram)(u32, u32)) {
    int i;
    GX_BeginLoadTex();
    for (i = 0; i < manager->m_num_textures; i++) {
        TextureEntry *texture = &manager->mTextures[i];
        TextureEntry::Resource *record = texture->resource;
        u32 is_texel4_x4 = record->params.format == GX_TEXFMT_COMP4x4;
        u32 address = allocTexVram(record->texel_size, is_texel4_x4);
        GX_LoadTex(texture->resource + 1, address, record->texel_size);
        texture->texel_address = address;
    }
    GX_EndLoadTex();
    return 1;
}

extern "C" int spl_manager_upload_palettes_ex(Particle::Manager *manager,
                                           unsigned int (*allocPalVram)(unsigned int,
                                                                        unsigned int)) {
    int i;

    GX_BeginLoadTexPltt();

    for (i = 0; i < manager->m_num_textures; i++) {
        TextureEntry *texture = &manager->mTextures[i];
        TextureEntry::Resource *record = texture->resource;
        unsigned int address = 0;

        if (record->palette_size != 0) {
            unsigned int from_low_address = record->params.format == GX_TEXFMT_PLTT4;
            address = allocPalVram(record->palette_size, from_low_address);
            GX_LoadTexPltt((char *)texture->resource + record->palette_offset, address,
                           record->palette_size);
        }
        texture->palette_address = address;
    }

    GX_EndLoadTexPltt();
    return 1;
}

extern "C" void spl_manager_update(Particle::Manager *manager) {
    Particle::System *system = manager->m_active_systems.head;
    Particle::System *next;
    if (system == 0)
        return;
    do {
        Particle::SystemDefinition::Data *data = system->mDefinition->data;
        next = system->next;
        if (system->skip_update == 0) {
            SPLEmitter_Update(manager, system);
        }
        if (((data->flags << 17) >> 31 != 0 && data->callbackValue != 0 &&
             system->age > data->callbackValue) ||
            system->terminate != 0) {
            if (system->particles.count == 0 && system->particles2.count == 0) {
                SPLList_PushFront(&manager->m_free_systems,
                                  SPLList_Erase(&manager->m_active_systems, system));
            }
        }
        system = next;
    } while (next != 0);
}

void particle_manager_draw_all(Particle::Manager *manager, Matrix4x3 *matrix) {
    Particle::System *system;
    G3X_AlphaBlend(true);
    manager->mDrawMatrix = matrix;
    system = manager->m_active_systems.head;
    if (system == 0)
        return;
    do {
        manager->mCurrentSystem = system;
        if (system->skip_draw == 0) {
            SPLManager_DoDraw(manager);
        }
        system = system->next;
    } while (system != 0);
}

namespace Particle {
System *Manager::add_system(int definition_id, Vector3 &position) {
    System *result;
    System *system;

    result = 0;
    if (m_free_systems.head != 0) {
        system = (System *)SPLList_PopFront(&m_free_systems);
        result = system;
        SPLEmitter_Init(system, &m_definitions[definition_id], &position);

        system->polygonIDs.min = m_min_polygon_id;
        system->polygonIDs.max = m_max_polygon_id;
        system->polygonIDs.current = system->polygonIDs.min;
        system->polygonIDs.unused = 0;

        SPLList_PushFront(&m_active_systems, system);
        if ((system->mDefinition->data->flags << 17) >> 31)
            result = 0;
    }

    return result;
}
}

void particle_manager_free_system_particles(Particle::Manager *manager, Particle::System *system) {
    void *particle;
    particle = SPLList_PopFront(&system->particles);
    while (particle != 0) {
        SPLList_PushFront(&manager->m_free_particles, particle);
        particle = SPLList_PopFront(&system->particles);
    }
    particle = SPLList_PopFront(&system->particles2);
    while (particle != 0) {
        SPLList_PushFront(&manager->m_free_particles, particle);
        particle = SPLList_PopFront(&system->particles2);
    }
    SPLList_Erase(&manager->m_active_systems, system);
    SPLList_PushFront(&manager->m_free_systems, system);
}

void particle_manager_emit(Particle::Manager *manager, Particle::System *system) {
    SPLEmitter_Emit(system, &manager->m_free_particles);
}
