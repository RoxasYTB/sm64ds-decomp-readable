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

void spl_behavior_apply_random(const void* obj, ParticleFx::ElementData* ptcl, FxVec3* acc)
{
    const SplRandomBehavior* rng = (const SplRandomBehavior*)obj;

    if (ptcl->age % rng->apply_interval != 0)
        return;

    acc->x += spl_random_range_fx32(rng->magnitude.x);
    acc->y += spl_random_range_fx32(rng->magnitude.y);
    acc->z += spl_random_range_fx32(rng->magnitude.z);
}

void spl_behavior_apply_magnet(const void* obj, ParticleFx::ElementData* ptcl, FxVec3* acc)
{
    const SplMagnetBehavior* magnet = (const SplMagnetBehavior*)obj;

    acc->x += magnet->force * ((magnet->target.x - ptcl->offset.x) - ptcl->velocity.x) >> 12;
    acc->y += magnet->force * ((magnet->target.y - ptcl->offset.y) - ptcl->velocity.y) >> 12;
    acc->z += magnet->force * ((magnet->target.z - ptcl->offset.z) - ptcl->velocity.z) >> 12;
}

void spl_behavior_apply_spin(const void* obj, ParticleFx::ElementData* ptcl, FxVec3*)
{
    const SplSpinBehavior* spin = (const SplSpinBehavior*)obj;
    Mat3x3 matrix;
    int idx;

    switch (spin->axis) {
        case SPL_SPIN_BEHAVIOR_AXIS_X:
            idx = spin->angle >> 4;
            MTX_RotX33_(&matrix, FX_SinIdx(idx), FX_CosIdx(idx));
            break;
        case SPL_SPIN_BEHAVIOR_AXIS_Y:
            idx = spin->angle >> 4;
            MTX_RotY33_(&matrix, FX_SinIdx(idx), FX_CosIdx(idx));
            break;
        case SPL_SPIN_BEHAVIOR_AXIS_Z:
            idx = spin->angle >> 4;
            MTX_RotZ33_(&matrix, FX_SinIdx(idx), FX_CosIdx(idx));
            break;
    }

    MTX_MultVec33(&ptcl->offset, &matrix, &ptcl->offset);
}

void spl_behavior_apply_collision_plane(const void* obj, ParticleFx::ElementData* ptcl, FxVec3*)
{
    const SplCollisionPlaneBehavior* plane = (const SplCollisionPlaneBehavior*)obj;

    switch (plane->collision_type) {
        case SPL_COLLISION_BEHAVIOR_TYPE_KILL: {
            int ey, y;
            y = plane->y;
            ey = ptcl->base_position.y;
            if (ey < y) {
                if (ey + ptcl->offset.y > y) {
                    ptcl->age = ptcl->lifetime;
                    return;
                }
            }
            if (ey > y) {
                if (ey + ptcl->offset.y < y)
                    ptcl->age = ptcl->lifetime;
            }
        } break;
        case SPL_COLLISION_BEHAVIOR_TYPE_BOUNCE: {
            int ey, y;
            y = plane->y;
            ey = ptcl->base_position.y;
            if (ey < y) {
                if (ey + ptcl->offset.y > y) {
                    ptcl->offset.y = y - ey;
                    ptcl->velocity.y = -FX_MUL(ptcl->velocity.y, plane->elasticity);
                    return;
                }
            }
            if (ey > y) {
                if (ey + ptcl->offset.y < y) {
                    ptcl->offset.y = y - ey;
                    ptcl->velocity.y = -FX_MUL(ptcl->velocity.y, plane->elasticity);
                }
            }
        } break;
    }
}

void spl_behavior_apply_convergence(const void* obj, ParticleFx::ElementData* ptcl, FxVec3*)
{
    const SplConvergenceBehavior* conv = (const SplConvergenceBehavior*)obj;

    ptcl->offset.x += FX_MUL(conv->force, (conv->target.x - ptcl->offset.x));
    ptcl->offset.y += FX_MUL(conv->force, (conv->target.y - ptcl->offset.y));
    ptcl->offset.z += FX_MUL(conv->force, (conv->target.z - ptcl->offset.z));
}
