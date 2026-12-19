#include "nnsys/spl/spl_private.h"

struct ScaleAnim {
    short start;
    short mid;
    short end;
    unsigned char in;
    unsigned char out;
};

void spl_anim_scale(SplElement* ptcl, SplParticleDef* def, int lifeRate)
{
    struct ScaleAnim* anim = def->scaleAnim;
    unsigned char in = anim->in;
    unsigned char out = anim->out;
    if (lifeRate < in) {
        short start = anim->start;
        ptcl->animScale = start + lifeRate * (anim->mid - start) / in;
        return;
    }
    if (lifeRate < out) {
        ptcl->animScale = anim->mid;
        return;
    }
    {
        short end = anim->end;
        ptcl->animScale
                = end + (lifeRate - SPL_LIFE_RATE_MAX) * (end - anim->mid) / (SPL_LIFE_RATE_MAX - out);
    }
}

void spl_anim_color(SplElement* ptcl, SplParticleDef* data, int age)
{
    SplParticleData* header = data->data;
    struct SplColorAnim* ramp = data->colorAnim;
    u8 stop1 = ramp->stop1;
    u8 stop2 = ramp->stop2;
    u8 stop3 = ramp->stop3;

    if (age < stop1) {
        ptcl->color = ramp->startColor;
        return;
    }
    if (age < stop2) {
        u16 hi_color = header->color;
        u16 lo_color = ramp->startColor;
        int red_hi = hi_color & SPL_RGB555_CHANNEL_MASK;
        int red_lo = lo_color & SPL_RGB555_CHANNEL_MASK;
        int green_hi_raw = hi_color >> 5;
        int green_hi = green_hi_raw & SPL_RGB555_CHANNEL_MASK;
        int green_lo_raw = lo_color >> 5;
        int green_lo = green_lo_raw & SPL_RGB555_CHANNEL_MASK;
        int blue_hi_raw = hi_color >> 10;
        int blue_hi = blue_hi_raw & SPL_RGB555_CHANNEL_MASK;
        int blue_lo_raw = lo_color >> 10;
        int blue_lo = blue_lo_raw & SPL_RGB555_CHANNEL_MASK;
        int lerp = ramp->flags.interpolate;
        int num = age - stop1;
        int denom = stop2 - stop1;
        if (lerp == 0)
            num = denom;
        int blue_diff = blue_hi - blue_lo;
        int blue_mul = num * blue_diff;
        int blue_step = blue_mul / denom;
        int red_diff = red_hi - red_lo;
        int red_mul = num * red_diff;
        int red_step = red_mul / denom;
        int green_diff = green_hi - green_lo;
        int green_mul = num * green_diff;
        int green_step = green_mul / denom;
        int green = green_lo + green_step;
        int red = red_lo + red_step;
        int blue = blue_lo + blue_step;
        ptcl->color = (red | (green << 5) | (blue << 10));
        return;
    }
    if (age < stop3) {
        u16 lo_color = header->color;
        u16 hi_color = ramp->endColor;
        int red_lo = lo_color & SPL_RGB555_CHANNEL_MASK;
        int red_hi = hi_color & SPL_RGB555_CHANNEL_MASK;
        int green_lo_raw = lo_color >> 5;
        int green_lo = green_lo_raw & SPL_RGB555_CHANNEL_MASK;
        int green_hi_raw = hi_color >> 5;
        int green_hi = green_hi_raw & SPL_RGB555_CHANNEL_MASK;
        int blue_lo_raw = lo_color >> 10;
        int blue_lo = blue_lo_raw & SPL_RGB555_CHANNEL_MASK;
        int blue_hi_raw = hi_color >> 10;
        int blue_hi = blue_hi_raw & SPL_RGB555_CHANNEL_MASK;
        int lerp = ramp->flags.interpolate;
        int num = age - stop2;
        int denom = stop3 - stop2;
        if (lerp == 0)
            num = denom;
        int blue_diff = blue_hi - blue_lo;
        int blue_mul = num * blue_diff;
        int blue_step = blue_mul / denom;
        int red_diff = red_hi - red_lo;
        int red_mul = num * red_diff;
        int red_step = red_mul / denom;
        int green_diff = green_hi - green_lo;
        int green_mul = num * green_diff;
        int green_step = green_mul / denom;
        int green = green_lo + green_step;
        int red = red_lo + red_step;
        int blue = blue_lo + blue_step;
        ptcl->color = (red | (green << 5) | (blue << 10));
        return;
    }
    ptcl->color = ramp->endColor;
}

struct AlphaStops {
    u16 start : 5;
    u16 mid : 5;
    u16 end : 5;
    u16 pad : 1;
};

struct AlphaAnim {
    struct AlphaStops alpha;
    u8 randomRange;
    u8 flags;
    u8 in;
    u8 out;
};

void spl_anim_alpha(struct SplAlphaView* ptcl, SplParticleDef* def, int lifeRate)
{
    struct AlphaAnim* anim = def->alphaAnim;
    int in = anim->in;
    int out = anim->out;
    int value;
    if (lifeRate < in) {
        int start = anim->alpha.start;
        int mid = anim->alpha.mid;
        int difference = mid - start;
        int step = lifeRate * difference / in;
        value = step + start;
    } else if (lifeRate < out) {
        value = anim->alpha.mid;
    } else {
        int mid = anim->alpha.mid;
        int end = anim->alpha.end;
        int difference = end - mid;
        int step = (lifeRate - SPL_LIFE_RATE_MAX) * difference / (SPL_LIFE_RATE_MAX - out);
        value = step + end;
    }
    u16* visibility = &ptcl->visibility;
    u32 s = gSPLRandomState * SPL_RAND_MUL + SPL_RAND_ADD;
    gSPLRandomState = s;
    int range = anim->randomRange;
    u16 old = *visibility;
    *visibility
            = ((old & ~SPL_RGB555_GREEN_MASK)
               | ((((u32)((value * (SPL_LIFE_RATE_MAX - ((range * (int)(s >> 0x18)) >> 8))) << 8) >> 0x10)
                   & SPL_RGB555_CHANNEL_MASK)
                  << 5));
}

void spl_anim_texture(SplElement* ptcl, SplParticleDef* def, int lifeRate)
{
    struct SplTexAnim* anim = def->texAnim;
    int i;
    for (i = 0; i < anim->param.frameCount; i++) {
        if (lifeRate < anim->param.step * (i + 1)) {
            ptcl->texture = anim->textures[i];
            return;
        }
    }
}

void spl_anim_child_scale(SplElement* ptcl, SplParticleDef* def, int lifeRate)
{
    int endScale;
    int delta;
    endScale = def->child->endScale;
    delta = (endScale - FX32_CONST(1.0)) * (lifeRate - SPL_LIFE_RATE_MAX) / SPL_LIFE_RATE_MAX;
    ptcl->animScale = endScale + delta;
}

void spl_anim_child_alpha(struct SplAlphaView* ptcl, void* def, int lifeRate)
{
    u16* visibility = &ptcl->visibility;
    u16 alpha = ((SPL_LIFE_RATE_MAX - lifeRate) * SPL_ALPHA_MAX) / SPL_LIFE_RATE_MAX;
    *visibility = (*visibility & ~SPL_RGB555_GREEN_MASK) | ((alpha & SPL_RGB555_CHANNEL_MASK) << 5);
}
