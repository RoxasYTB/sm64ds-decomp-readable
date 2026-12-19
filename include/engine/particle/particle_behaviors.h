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
    u16 apply_interval;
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
    u16 collision_type : 2;
} SPLCollisionPlaneBehavior;

typedef struct SPLConvergenceBehavior {
    VecFx32 target;
    fx16 force;
    u16 padding;
} SPLConvergenceBehavior;

typedef struct SPLBehavior {
    void (*apply_func)(const void *obj, Particle::Element *ptcl, Vector3 *acc);
    const void *object;
} SPLBehavior;

extern "C" {
void spl_behavior_apply_gravity(const void *obj, Particle::Element *ptcl, Vector3 *acc);
void spl_behavior_apply_random(const void *obj, Particle::Element *ptcl, Vector3 *acc);
void spl_behavior_apply_magnet(const void *obj, Particle::Element *ptcl, Vector3 *acc);
void spl_behavior_apply_spin(const void *obj, Particle::Element *ptcl, Vector3 *acc);
void spl_behavior_apply_collision_plane(const void *obj, Particle::Element *ptcl, Vector3 *acc);
void spl_behavior_apply_convergence(const void *obj, Particle::Element *ptcl, Vector3 *acc);
}

typedef char SPLGravityBehaviorSizeMustBe0x8[sizeof(SPLGravityBehavior) == 0x8 ? 1 : -1];
typedef char SPLRandomBehaviorSizeMustBe0x8[sizeof(SPLRandomBehavior) == 0x8 ? 1 : -1];
typedef char SPLMagnetBehaviorSizeMustBe0x10[sizeof(SPLMagnetBehavior) == 0x10 ? 1 : -1];
typedef char SPLSpinBehaviorSizeMustBe0x4[sizeof(SPLSpinBehavior) == 0x4 ? 1 : -1];
typedef char
    SPLCollisionPlaneBehaviorSizeMustBe0x8[sizeof(SPLCollisionPlaneBehavior) == 0x8 ? 1 : -1];
typedef char
    SPLConvergenceBehaviorSizeMustBe0x10[sizeof(SPLConvergenceBehavior) == 0x10 ? 1 : -1];
typedef char SPLBehaviorSizeMustBe0x8[sizeof(SPLBehavior) == 0x8 ? 1 : -1];

#endif
