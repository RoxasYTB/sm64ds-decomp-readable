#ifndef PARTICLE__BEHAVIOR_H
#define PARTICLE__BEHAVIOR_H

#include "engine/particle/particle_element_data.h"
#include "nitro/fx/fx_types.h"

#define SPL_SPIN_BEHAVIOR_AXIS_X 0
#define SPL_SPIN_BEHAVIOR_AXIS_Y 1
#define SPL_SPIN_BEHAVIOR_AXIS_Z 2

#define SPL_COLLISION_BEHAVIOR_TYPE_KILL 0
#define SPL_COLLISION_BEHAVIOR_TYPE_BOUNCE 1

typedef struct SPLGravityBehavior {
    VecFx16 magnitude;
    u16 padding;
} SPLGravityBehavior;

typedef struct SPLRandomBehavior {
    VecFx16 magnitude;
    u16 applyInterval;
} SPLRandomBehavior;

typedef struct SPLMagnetBehavior {
    VecFx32 target;
    fx16 force;
    u16 padding;
} SPLMagnetBehavior;

typedef struct SPLSpinBehavior {
    u16 angle;
    u16 axis;
} SPLSpinBehavior;

typedef struct SPLCollisionPlaneBehavior {
    fx32 y;
    fx16 elasticity;
    u16 collisionType : 2;
} SPLCollisionPlaneBehavior;

typedef struct SPLConvergenceBehavior {
    VecFx32 target;
    fx16 force;
    u16 padding;
} SPLConvergenceBehavior;

typedef struct SPLBehavior {
    void (*applyFunc)(const void *obj, Particle::Element *ptcl, Vector3 *acc);
    const void *object;
} SPLBehavior;

extern "C" {
void SPLBehavior_ApplyGravity(const void *obj, Particle::Element *ptcl, Vector3 *acc);
void SPLBehavior_ApplyRandom(const void *obj, Particle::Element *ptcl, Vector3 *acc);
void SPLBehavior_ApplyMagnet(const void *obj, Particle::Element *ptcl, Vector3 *acc);
void SPLBehavior_ApplySpin(const void *obj, Particle::Element *ptcl, Vector3 *acc);
void SPLBehavior_ApplyCollisionPlane(const void *obj, Particle::Element *ptcl, Vector3 *acc);
void SPLBehavior_ApplyConvergence(const void *obj, Particle::Element *ptcl, Vector3 *acc);
}

typedef char SPLGravityBehavior_size_must_be_0x8[sizeof(SPLGravityBehavior) == 0x8 ? 1 : -1];
typedef char SPLRandomBehavior_size_must_be_0x8[sizeof(SPLRandomBehavior) == 0x8 ? 1 : -1];
typedef char SPLMagnetBehavior_size_must_be_0x10[sizeof(SPLMagnetBehavior) == 0x10 ? 1 : -1];
typedef char SPLSpinBehavior_size_must_be_0x4[sizeof(SPLSpinBehavior) == 0x4 ? 1 : -1];
typedef char
    SPLCollisionPlaneBehavior_size_must_be_0x8[sizeof(SPLCollisionPlaneBehavior) == 0x8 ? 1 : -1];
typedef char
    SPLConvergenceBehavior_size_must_be_0x10[sizeof(SPLConvergenceBehavior) == 0x10 ? 1 : -1];
typedef char SPLBehavior_size_must_be_0x8[sizeof(SPLBehavior) == 0x8 ? 1 : -1];

#endif
