#include "game/game_decls.h"
#include "engine/particle/particle_behaviors.h"
#include "engine/math/matrix_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/matrix_stack.h"

#define SPL_RANDOM_MULTIPLIER 0x5eedf715
#define SPL_RANDOM_INCREMENT  0x1b0cb173

extern "C" {
void MTX_RotX33_(Matrix3x3 *matrix, int sin, int cos);
void MTX_RotY33_(Matrix3x3 *matrix, int sin, int cos);
void MTX_RotZ33_(Matrix3x3 *matrix, int sin, int cos);
}

static inline u32 SPLRandom_Next(void) {
    gSPLRandomState = gSPLRandomState * SPL_RANDOM_MULTIPLIER + SPL_RANDOM_INCREMENT;
    return gSPLRandomState;
}

static inline u32 SPLRandom_U32(u32 bits) {
    return SPLRandom_Next() >> (sizeof(u32) * 8 - bits);
}

#define SPLRandom_RangeFX32(num) (((num) * (s32)SPLRandom_U32(9) - ((num) << 8)) >> 8)

void SPLBehavior_ApplyGravity(const void *obj, Particle::Element *, Vector3 *acc) {
    const SPLGravityBehavior *gravity = (const SPLGravityBehavior *)obj;

    acc->x += gravity->magnitude.x;
    acc->y += gravity->magnitude.y;
    acc->z += gravity->magnitude.z;
}

void SPLBehavior_ApplyRandom(const void *obj, Particle::Element *ptcl, Vector3 *acc) {
    const SPLRandomBehavior *rng = (const SPLRandomBehavior *)obj;

    if (ptcl->age % rng->applyInterval != 0)
        return;

    acc->x += SPLRandom_RangeFX32(rng->magnitude.x);
    acc->y += SPLRandom_RangeFX32(rng->magnitude.y);
    acc->z += SPLRandom_RangeFX32(rng->magnitude.z);
}

void SPLBehavior_ApplyMagnet(const void *obj, Particle::Element *ptcl, Vector3 *acc) {
    const SPLMagnetBehavior *magnet = (const SPLMagnetBehavior *)obj;

    acc->x += magnet->force * ((magnet->target.x - ptcl->offset.x) - ptcl->velocity.x) >> 12;
    acc->y += magnet->force * ((magnet->target.y - ptcl->offset.y) - ptcl->velocity.y) >> 12;
    acc->z += magnet->force * ((magnet->target.z - ptcl->offset.z) - ptcl->velocity.z) >> 12;
}

void SPLBehavior_ApplySpin(const void *obj, Particle::Element *ptcl, Vector3 *) {
    const SPLSpinBehavior *spin = (const SPLSpinBehavior *)obj;
    Matrix3x3 matrix;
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

void SPLBehavior_ApplyCollisionPlane(const void *obj, Particle::Element *ptcl, Vector3 *) {
    const SPLCollisionPlaneBehavior *plane = (const SPLCollisionPlaneBehavior *)obj;

    switch (plane->collisionType) {
    case SPL_COLLISION_BEHAVIOR_TYPE_KILL: {
        int ey, y;
        y = plane->y;
        ey = ptcl->basePosition.y;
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
        ey = ptcl->basePosition.y;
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

void SPLBehavior_ApplyConvergence(const void *obj, Particle::Element *ptcl, Vector3 *) {
    const SPLConvergenceBehavior *conv = (const SPLConvergenceBehavior *)obj;

    ptcl->offset.x += FX_MUL(conv->force, (conv->target.x - ptcl->offset.x));
    ptcl->offset.y += FX_MUL(conv->force, (conv->target.y - ptcl->offset.y));
    ptcl->offset.z += FX_MUL(conv->force, (conv->target.z - ptcl->offset.z));
}
