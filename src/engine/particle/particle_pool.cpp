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
    unsigned hasOptionalA : 1;
    unsigned hasOptionalB : 1;
    unsigned hasOptionalC : 1;
    unsigned hasOptionalD : 1;
    unsigned : 4;
    unsigned hasChild : 1;
    unsigned : 7;
    unsigned hasAcceleration : 1;
    unsigned hasJitter : 1;
    unsigned hasConverge : 1;
    unsigned hasTurn : 1;
    unsigned hasLimitPlane : 1;
    unsigned hasRadiusConverge : 1;
    unsigned : 2;
};

extern "C" char *SPLManager_New(char *(*alloc)(int), int numSystems, int numParticles,
                                int minPolygonID, unsigned short maxPolygonID) {
    int i;
    Particle::Manager *manager;
    char *system;
    char *particle;
    manager = (Particle::Manager *)alloc(sizeof(Particle::Manager));
    manager->mNumSystems = numSystems;
    manager->mNumParticles = numParticles;
    manager->mMinPolygonID = minPolygonID;
    manager->mMaxPolygonID = maxPolygonID;
    manager->allocator = alloc;
    manager->mActiveSystems.count = 0;
    manager->mFreeSystems.count = 0;
    manager->mFreeParticles.count = 0;
    manager->mActiveSystems.head = 0;
    manager->mFreeSystems.head = 0;
    manager->mFreeParticles.head = 0;
    manager->mPolygonAttr = 0;
    system = alloc(numSystems * sizeof(Particle::System));
    for (i = 0; i < numSystems; i++) {
        SPLList_PushFront(&manager->mFreeSystems, system);
        system += sizeof(Particle::System);
    }
    particle = alloc(numParticles * SPL_PARTICLE_SIZE);
    for (i = 0; i < numParticles; i++) {
        SPLList_PushFront(&manager->mFreeParticles, particle);
        particle += SPL_PARTICLE_SIZE;
    }
    manager->mDefinitions = 0;
    manager->mTextures = 0;
    manager->mNumTextures = 0;
    manager->mNumDefinitions = manager->mNumTextures;
    return (char *)manager;
}

extern "C" void SPLManager_LoadResources(Particle::Manager *manager, char *resource) {
    int offset = sizeof(ParticleResourceHeader);
    int i;

    manager->mNumDefinitions = ((ParticleResourceHeader *)resource)->numDefinitions;
    manager->mNumTextures = ((ParticleResourceHeader *)resource)->numTextures;
    manager->mDefinitions = (Particle::SystemDefinition *)manager->allocator(
        manager->mNumDefinitions * sizeof(Particle::SystemDefinition));

    for (i = 0; i < manager->mNumDefinitions; i++) {
        Particle::SystemDefinition *definition = &manager->mDefinitions[i];
        definition->data = (Particle::SystemDefinition::Data *)(resource + offset);
        offset += SPL_DEF_DATA_SIZE;
        DefinitionFlags flags = *(DefinitionFlags *)definition->data;

        if (flags.hasOptionalA) {
            definition->optionalA = resource + offset;
            offset += SPL_DEF_OPTIONAL_SIZE;
        } else
            definition->optionalA = 0;

        if (flags.hasOptionalB) {
            definition->optionalB = resource + offset;
            offset += SPL_DEF_OPTIONAL_SIZE;
        } else
            definition->optionalB = 0;

        if (flags.hasOptionalC) {
            definition->optionalC = resource + offset;
            offset += SPL_DEF_OPTIONAL_C_SIZE;
        } else
            definition->optionalC = 0;

        if (flags.hasOptionalD) {
            definition->optionalD = resource + offset;
            offset += SPL_DEF_OPTIONAL_SIZE;
        } else
            definition->optionalD = 0;

        if (flags.hasChild) {
            definition->child = resource + offset;
            offset += SPL_DEF_CHILD_SIZE;
        } else
            definition->child = 0;

        definition->numBehaviors = flags.hasAcceleration + flags.hasJitter + flags.hasConverge +
                                   flags.hasTurn + flags.hasLimitPlane + flags.hasRadiusConverge;

        if (definition->numBehaviors != 0) {
            definition->behaviors =
                (SPLBehavior *)manager->allocator(definition->numBehaviors * sizeof(SPLBehavior));
            SPLBehavior *behavior = definition->behaviors;

            if (flags.hasAcceleration) {
                behavior->object = resource + offset;
                behavior->applyFunc = SPLBehavior_ApplyGravity;
                offset += sizeof(SPLGravityBehavior);
                behavior++;
            }
            if (flags.hasJitter) {
                behavior->object = resource + offset;
                behavior->applyFunc = SPLBehavior_ApplyRandom;
                offset += sizeof(SPLRandomBehavior);
                behavior++;
            }
            if (flags.hasConverge) {
                behavior->object = resource + offset;
                behavior->applyFunc = SPLBehavior_ApplyMagnet;
                offset += sizeof(SPLMagnetBehavior);
                behavior++;
            }
            if (flags.hasTurn) {
                behavior->object = resource + offset;
                behavior->applyFunc = SPLBehavior_ApplySpin;
                offset += sizeof(SPLSpinBehavior);
                behavior++;
            }
            if (flags.hasLimitPlane) {
                behavior->object = resource + offset;
                behavior->applyFunc = SPLBehavior_ApplyCollisionPlane;
                offset += sizeof(SPLCollisionPlaneBehavior);
                behavior++;
            }
            if (flags.hasRadiusConverge) {
                behavior->object = resource + offset;
                behavior->applyFunc = SPLBehavior_ApplyConvergence;
                offset += sizeof(SPLConvergenceBehavior);
                behavior++;
            }
        } else {
            definition->behaviors = 0;
        }
    }

    manager->mTextures =
        (TextureEntry *)manager->allocator(manager->mNumTextures * sizeof(TextureEntry));

    for (i = 0; i < manager->mNumTextures; i++) {
        TextureEntry *texture = &manager->mTextures[i];
        TextureEntry::Resource *record = (TextureEntry::Resource *)(resource + offset);
        texture->resource = record;
        texture->width = 1 << (record->params.widthLog + SPL_TEX_MIN_LOG);
        texture->height = 1 << (record->params.heightLog + SPL_TEX_MIN_LOG);
        texture->params = record->params;
        offset += record->size;
    }
}

