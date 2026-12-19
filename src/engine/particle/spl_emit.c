/* libspl spl_emit.c: particle and child emission. mwccarm emits reverse source order. */
#include "private/spl_internal.h"

#define SPL_CIRCLE_AXIS_Z      0 /* def->circleAxis: the circle lies in the XY plane */
#define SPL_CIRCLE_AXIS_Y      1 /* ...in the XZ plane */
#define SPL_CIRCLE_AXIS_X      2 /* ...in the YZ plane */
#define SPL_CIRCLE_AXIS_BASIS  3 /* ...in the plane of the emitter's basisU and basisV */
#define SPL_EMIT_POINT         0 /* def->emissionType */
#define SPL_EMIT_SPHERE        1 /* a random vector times emitRadius */
#define SPL_EMIT_CIRCLE        2 /* a random XY vector times emitRadius, tilted by circleAxis */
#define SPL_EMIT_RING          3 /* evenly spaced angles around a circle, tilted by circleAxis */
#define SPL_EMIT_SPHERE_RANDOM_RADIUS 4 /* as SPL_EMIT_SPHERE, each axis scaled again by a random factor */
#define SPL_EMIT_CIRCLE_RANDOM_RADIUS 5 /* as SPL_EMIT_CIRCLE, each axis scaled again by a random factor */
#define SPL_ROT_FRESH          0 /* def->flags.rotationType: the angle and angular speed start from the emitter values eB */
#define SPL_ROT_INHERIT_ANGLE  1 /* the angle follows the parent, the speed starts at eA */
#define SPL_ROT_INHERIT_ALL    2 /* angle and angular speed follow the parent */
#define SPL_FX_FRACTION_MASK   0xfff /* the fractional part of a 20.12 value */
#define SPL_ALPHA_MAX          0x1f  /* animAlpha at full: 5-bit alpha */
#define SPL_NUM_COLORS         3     /* start, definition and end color of arr[] */


#define SPL_FACTOR_ONE 0xffff     /* 1.0 in the 16-bit loop-time and life-rate factors */

/* World up for SPLEmitter_ComputeOrthogonalAxes. Y is one unit in 20.12. */
VecFx16 sUpVector = {0, 0x1000, 0};

static inline u32 RandVal(void) {
    u32 s = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
    gSPLRandomState = s;
    return s;
}

static inline int RandScale(void) {
    return (int)(((RandVal() >> 0x17) << 12) - 0x100000) >> 8; // top 9 random bits minus 256 as a 20.12 value, divided by 256: a random fx32 in [-1, 1)
}

static inline int FMul(int a, int b) {
    return FX_MUL(a, b);
}

void SPLEmitter_ComputeOrthogonalAxes(ParticleSystem *sys) {
    VecFx16 vecA;
    VecFx16 vecB;

    vecA = sUpVector;
    VEC_Fx16Normalize(&sys->direction, &vecB);

    if (vecA.x == vecB.x && vecA.y == vecB.y && vecA.z == vecB.z) {
        vecA.x = FX16_CONST(1.0);
        vecA.y = 0;
        vecA.z = 0;
    }

    sys->basisU.x = (s16)(FX_MUL(vecB.y, vecA.z) - FX_MUL(vecB.z, vecA.y));
    sys->basisU.y = (s16)(FX_MUL(vecB.z, vecA.x) - FX_MUL(vecB.x, vecA.z));
    sys->basisU.z = (s16)(FX_MUL(vecB.x, vecA.y) - FX_MUL(vecB.y, vecA.x));

    sys->basisV.x = (s16)(FX_MUL(vecB.y, sys->basisU.z) - FX_MUL(vecB.z, sys->basisU.y));
    sys->basisV.y = (s16)(FX_MUL(vecB.z, sys->basisU.x) - FX_MUL(vecB.x, sys->basisU.z));
    sys->basisV.z = (s16)(FX_MUL(vecB.x, sys->basisU.y) - FX_MUL(vecB.y, sys->basisU.x));
}

