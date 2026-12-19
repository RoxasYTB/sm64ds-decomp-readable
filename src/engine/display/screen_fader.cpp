#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "engine/display/fader_wipe.h"
#include "engine/display/fader_none.h"
#include "game/game_decls.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_display.h"
#include "engine/model/model_base.h"
#include "engine/math/matrix_stack.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/fx/fx_coprocessor.h"

#include "nitro/os/os_cache_ops.h"

#define FADER_BRIGHTNESS_MAX   16
#define FADER_BACKDROP_BYTES   2
#define FADER_BLEND_ALL_PLANES (GX_PLANEMASK_ALL | GX_BLEND_PLANEMASK_BD)
int approach_linear(fx32& value, fx32 target, fx32 step);

extern "C" {
char s_fader_black_backdrop[4];
}

dFader_c::~dFader_c()
{ }

dFdBrightness_c::~dFdBrightness_c()
{ }

void dFdBrightness_c::advance_fade()
{
    fx32 before = curr_interp;
    int level;

    advance_interp();
    if (curr_interp == before)
        return;

    level = -(curr_interp << 4) >> 12;
    GX_SetMasterBrightness(level);
    GXS_SetMasterBrightness(level);
    if (level > -FADER_BRIGHTNESS_MAX)
        return;

    DC_FlushRange(s_fader_black_backdrop, FADER_BACKDROP_BYTES);
    GX_LoadBGPltt(s_fader_black_backdrop, 0, FADER_BACKDROP_BYTES);
    GXS_LoadBGPltt(s_fader_black_backdrop, 0, FADER_BACKDROP_BYTES);
}

int dFdBrightness_c::set_backward_time(u32 frames, u32 extra)
{
    if (frames == 0) {
        speed = -FX32_ONE;
    } else {
        speed = FX_Div(-FX32_ONE, (frames << 12));
    }
    return is_at_start();
}

int dFdBrightness_c::set_forward_time(u32 frames, u32 extra)
{
    if (frames == 0) {
        speed = FX32_ONE;
    } else {
        speed = FX_Div(FX32_ONE, (frames << 12));
    }
    return is_at_end();
}

int dFdBrightness_c::is_at_start()
{
    return curr_interp == 0;
}

int dFdBrightness_c::is_at_end()
{
    return curr_interp == FX32_ONE;
}

int dFdBrightness_c::is_between_start_and_end()
{
    if (is_at_start() == 0 && is_at_end() == 0)
        return 1;
    return 0;
}

void dFdBrightness_c::set_to_end()
{
    curr_interp = FX32_ONE;
}

void dFdBrightness_c::set_to_start()
{
    curr_interp = 0;
}

void dFader_c::advance_interp()
{
    fx32 step = speed;
    fx32 target = step >= 0 ? FX32_ONE : 0;
    if (step < 0)
        step = -step;
    approach_linear(curr_interp, target, step);
}

dFdColor_c::~dFdColor_c()
{ }

void dFdColor_c::advance_fade()
{
    int old = curr_interp;
    advance_interp();
    if (curr_interp == old)
        return;
    {
        unsigned short color = this->color;
        int m = color ? FADER_BRIGHTNESS_MAX : -FADER_BRIGHTNESS_MAX;
        int r = (curr_interp * m) >> 12;
        if (r != 0) {
            G2_SetBlendBrightness(FADER_BLEND_ALL_PLANES, r);
            G2S_SetBlendBrightness(FADER_BLEND_ALL_PLANES, r);
        } else {
            G2_BlendNone();
            G2S_BlendNone();
        }
    }
}

dFdWipe_c::dFdWipe_c()
{ }

dFdWipe_c::~dFdWipe_c()
{ }

void dFdWipe_c::advance_fade()
{
    fx32 old = curr_interp;
    fx32 cur;
    advance_interp();
    cur = curr_interp;
    if (cur == 0 && cur == old)
        return;
    if (cur == FX32_ONE) {
        G2_SetBlendBrightness(FADER_BLEND_ALL_PLANES, -FADER_BRIGHTNESS_MAX);
    } else {
        if (speed != 0) {
            if (old != FX32_ONE)
                G2_BlendNone();
        }
        if (curr_interp != 0) {
            fx32 scale = FX_MUL(FX32_CONST(1) - curr_interp, FX32_CONST(32));
            matrix4_x3_from_translation(&g_scratch_mtx, 0, 0, -FX32_ONE);
            matrix4_x3_apply_in_place_to_scale(&g_scratch_mtx, scale, scale, scale);
            matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, DEG(90));
            model.data.Render(&g_scratch_mtx, 0);
        }
    }
    if (curr_interp == old)
        return;
    {
        u16 color = this->color;
        int m = color ? FADER_BRIGHTNESS_MAX : -FADER_BRIGHTNESS_MAX;
        int prod = curr_interp * m;
        int r = prod >> 12;
        if (r != 0) {
            G2S_SetBlendBrightness(FADER_BLEND_ALL_PLANES, r);
        } else {
            G2_BlendNone();
            G2S_BlendNone();
        }
    }
}

void dFdWipe_c::load_and_set_file(u16 ov0_id)
{
    model.load_and_set_file(ov0_id, 0, -1);
}

dFdDummy_c::dFdDummy_c()
{ }

dFdDummy_c::~dFdDummy_c()
{ }

void dFdDummy_c::advance_fade()
{
    advance_interp();
}

int dFdDummy_c::set_backward_time(u32, u32)
{
    speed = -FX32_ONE;
    return is_at_start();
}

int dFdDummy_c::set_forward_time(u32, u32)
{
    speed = FX32_ONE;
    return is_at_end();
}
