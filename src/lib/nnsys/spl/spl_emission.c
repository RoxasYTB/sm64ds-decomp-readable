#include "nnsys/spl/spl_private.h"

#define SPL_CIRCLE_AXIS_Z      0
#define SPL_CIRCLE_AXIS_Y      1
#define SPL_CIRCLE_AXIS_X      2
#define SPL_CIRCLE_AXIS_BASIS  3
#define SPL_EMIT_POINT         0
#define SPL_EMIT_SPHERE        1
#define SPL_EMIT_CIRCLE        2
#define SPL_EMIT_RING          3
#define SPL_EMIT_SPHERE_RANDOM_RADIUS 4
#define SPL_EMIT_CIRCLE_RANDOM_RADIUS 5
#define SPL_ROT_FRESH          0
#define SPL_ROT_INHERIT_ANGLE  1
#define SPL_ROT_INHERIT_ALL    2
#define SPL_FX_FRACTION_MASK   0xfff
#define SPL_ALPHA_MAX          0x1f
#define SPL_NUM_COLORS         3

#define SPL_FACTOR_ONE 0xffff

VecFx16 s_up_vector = { 0, 0x1000, 0 };

static inline u32 rand_val(void)
{
    u32 s = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
    gSPLRandomState = s;
    return s;
}

static inline int rand_scale(void)
{
    return (int)(((rand_val() >> 0x17) << 12) - 0x100000) >> 8;
}

static inline int f_mul(int a, int b)
{
    return FX_MUL(a, b);
}

void spl_emitter_compute_orthogonal_axes(SplSystem* sys)
{
    VecFx16 vec_a;
    VecFx16 vec_b;

    vec_a = s_up_vector;
    VEC_Fx16Normalize(&sys->direction, &vec_b);

    if (vec_a.x == vec_b.x && vec_a.y == vec_b.y && vec_a.z == vec_b.z) {
        vec_a.x = FX16_CONST(1.0);
        vec_a.y = 0;
        vec_a.z = 0;
    }

    sys->basisU.x = (s16)(FX_MUL(vec_b.y, vec_a.z) - FX_MUL(vec_b.z, vec_a.y));
    sys->basisU.y = (s16)(FX_MUL(vec_b.z, vec_a.x) - FX_MUL(vec_b.x, vec_a.z));
    sys->basisU.z = (s16)(FX_MUL(vec_b.x, vec_a.y) - FX_MUL(vec_b.y, vec_a.x));

    sys->basisV.x = (s16)(FX_MUL(vec_b.y, sys->basisU.z) - FX_MUL(vec_b.z, sys->basisU.y));
    sys->basisV.y = (s16)(FX_MUL(vec_b.z, sys->basisU.x) - FX_MUL(vec_b.x, sys->basisU.z));
    sys->basisV.z = (s16)(FX_MUL(vec_b.x, sys->basisU.y) - FX_MUL(vec_b.y, sys->basisU.x));
}