void SPLUtil_TiltCoordinates(VecFx32 *out, VecFx32 *in, int sel, ParticleSystem *sys) {
    switch (sel) {
    case SPL_CIRCLE_AXIS_X:
        out->x = 0;
        out->y = in->x;
        out->z = in->y;
        break;
    case 1:
        out->x = in->y;
        out->y = 0;
        out->z = in->x;
        break;
    case 0:
        out->x = in->x;
        out->y = in->y;
        out->z = 0;
        break;
    case SPL_CIRCLE_AXIS_BASIS:
        out->x = FX_MUL(in->x, sys->basisU.x) + FX_MUL(in->y, sys->basisV.x);
        out->y = FX_MUL(in->x, sys->basisU.y) + FX_MUL(in->y, sys->basisV.y);
        out->z = FX_MUL(in->x, sys->basisU.z) + FX_MUL(in->y, sys->basisV.z);
        break;
    }
}

void SPLEmitter_EmitParticles(ParticleSystem *sys, SPLList *list) {
    int i;
    int count;
    int mag1;
    int mag2;
    int ringAngle;
    u16 arr[3];
    VecFx32 vecB;
    VecFx32 vecC;
    VecFx32 vecE;
    VecFx32 nrm;
    PtclDef *emitter;
    PtclData *def;
    ParticleElement *p;
    int acc;

    emitter = sys->mDefinition;
    def = emitter->data;
    acc = def->rate + sys->callbackValue;
    sys->callbackValue = acc & SPL_FX_FRACTION_MASK;
    count = acc >> 12;
    {
        u32 t = def->emissionType;
        if ((t == SPL_EMIT_CIRCLE || t == SPL_EMIT_RING || t == SPL_EMIT_CIRCLE_RANDOM_RADIUS) && def->circleAxis == SPL_CIRCLE_AXIS_BASIS)
            SPLEmitter_ComputeOrthogonalAxes(sys);
    }
    i = 0;
    if (count <= 0)
        return;
    ringAngle = 0;
    do {
        p = (ParticleElement *)SPLList_PopFront(list);
        if (p == 0)
            return;
        SPLList_PushFront((SPLList *)&sys->particles, (SPLNode *)p);
        switch (def->emissionType) {
        case 0:
            p->offset.x = p->offset.y = p->offset.z = 0;
            break;
        case 1:
            SPLRandom_VecFx32(&p->offset);
            p->offset.x = FX_MUL(p->offset.x, sys->emitRadius);
            p->offset.y = FX_MUL(p->offset.y, sys->emitRadius);
            p->offset.z = FX_MUL(p->offset.z, sys->emitRadius);
            break;
        case SPL_EMIT_CIRCLE:
            SPLRandom_VecFx32_XY(&vecB);
            vecB.x = FX_MUL(vecB.x, sys->emitRadius);
            vecB.y = FX_MUL(vecB.y, sys->emitRadius);
            SPLUtil_TiltCoordinates(&p->offset, &vecB, def->circleAxis, sys);
            break;
        case SPL_EMIT_RING: {
            int q = ringAngle / count;
            fx16 s, c;
            ringAngle += DEG(360);
            s = FX_SinIdx(q >> 4);
            c = FX_CosIdx(q >> 4);
            vecC.x = FMul(s, sys->emitRadius);
            vecC.y = FMul(c, sys->emitRadius);
            vecC.z = 0;
            SPLUtil_TiltCoordinates(&p->offset, &vecC, def->circleAxis, sys);
            break;
        }
        case SPL_EMIT_SPHERE_RANDOM_RADIUS:
            SPLRandom_VecFx32(&p->offset);
            p->offset.x = FMul(FMul(p->offset.x, sys->emitRadius), RandScale());
            p->offset.y = FMul(FMul(p->offset.y, sys->emitRadius), RandScale());
            p->offset.z = FMul(FMul(p->offset.z, sys->emitRadius), RandScale());
            break;
        case SPL_EMIT_CIRCLE_RANDOM_RADIUS:
            SPLRandom_VecFx32_XY(&vecE);
            vecE.x = FMul(FMul(vecE.x, sys->emitRadius), RandScale());
            vecE.y = FMul(FMul(vecE.y, sys->emitRadius), RandScale());
            SPLUtil_TiltCoordinates(&p->offset, &vecE, def->circleAxis, sys);
            break;
        }
        {
            u32 s;
            int b;
            s = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
            gSPLRandomState = s;
            b = def->velocityRandom;
            mag1 = (sys->callbackParam * ((b + 0xff) - ((b * (int)(s >> 0x18)) >> 7))) >> 8; // s >> 0x18 is a random byte; 0xff is the byte range
            s = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
            gSPLRandomState = s;
            b = def->velocityRandom;
            mag2 = (sys->callbackVelocity * ((b + 0xff) - ((b * (int)(s >> 0x18)) >> 7))) >> 8; // s >> 0x18 is a random byte; 0xff is the byte range
        }
        if (p->offset.x == 0 && p->offset.y == 0 && p->offset.z == 0)
            SPLRandom_VecFx32(&nrm);
        else
            VEC_Normalize(&p->offset, &nrm);
        p->velocity.x = (nrm.x * mag1 + sys->direction.x * mag2) >> 12;
        p->velocity.y = (nrm.y * mag1 + sys->direction.y * mag2) >> 12;
        p->velocity.z = (nrm.z * mag1 + sys->direction.z * mag2) >> 12;
        p->basePosition = sys->position;
        {
            u32 s;
            int b;
            s = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
            gSPLRandomState = s;
            b = def->scaleRandom;
            p->scale = (sys->callbackScale * ((b + 0xff) - ((b * (int)(s >> 0x18)) >> 7))) >> 8; // s >> 0x18 is a random byte; 0xff is the byte range
        }
        p->animScale = FX32_ONE;
        if (def->hasColorAnim && emitter->colorAnim->flags.randomStartColor) {
            u32 s;
            struct SPLColorAnim *anim;
            s = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
            gSPLRandomState = s;
            anim = emitter->colorAnim;
            arr[0] = anim->startColor;
            arr[1] = def->color;
            arr[2] = anim->endColor;
            p->color = arr[(s >> 0x14) % (unsigned)SPL_NUM_COLORS];
        } else {
            p->color = def->color;
        }
        {
            u16 *q = (u16 *)&p->visibility;
            *q = (u16)((*q & ~SPL_RGB555_CHANNEL_MASK) | (sys->baseAlpha & SPL_RGB555_CHANNEL_MASK));
            *q = (u16)((*q & ~SPL_RGB555_GREEN_MASK) | SPL_RGB555_GREEN_MASK);
        }
        if (def->randomInitAngle) {
            u32 s = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
            gSPLRandomState = s;
            p->angle = (u16)s;
        } else {
            p->angle = 0;
        }
        if (def->hasRotation) {
            p->angularSpeed =
                (s16)((u32)((def->maxRotation - def->minRotation) * (int)(RandVal() >> 0x14) +
                            (def->minRotation << 12)) >>
                      12); // the shift back from the 20.12 product
        } else {
            p->angularSpeed = 0;
        }
        {
            u32 s = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
            gSPLRandomState = s;
            p->lifetime = (u16)(((sys->particleLifetime *
                                  (0xff - ((def->lifetimeRandom * (int)(s >> 0x18)) >> 8))) >> // 0xff is the byte range; the random byte shortens the life by up to lifetimeRandom / 256
                                 8) + // the divisor 256 of that fraction
                                1);
        }
        p->age = 0;
        {
            u32 hasTexAnim = def->hasTexAnim;
            if (hasTexAnim != 0 && emitter->texAnim->param.randomizeInit) {
                u32 s;
                struct SPLTexAnim *anim;
                s = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
                gSPLRandomState = s;
                anim = emitter->texAnim;
                p->texture = anim->textures[(s >> 0x14) % anim->param.frameCount];
            } else if (hasTexAnim != 0 && !emitter->texAnim->param.randomizeInit) {
                p->texture = emitter->texAnim->textures[0];
            } else {
                p->texture = def->texture;
            }
        }
        p->loopTimeFactor = (u16)(SPL_FACTOR_ONE / emitter->data->loopFrames);
        p->lifeRateFactor = (u16)(SPL_FACTOR_ONE / p->lifetime);
        i += 1;
    } while (i < count);
}

