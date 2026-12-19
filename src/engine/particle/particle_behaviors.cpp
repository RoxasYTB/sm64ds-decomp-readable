#include "game/game_decls.h"
#include "engine/particle/particle_behaviors.h"
#include "engine/math/matrix_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/matrix_stack.h"

#define SPL_RANDOM_MULTIPLIER 0x5eedf715
#define SPL_RANDOM_INCREMENT  0x1b0cb173

extern "C" {
void MTX_RotX33_(Mat3x3* matrix, int sin, int cos);
void MTX_RotY33_(Mat3x3* matrix, int sin, int cos);
void MTX_RotZ33_(Mat3x3* matrix, int sin, int cos);
}

static inline u32 spl_random_next(void)
{
    gSPLRandomState = gSPLRandomState * SPL_RANDOM_MULTIPLIER + SPL_RANDOM_INCREMENT;
    return gSPLRandomState;
}

static inline u32 spl_random_u32(u32 bits)
{
    return spl_random_next() >> (sizeof(u32) * 8 - bits);
}

#define spl_random_range_fx32(num) (((num) * (s32)spl_random_u32(9) - ((num) << 8)) >> 8)

void spl_behavior_apply_gravity(const void* obj, ParticleFx::ElementData*, FxVec3* acc)
{
    const SplGravityBehavior* gravity = (const SplGravityBehavior*)obj;

    acc->x += gravity->magnitude.x;
    acc->y += gravity->magnitude.y;
    acc->z += gravity->magnitude.z;
}

void spl_behavior_apply_random(const void* obj, ParticleFx::ElementData* particle, FxVec3* acc)
{
    const SplRandomBehavior* rng = (const SplRandomBehavior*)obj;

    if (particle->age % rng->apply_interval != 0)
        return;

    acc->x += spl_random_range_fx32(rng->magnitude.x);
    acc->y += spl_random_range_fx32(rng->magnitude.y);
    acc->z += spl_random_range_fx32(rng->magnitude.z);
}

void spl_behavior_apply_magnet(const void* obj, ParticleFx::ElementData* particle, FxVec3* acc)
{
    const SplMagnetBehavior* magnet = (const SplMagnetBehavior*)obj;

    acc->x += magnet->force * ((magnet->target.x - particle->offset.x) - particle->velocity.x) >> 12;
    acc->y += magnet->force * ((magnet->target.y - particle->offset.y) - particle->velocity.y) >> 12;
    acc->z += magnet->force * ((magnet->target.z - particle->offset.z) - particle->velocity.z) >> 12;
}

void spl_behavior_apply_spin(const void* obj, ParticleFx::ElementData* particle, FxVec3*)
{
    const SplSpinBehavior* spin = (const SplSpinBehavior*)obj;
    Mat3x3 matrix;
    int index;

    switch (spin->axis) {
        case SPL_SPIN_BEHAVIOR_AXIS_X:
            index = spin->angle >> 4;
            MTX_RotX33_(&matrix, FX_SinIdx(index), FX_CosIdx(index));
            break;
        case SPL_SPIN_BEHAVIOR_AXIS_Y:
            index = spin->angle >> 4;
            MTX_RotY33_(&matrix, FX_SinIdx(index), FX_CosIdx(index));
            break;
        case SPL_SPIN_BEHAVIOR_AXIS_Z:
            index = spin->angle >> 4;
            MTX_RotZ33_(&matrix, FX_SinIdx(index), FX_CosIdx(index));
            break;
    }

    MTX_MultVec33(&particle->offset, &matrix, &particle->offset);
}

void spl_behavior_apply_collision_plane(const void* obj, ParticleFx::ElementData* particle, FxVec3*)
{
    const SplCollisionPlaneBehavior* plane = (const SplCollisionPlaneBehavior*)obj;

    switch (plane->collision_type) {
        case SPL_COLLISION_BEHAVIOR_TYPE_KILL: {
            int ey, y;
            y = plane->y;
            ey = particle->base_position.y;
            if (ey < y) {
                if (ey + particle->offset.y > y) {
                    particle->age = particle->lifetime;
                    return;
                }
            }
            if (ey > y) {
                if (ey + particle->offset.y < y)
                    particle->age = particle->lifetime;
            }
        } break;
        case SPL_COLLISION_BEHAVIOR_TYPE_BOUNCE: {
            int ey, y;
            y = plane->y;
            ey = particle->base_position.y;
            if (ey < y) {
                if (ey + particle->offset.y > y) {
                    particle->offset.y = y - ey;
                    particle->velocity.y = -FX_MUL(particle->velocity.y, plane->elasticity);
                    return;
                }
            }
            if (ey > y) {
                if (ey + particle->offset.y < y) {
                    particle->offset.y = y - ey;
                    particle->velocity.y = -FX_MUL(particle->velocity.y, plane->elasticity);
                }
            }
        } break;
    }
}

void spl_behavior_apply_convergence(const void* obj, ParticleFx::ElementData* particle, FxVec3*)
{
    const SplConvergenceBehavior* conv = (const SplConvergenceBehavior*)obj;

    particle->offset.x += FX_MUL(conv->force, (conv->target.x - particle->offset.x));
    particle->offset.y += FX_MUL(conv->force, (conv->target.y - particle->offset.y));
    particle->offset.z += FX_MUL(conv->force, (conv->target.z - particle->offset.z));
}
