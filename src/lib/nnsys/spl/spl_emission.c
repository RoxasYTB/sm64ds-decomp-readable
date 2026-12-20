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

void spl_util_tilt_coordinates(VecFx32* output, VecFx32* input, int sel, SplSystem* sys)
{
    switch (sel) {
        case SPL_CIRCLE_AXIS_X:
            output->x = 0;
            output->y = input->x;
            output->z = input->y;
            break;
        case 1:
            output->x = input->y;
            output->y = 0;
            output->z = input->x;
            break;
        case 0:
            output->x = input->x;
            output->y = input->y;
            output->z = 0;
            break;
        case SPL_CIRCLE_AXIS_BASIS:
            output->x = FX_MUL(input->x, sys->basisU.x) + FX_MUL(input->y, sys->basisV.x);
            output->y = FX_MUL(input->x, sys->basisU.y) + FX_MUL(input->y, sys->basisV.y);
            output->z = FX_MUL(input->x, sys->basisU.z) + FX_MUL(input->y, sys->basisV.z);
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
    SplElement* cursor;
    int acc;

    emitter = sys->m_definition;
    def = emitter->data;
    acc = def->rate + sys->callback_value;
    sys->callback_value = acc & SPL_FX_FRACTION_MASK;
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
        cursor = (SplElement*)spl_list_pop_front(list);
        if (cursor == 0)
            return;
        spl_list_push_front((SplList*)&sys->particles, (SplNode*)cursor);
        switch (def->emissionType) {
            case 0:
                cursor->offset.x = cursor->offset.y = cursor->offset.z = 0;
                break;
            case 1:
                spl_random_vec_fx32(&cursor->offset);
                cursor->offset.x = FX_MUL(cursor->offset.x, sys->emit_radius);
                cursor->offset.y = FX_MUL(cursor->offset.y, sys->emit_radius);
                cursor->offset.z = FX_MUL(cursor->offset.z, sys->emit_radius);
                break;
            case SPL_EMIT_CIRCLE:
                spl_random_vec_fx32_xy(&vec_b);
                vec_b.x = FX_MUL(vec_b.x, sys->emit_radius);
                vec_b.y = FX_MUL(vec_b.y, sys->emit_radius);
                spl_util_tilt_coordinates(&cursor->offset, &vec_b, def->circleAxis, sys);
                break;
            case SPL_EMIT_RING: {
                int q = ring_angle / count;
                fx16 s, c;
                ring_angle += DEG(360);
                s = FX_SinIdx(q >> 4);
                c = FX_CosIdx(q >> 4);
                vec_c.x = f_mul(s, sys->emit_radius);
                vec_c.y = f_mul(c, sys->emit_radius);
                vec_c.z = 0;
                spl_util_tilt_coordinates(&cursor->offset, &vec_c, def->circleAxis, sys);
                break;
            }
            case SPL_EMIT_SPHERE_RANDOM_RADIUS:
                spl_random_vec_fx32(&cursor->offset);
                cursor->offset.x = f_mul(f_mul(cursor->offset.x, sys->emit_radius), rand_scale());
                cursor->offset.y = f_mul(f_mul(cursor->offset.y, sys->emit_radius), rand_scale());
                cursor->offset.z = f_mul(f_mul(cursor->offset.z, sys->emit_radius), rand_scale());
                break;
            case SPL_EMIT_CIRCLE_RANDOM_RADIUS:
                spl_random_vec_fx32_xy(&vec_e);
                vec_e.x = f_mul(f_mul(vec_e.x, sys->emit_radius), rand_scale());
                vec_e.y = f_mul(f_mul(vec_e.y, sys->emit_radius), rand_scale());
                spl_util_tilt_coordinates(&cursor->offset, &vec_e, def->circleAxis, sys);
                break;
        }
        {
            u32 s;
            int b;
            s = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
            gSPLRandomState = s;
            b = def->velocityRandom;
            mag1 = (sys->callback_param * ((b + 0xff) - ((b * (int)(s >> 0x18)) >> 7))) >> 8;
            s = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
            gSPLRandomState = s;
            b = def->velocityRandom;
            mag2 = (sys->callback_velocity * ((b + 0xff) - ((b * (int)(s >> 0x18)) >> 7))) >> 8;
        }
        if (cursor->offset.x == 0 && cursor->offset.y == 0 && cursor->offset.z == 0)
            spl_random_vec_fx32(&nrm);
        else
            VEC_Normalize(&cursor->offset, &nrm);
        cursor->velocity.x = (nrm.x * mag1 + sys->direction.x * mag2) >> 12;
        cursor->velocity.y = (nrm.y * mag1 + sys->direction.y * mag2) >> 12;
        cursor->velocity.z = (nrm.z * mag1 + sys->direction.z * mag2) >> 12;
        cursor->base_position = sys->position;
        {
            u32 s;
            int b;
            s = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
            gSPLRandomState = s;
            b = def->scaleRandom;
            cursor->scale = (sys->callback_scale * ((b + 0xff) - ((b * (int)(s >> 0x18)) >> 7))) >> 8;
        }
        cursor->anim_scale = FX32_ONE;
        if (def->hasColorAnim && emitter->colorAnim->flags.randomStartColor) {
            u32 s;
            struct SplColorAnim* anim;
            s = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
            gSPLRandomState = s;
            anim = emitter->colorAnim;
            arr[0] = anim->start_color;
            arr[1] = def->color;
            arr[2] = anim->endColor;
            cursor->color = arr[(s >> 0x14) % (unsigned)SPL_NUM_COLORS];
        } else {
            cursor->color = def->color;
        }
        {
            u16* q = (u16*)&cursor->visibility;
            *q = (u16)((*q & ~SPL_RGB555_CHANNEL_MASK) | (sys->base_alpha & SPL_RGB555_CHANNEL_MASK));
            *q = (u16)((*q & ~SPL_RGB555_GREEN_MASK) | SPL_RGB555_GREEN_MASK);
        }
        if (def->randomInitAngle) {
            u32 s = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
            gSPLRandomState = s;
            cursor->angle = (u16)s;
        } else {
            cursor->angle = 0;
        }
        if (def->hasRotation) {
            cursor->angular_speed = (s16)((u32)((def->maxRotation - def->minRotation) * (int)(rand_val() >> 0x14)
                                          + (def->minRotation << 12))
                                    >> 12);
        } else {
            cursor->angular_speed = 0;
        }
        {
            u32 s = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
            gSPLRandomState = s;
            cursor->lifetime = (u16)(((sys->particle_lifetime
                                  * (0xff - ((def->lifetimeRandom * (int)(s >> 0x18)) >> 8)))
                                 >> 8)
                                + 1);
        }
        cursor->age = 0;
        {
            u32 hasTexAnim = def->hasTexAnim;
            if (hasTexAnim != 0 && emitter->texAnim->param.randomizeInit) {
                u32 s;
                struct SplTexAnim* anim;
                s = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
                gSPLRandomState = s;
                anim = emitter->texAnim;
                cursor->texture = anim->textures[(s >> 0x14) % anim->param.frameCount];
            } else if (hasTexAnim != 0 && !emitter->texAnim->param.randomizeInit) {
                cursor->texture = emitter->texAnim->textures[0];
            } else {
                cursor->texture = def->texture;
            }
        }
        cursor->loopTimeFactor = (u16)(SPL_FACTOR_ONE / emitter->data->loopFrames);
        cursor->lifeRateFactor = (u16)(SPL_FACTOR_ONE / cursor->lifetime);
        i += 1;
    } while (i < count);
}