/* Particle::System (include/Particle__System.h) as the child spawn reads it:
   the second particle list holds the children. */

/* Spawn child->count particles from the parent particle self into sys's
   child list. SPLEmitter_Update calls it for a live particle at the emission
   interval (SPL's child emission). Each child takes the parent's position
   and offset, the parent velocity scaled by velocityRatio plus a random
   spread, and the parent's animated scale times scaleRatio. The other fields
   come from the child record or the parent. */
void SPLEmitter_EmitChildren(ParticleElement *self, SystemListView *sys, SPLList *freelist) {
    ParticleElement *p;
    PtclChild *def;
    int i;
    int eA, eB, eC, d1c;
    u32 rngA, rngC;

    def = sys->mDefinition->child;
    i = 0;
    if (i >= def->count)
        return;

    eA = 0;
    eB = 0;
    eC = 0;
    d1c = FX32_ONE;
    rngA = SPL_RAND_MUL;
    rngC = SPL_RAND_ADD;

    do {
        int ratio;

        p = (ParticleElement *)SPLList_PopFront(freelist);
        if (p == 0)
            return;

        SPLList_PushFront(&sys->children, (SPLNode *)p);

        p->offset = self->offset;

        ratio = def->velocityRatio + 1;

        gSPLRandomState = gSPLRandomState * rngA + rngC;
        p->velocity.x = ((self->velocity.x * ratio) >> 8) +
                        ((def->spread * (int)(gSPLRandomState >> 0x17) - (def->spread << 8)) >> 8);

        gSPLRandomState = gSPLRandomState * rngA + rngC;
        p->velocity.y = ((self->velocity.y * ratio) >> 8) +
                        ((def->spread * (int)(gSPLRandomState >> 0x17) - (def->spread << 8)) >> 8);

        gSPLRandomState = gSPLRandomState * rngA + rngC;
        p->velocity.z = ((self->velocity.z * ratio) >> 8) +
                        ((def->spread * (int)(gSPLRandomState >> 0x17) - (def->spread << 8)) >> 8);

        p->basePosition = self->basePosition;

        {
            int c = self->scale;
            int m = (c * self->animScale) >> 12;
            p->scale = (m * (def->scaleRatio + 1)) >> 6;
        }

        p->animScale = d1c;

        if (def->flags.useChildColor)
            p->color = def->color;
        else
            p->color = self->color;

        {
            Visibility *q = &p->visibility;
            q->baseAlpha = ((self->visibility.baseAlpha * (self->visibility.animAlpha + 1)) >> 5);
            q->animAlpha = SPL_ALPHA_MAX;
        }

        {
            int mode = def->flags.rotationType;
            switch (mode) {
            case 0:
                p->angle = eB;
                p->angularSpeed = eB;
                break;
            case 1:
                p->angle = self->angle;
                p->angularSpeed = eA;
                break;
            case SPL_ROT_INHERIT_ALL:
                p->angle = self->angle;
                p->angularSpeed = self->angularSpeed;
                break;
            }
        }

        p->lifetime = def->lifetime;
        p->age = eC;
        p->texture = def->texture;
        p->loopTimeFactor = SPL_FACTOR_ONE / (int)((u32)self->lifetime >> 1);
        p->lifeRateFactor = SPL_FACTOR_ONE / self->lifetime;

        i += 1;
    } while (i < def->count);
}
