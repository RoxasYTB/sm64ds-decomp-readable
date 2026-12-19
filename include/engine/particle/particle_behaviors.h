#ifndef PARTICLE__BEHAVIOR_H
#define PARTICLE__BEHAVIOR_H

#include "engine/particle/particle_element_data.h"
#include "nitro/fx/fx_types.h"

#define SPL_SPIN_BEHAVIOR_AXIS_X 0
#define SPL_SPIN_BEHAVIOR_AXIS_Y 1
#define SPL_SPIN_BEHAVIOR_AXIS_Z 2

#define SPL_COLLISION_BEHAVIOR_TYPE_KILL 0
#define SPL_COLLISION_BEHAVIOR_TYPE_BOUNCE 1

typedef struct SplGravityBehavior {
    VecFx16 magnitude;
    u16 padding;
} SplGravityBehavior;

typedef struct SplRandomBehavior {
    VecFx16 magnitude;
    u16 apply_interval;
} SplRandomBehavior;

typedef struct SplMagnetBehavior {
    VecFx32 target;
    fx16 force;
    u16 padding;
} SplMagnetBehavior;

typedef struct SplSpinBehavior {
    u16 angle;
    u16 axis;
} SplSpinBehavior;

typedef struct SplCollisionPlaneBehavior {
    fx32 y;
    fx16 elasticity;
    u16 collision_type : 2;
} SplCollisionPlaneBehavior;

typedef struct SplConvergenceBehavior {
    VecFx32 target;
    fx16 force;
    u16 padding;
} SplConvergenceBehavior;

typedef struct SplBehavior {
    void (*apply_func)(const void* obj, ParticleFx::ElementData* ptcl, FxVec3* acc);
    const void* object;
} SplBehavior;

extern "C" {
void spl_behavior_apply_gravity(const void* obj, ParticleFx::ElementData* ptcl, FxVec3* acc);
void spl_behavior_apply_random(const void* obj, ParticleFx::ElementData* ptcl, FxVec3* acc);
void spl_behavior_apply_magnet(const void* obj, ParticleFx::ElementData* ptcl, FxVec3* acc);
void spl_behavior_apply_spin(const void* obj, ParticleFx::ElementData* ptcl, FxVec3* acc);
void spl_behavior_apply_collision_plane(const void* obj, ParticleFx::ElementData* ptcl, FxVec3* acc);
void spl_behavior_apply_convergence(const void* obj, ParticleFx::ElementData* ptcl, FxVec3* acc);
}

typedef char SPLGravityBehaviorSizeMustBe0x8[sizeof(SplGravityBehavior) == 0x8 ? 1 : -1];
typedef char SPLRandomBehaviorSizeMustBe0x8[sizeof(SplRandomBehavior) == 0x8 ? 1 : -1];
typedef char SPLMagnetBehaviorSizeMustBe0x10[sizeof(SplMagnetBehavior) == 0x10 ? 1 : -1];
typedef char SPLSpinBehaviorSizeMustBe0x4[sizeof(SplSpinBehavior) == 0x4 ? 1 : -1];
typedef char SPLCollisionPlaneBehaviorSizeMustBe0x8[sizeof(SplCollisionPlaneBehavior) == 0x8 ? 1 : -1];
typedef char SPLConvergenceBehaviorSizeMustBe0x10[sizeof(SplConvergenceBehavior) == 0x10 ? 1 : -1];
typedef char SPLBehaviorSizeMustBe0x8[sizeof(SplBehavior) == 0x8 ? 1 : -1];

#endif