extern "C" int SPLManager_UploadTexturesEx(Particle::Manager *manager,
                                           u32 (*allocTexVram)(u32, u32)) {
    int i;
    GX_BeginLoadTex();
    for (i = 0; i < manager->mNumTextures; i++) {
        TextureEntry *texture = &manager->mTextures[i];
        TextureEntry::Resource *record = texture->resource;
        u32 isTexel4x4 = record->params.format == GX_TEXFMT_COMP4x4;
        u32 address = allocTexVram(record->texelSize, isTexel4x4);
        GX_LoadTex(texture->resource + 1, address, record->texelSize);
        texture->texelAddress = address;
    }
    GX_EndLoadTex();
    return 1;
}

extern "C" int SPLManager_UploadPalettesEx(Particle::Manager *manager,
                                           unsigned int (*allocPalVram)(unsigned int,
                                                                        unsigned int)) {
    int i;

    GX_BeginLoadTexPltt();

    for (i = 0; i < manager->mNumTextures; i++) {
        TextureEntry *texture = &manager->mTextures[i];
        TextureEntry::Resource *record = texture->resource;
        unsigned int address = 0;

        if (record->paletteSize != 0) {
            unsigned int fromLowAddress = record->params.format == GX_TEXFMT_PLTT4;
            address = allocPalVram(record->paletteSize, fromLowAddress);
            GX_LoadTexPltt((char *)texture->resource + record->paletteOffset, address,
                           record->paletteSize);
        }
        texture->paletteAddress = address;
    }

    GX_EndLoadTexPltt();
    return 1;
}

extern "C" void SPLManager_Update(Particle::Manager *manager) {
    Particle::System *system = manager->mActiveSystems.head;
    Particle::System *next;
    if (system == 0)
        return;
    do {
        Particle::SystemDefinition::Data *data = system->mDefinition->data;
        next = system->next;
        if (system->skipUpdate == 0) {
            SPLEmitter_Update(manager, system);
        }
        if (((data->flags << 17) >> 31 != 0 && data->callbackValue != 0 &&
             system->age > data->callbackValue) ||
            system->terminate != 0) {
            if (system->particles.count == 0 && system->particles2.count == 0) {
                SPLList_PushFront(&manager->mFreeSystems,
                                  SPLList_Erase(&manager->mActiveSystems, system));
            }
        }
        system = next;
    } while (next != 0);
}

void ParticleManager_DrawAll(Particle::Manager *manager, Matrix4x3 *matrix) {
    Particle::System *system;
    G3X_AlphaBlend(true);
    manager->mDrawMatrix = matrix;
    system = manager->mActiveSystems.head;
    if (system == 0)
        return;
    do {
        manager->mCurrentSystem = system;
        if (system->skipDraw == 0) {
            SPLManager_DoDraw(manager);
        }
        system = system->next;
    } while (system != 0);
}

namespace Particle {
System *Manager::AddSystem(int definitionID, Vector3 &position) {
    System *result;
    System *system;

    result = 0;
    if (mFreeSystems.head != 0) {
        system = (System *)SPLList_PopFront(&mFreeSystems);
        result = system;
        SPLEmitter_Init(system, &mDefinitions[definitionID], &position);

        system->polygonIDs.min = mMinPolygonID;
        system->polygonIDs.max = mMaxPolygonID;
        system->polygonIDs.current = system->polygonIDs.min;
        system->polygonIDs.unused = 0;

        SPLList_PushFront(&mActiveSystems, system);
        if ((system->mDefinition->data->flags << 17) >> 31)
            result = 0;
    }

    return result;
}
}

void ParticleManager_FreeSystemParticles(Particle::Manager *manager, Particle::System *system) {
    void *particle;
    particle = SPLList_PopFront(&system->particles);
    while (particle != 0) {
        SPLList_PushFront(&manager->mFreeParticles, particle);
        particle = SPLList_PopFront(&system->particles);
    }
    particle = SPLList_PopFront(&system->particles2);
    while (particle != 0) {
        SPLList_PushFront(&manager->mFreeParticles, particle);
        particle = SPLList_PopFront(&system->particles2);
    }
    SPLList_Erase(&manager->mActiveSystems, system);
    SPLList_PushFront(&manager->mFreeSystems, system);
}

void ParticleManager_Emit(Particle::Manager *manager, Particle::System *system) {
    SPLEmitter_Emit(system, &manager->mFreeParticles);
}
