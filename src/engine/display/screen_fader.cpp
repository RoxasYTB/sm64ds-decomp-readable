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
int ApproachLinear(fx32 &value, fx32 target, fx32 step);

extern "C" {
char sFaderBlackBackdrop[4];
}

dFader_c::~dFader_c()
{
}

dFdBrightness_c::~dFdBrightness_c()
{
}

void dFdBrightness_c::AdvanceFade()
{
    fx32 before = currInterp;
    int level;

    AdvanceInterp();
    if (currInterp == before)
        return;

    level = -(currInterp << 4) >> 12;
    GX_SetMasterBrightness(level);
    GXS_SetMasterBrightness(level);
    if (level > -FADER_BRIGHTNESS_MAX)
        return;

    DC_FlushRange(sFaderBlackBackdrop, FADER_BACKDROP_BYTES);
    GX_LoadBGPltt(sFaderBlackBackdrop, 0, FADER_BACKDROP_BYTES);
    GXS_LoadBGPltt(sFaderBlackBackdrop, 0, FADER_BACKDROP_BYTES);
}

int dFdBrightness_c::SetBackwardTime(u32 frames, u32 extra) {
    if (frames == 0) {
        speed = -FX32_ONE;
    } else {
        speed = FX_Div(-FX32_ONE, (frames << 12));
    }
    return IsAtStart();
}

int dFdBrightness_c::SetForwardTime(u32 frames, u32 extra) {
    if (frames == 0) {
        speed = FX32_ONE;
    } else {
        speed = FX_Div(FX32_ONE, (frames << 12));
    }
    return IsAtEnd();
}

int dFdBrightness_c::IsAtStart()
{
    return currInterp == 0;
}

int dFdBrightness_c::IsAtEnd()
{
    return currInterp == FX32_ONE;
}

int dFdBrightness_c::IsBetweenStartAndEnd()
{
    if (IsAtStart() == 0 && IsAtEnd() == 0)
        return 1;
    return 0;
}

void dFdBrightness_c::SetToEnd()
{
    currInterp = FX32_ONE;
}

void dFdBrightness_c::SetToStart()
{
    currInterp = 0;
}

void dFader_c::AdvanceInterp()
{
    fx32 step = speed;
    fx32 target = step >= 0 ? FX32_ONE : 0;
    if (step < 0)
        step = -step;
    ApproachLinear(currInterp, target, step);
}

dFdColor_c::~dFdColor_c()
{
}

void dFdColor_c::AdvanceFade()
{
    int old = currInterp;
    AdvanceInterp();
    if (currInterp == old) return;
    {
        unsigned short color = this->color;
        int m = color ? FADER_BRIGHTNESS_MAX : -FADER_BRIGHTNESS_MAX;
        int r = (currInterp * m) >> 12;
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
{
}

dFdWipe_c::~dFdWipe_c()
{
}

void dFdWipe_c::AdvanceFade()
{
    fx32 old = currInterp;
    fx32 cur;
    AdvanceInterp();
    cur = currInterp;
    if (cur == 0 && cur == old) return;
    if (cur == FX32_ONE) {
        G2_SetBlendBrightness(FADER_BLEND_ALL_PLANES, -FADER_BRIGHTNESS_MAX);
    } else {
        if (speed != 0) {
            if (old != FX32_ONE)
                G2_BlendNone();
        }
        if (currInterp != 0) {
            fx32 scale = FX_MUL(FX32_CONST(1) - currInterp, FX32_CONST(32));
            Matrix4x3_FromTranslation(&gScratchMtx, 0, 0, -FX32_ONE);
            Matrix4x3_ApplyInPlaceToScale(&gScratchMtx, scale, scale, scale);
            Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, DEG(90));
            model.data.Render(&gScratchMtx, 0);
        }
    }
    if (currInterp == old)
        return;
    {
        u16 color = this->color;
        int m = color ? FADER_BRIGHTNESS_MAX : -FADER_BRIGHTNESS_MAX;
        int prod = currInterp * m;
        int r = prod >> 12;
        if (r != 0) {
            G2S_SetBlendBrightness(FADER_BLEND_ALL_PLANES, r);
        } else {
            G2_BlendNone();
            G2S_BlendNone();
        }
    }
}

void dFdWipe_c::LoadAndSetFile(u16 ov0ID)
{
    model.LoadAndSetFile(ov0ID, 0, -1);
}

dFdDummy_c::dFdDummy_c()
{
}

dFdDummy_c::~dFdDummy_c()
{
}

void dFdDummy_c::AdvanceFade()
{
    AdvanceInterp();
}

int dFdDummy_c::SetBackwardTime(u32, u32) {
    speed = -FX32_ONE;
    return IsAtStart();
}

int dFdDummy_c::SetForwardTime(u32, u32) {
    speed = FX32_ONE;
    return IsAtEnd();
}