void spl_util_tilt_coordinates(VecFx32* out, VecFx32* in, int sel, SplSystem* sys)
{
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

void spl_emitter_emit_particles(SplSystem* sys, SplList* list)
{
    int i;
    int count;
    int mag1;
    int mag2;
    int ring_angle;
    u16 arr[3];
    VecFx32 vec_b;
    VecFx32 vec_c;
    VecFx32 vec_e;
    VecFx32 nrm;
    SplParticleDef* emitter;
    SplParticleData* def;
    SplElement* p;
    int acc;

    emitter = sys->mDefinition;
    def = emitter->data;
    acc = def->rate + sys->callbackValue;
    sys->callbackValue = acc & SPL_FX_FRACTION_MASK;
    count = acc >> 12;
    {
        u32 t = def->emissionType;
        if ((t == SPL_EMIT_CIRCLE || t == SPL_EMIT_RING || t == SPL_EMIT_CIRCLE_RANDOM_RADIUS)
            && def->circleAxis == SPL_CIRCLE_AXIS_BASIS)
            spl_emitter_compute_orthogonal_axes(sys);
    }
    i = 0;
    if (count <= 0)
        return;
    ring_angle = 0;
    do {
        p = (SplElement*)spl_list_pop_front(list);
        if (p == 0)
            return;
        spl_list_push_front((SplList*)&sys->particles, (SplNode*)p);
        switch (def->emissionType) {
            case 0:
                p->offset.x = p->offset.y = p->offset.z = 0;
                break;
            case 1:
                spl_random_vec_fx32(&p->offset);
                p->offset.x = FX_MUL(p->offset.x, sys->emitRadius);
                p->offset.y = FX_MUL(p->offset.y, sys->emitRadius);
                p->offset.z = FX_MUL(p->offset.z, sys->emitRadius);
                break;
            case SPL_EMIT_CIRCLE:
                spl_random_vec_fx32_xy(&vec_b);
                vec_b.x = FX_MUL(vec_b.x, sys->emitRadius);
                vec_b.y = FX_MUL(vec_b.y, sys->emitRadius);
                spl_util_tilt_coordinates(&p->offset, &vec_b, def->circleAxis, sys);
                break;
            case SPL_EMIT_RING: {
                int q = ring_angle / count;
                fx16 s, c;
                ring_angle += DEG(360);
                s = FX_SinIdx(q >> 4);
                c = FX_CosIdx(q >> 4);
                vec_c.x = f_mul(s, sys->emitRadius);
                vec_c.y = f_mul(c, sys->emitRadius);
                vec_c.z = 0;
                spl_util_tilt_coordinates(&p->offset, &vec_c, def->circleAxis, sys);
                break;
            }
            case SPL_EMIT_SPHERE_RANDOM_RADIUS:
                spl_random_vec_fx32(&p->offset);
                p->offset.x = f_mul(f_mul(p->offset.x, sys->emitRadius), rand_scale());
                p->offset.y = f_mul(f_mul(p->offset.y, sys->emitRadius), rand_scale());
                p->offset.z = f_mul(f_mul(p->offset.z, sys->emitRadius), rand_scale());
                break;
            case SPL_EMIT_CIRCLE_RANDOM_RADIUS:
                spl_random_vec_fx32_xy(&vec_e);
                vec_e.x = f_mul(f_mul(vec_e.x, sys->emitRadius), rand_scale());
                vec_e.y = f_mul(f_mul(vec_e.y, sys->emitRadius), rand_scale());
                spl_util_tilt_coordinates(&p->offset, &vec_e, def->circleAxis, sys);
                break;
        }
        {
            u32 s;
            int b;
            s = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
            gSPLRandomState = s;
            b = def->velocityRandom;
            mag1 = (sys->callbackParam * ((b + 0xff) - ((b * (int)(s >> 0x18)) >> 7))) >> 8;
            s = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
            gSPLRandomState = s;
            b = def->velocityRandom;
            mag2 = (sys->callbackVelocity * ((b + 0xff) - ((b * (int)(s >> 0x18)) >> 7))) >> 8;
        }
        if (p->offset.x == 0 && p->offset.y == 0 && p->offset.z == 0)
            spl_random_vec_fx32(&nrm);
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
            p->scale = (sys->callbackScale * ((b + 0xff) - ((b * (int)(s >> 0x18)) >> 7))) >> 8;
        }
        p->animScale = FX32_ONE;
        if (def->hasColorAnim && emitter->colorAnim->flags.randomStartColor) {
            u32 s;
            struct SplColorAnim* anim;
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
            u16* q = (u16*)&p->visibility;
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
            p->angularSpeed = (s16)((u32)((def->maxRotation - def->minRotation) * (int)(rand_val() >> 0x14)
                                          + (def->minRotation << 12))
                                    >> 12);
        } else {
            p->angularSpeed = 0;
        }
        {
            u32 s = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
            gSPLRandomState = s;
            p->lifetime = (u16)(((sys->particleLifetime
                                  * (0xff - ((def->lifetimeRandom * (int)(s >> 0x18)) >> 8)))
                                 >> 8)
                                + 1);
        }
        p->age = 0;
        {
            u32 hasTexAnim = def->hasTexAnim;
            if (hasTexAnim != 0 && emitter->texAnim->param.randomizeInit) {
                u32 s;
                struct SplTexAnim* anim;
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

void spl_emitter_emit_children(SplElement* self, SplSystemListView* sys, SplList* freelist)
{
    SplElement* p;
    SplChildDef* def;
    int i;
    int eA, e_b, e_c, d1c;
    u32 rng_a, rng_c;

    def = sys->mDefinition->child;
    i = 0;
    if (i >= def->count)
        return;

    eA = 0;
    e_b = 0;
    e_c = 0;
    d1c = FX32_ONE;
    rng_a = SPL_RAND_MUL;
    rng_c = SPL_RAND_ADD;

    do {
        int ratio;

        p = (SplElement*)spl_list_pop_front(freelist);
        if (p == 0)
            return;

        spl_list_push_front(&sys->children, (SplNode*)p);

        p->offset = self->offset;

        ratio = def->velocityRatio + 1;

        gSPLRandomState = gSPLRandomState * rng_a + rng_c;
        p->velocity.x = ((self->velocity.x * ratio) >> 8)
                + ((def->spread * (int)(gSPLRandomState >> 0x17) - (def->spread << 8)) >> 8);

        gSPLRandomState = gSPLRandomState * rng_a + rng_c;
        p->velocity.y = ((self->velocity.y * ratio) >> 8)
                + ((def->spread * (int)(gSPLRandomState >> 0x17) - (def->spread << 8)) >> 8);

        gSPLRandomState = gSPLRandomState * rng_a + rng_c;
        p->velocity.z = ((self->velocity.z * ratio) >> 8)
                + ((def->spread * (int)(gSPLRandomState >> 0x17) - (def->spread << 8)) >> 8);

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
            SplVisibility* q = &p->visibility;
            q->baseAlpha = ((self->visibility.baseAlpha * (self->visibility.animAlpha + 1)) >> 5);
            q->animAlpha = SPL_ALPHA_MAX;
        }

        {
            int mode = def->flags.rotationType;
            switch (mode) {
                case 0:
                    p->angle = e_b;
                    p->angularSpeed = e_b;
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
        p->age = e_c;
        p->texture = def->texture;
        p->loopTimeFactor = SPL_FACTOR_ONE / (int)((u32)self->lifetime >> 1);
        p->lifeRateFactor = SPL_FACTOR_ONE / self->lifetime;

        i += 1;
    } while (i < def->count);
}