void spl_emitter_emit_children(SplElement* self, SplSystemListView* sys, SplList* freelist)
{
    SplElement* cursor;
    SplChildDef* def;
    int i;
    int zero_speed, zero_angle, zero_age, unit_scale;
    u32 rng_a, rng_c;

    def = sys->m_definition->child;
    i = 0;
    if (i >= def->count)
        return;

    zero_speed = 0;
    zero_angle = 0;
    zero_age = 0;
    unit_scale = FX32_ONE;
    rng_a = SPL_RAND_MUL;
    rng_c = SPL_RAND_ADD;

    do {
        int ratio;

        cursor = (SplElement*)spl_list_pop_front(freelist);
        if (cursor == 0)
            return;

        spl_list_push_front(&sys->children, (SplNode*)cursor);

        cursor->offset = self->offset;

        ratio = def->velocityRatio + 1;

        gSPLRandomState = gSPLRandomState * rng_a + rng_c;
        cursor->velocity.x = ((self->velocity.x * ratio) >> 8)
                + ((def->spread * (int)(gSPLRandomState >> 0x17) - (def->spread << 8)) >> 8);

        gSPLRandomState = gSPLRandomState * rng_a + rng_c;
        cursor->velocity.y = ((self->velocity.y * ratio) >> 8)
                + ((def->spread * (int)(gSPLRandomState >> 0x17) - (def->spread << 8)) >> 8);

        gSPLRandomState = gSPLRandomState * rng_a + rng_c;
        cursor->velocity.z = ((self->velocity.z * ratio) >> 8)
                + ((def->spread * (int)(gSPLRandomState >> 0x17) - (def->spread << 8)) >> 8);

        cursor->base_position = self->base_position;

        {
            int c = self->scale;
            int m = (c * self->anim_scale) >> 12;
            cursor->scale = (m * (def->scaleRatio + 1)) >> 6;
        }

        cursor->anim_scale = unit_scale;

        if (def->flags.useChildColor)
            cursor->color = def->color;
        else
            cursor->color = self->color;

        {
            SplVisibility* q = &cursor->visibility;
            q->base_alpha = ((self->visibility.base_alpha * (self->visibility.animAlpha + 1)) >> 5);
            q->animAlpha = SPL_ALPHA_MAX;
        }

        {
            int mode = def->flags.rotationType;
            switch (mode) {
                case 0:
                    cursor->angle = zero_angle;
                    cursor->angular_speed = zero_angle;
                    break;
                case 1:
                    cursor->angle = self->angle;
                    cursor->angular_speed = zero_speed;
                    break;
                case SPL_ROT_INHERIT_ALL:
                    cursor->angle = self->angle;
                    cursor->angular_speed = self->angular_speed;
                    break;
            }
        }

        cursor->lifetime = def->lifetime;
        cursor->age = zero_age;
        cursor->texture = def->texture;
        cursor->loopTimeFactor = SPL_FACTOR_ONE / (int)((u32)self->lifetime >> 1);
        cursor->lifeRateFactor = SPL_FACTOR_ONE / self->lifetime;

        i += 1;
    } while (i < def->count);
}
