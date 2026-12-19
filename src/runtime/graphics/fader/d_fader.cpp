//cpp
/* The screen-fade family: abstract dFader_c,
 * dFdBrightness_c driving MASTER_BRIGHT, dFdColor_c driving BLDY, dFdWipe_c
 * covering the screen with a scaled model, and the no-op dFdDummy_c embedded
 * in dScDSMT_c. mwccarm emits .text sections in reverse source order, so the
 * definitions below run ROM-descending.
 *
 * ~dFader_c() defines the whole destructor family here: mwccarm emits the
 * synthesized variants with the definition, so D2, D0 and D1 land at
 * in cartridge order.
 *
 * leftovers:
 * - The 0x400xxxx MMIO addresses stay literal; no shared register-name
 *   header owns them.
 */
#include "types.h"
#include "nitro/fx/fx.h"
#include "dFdWipe_c.h"
#include "dFdDummy_c.h"
#include "decl_common.h"
#include "nitro/gx/g2.h"
#include "nitro/gx/gx.h"
#include "dExtModel_c.h"
#include "math/MtxStack.h"
#include "nitro/gx/gx_load.h"
#include "nitro/fx/fx_cp.h"

// These helpers have native definitions but no shared declaration yet.
#include "nitro/os/cache.h"

#define FADER_BRIGHTNESS_MAX   16 /* master brightness runs from -16 (black) to 16 (white) */
#define FADER_BACKDROP_BYTES   2  /* sFaderBlackBackdrop is one palette color */
#define FADER_BLEND_ALL_PLANES (GX_PLANEMASK_ALL | GX_BLEND_PLANEMASK_BD) /* G2_SetBlendBrightness plane mask: every layer and the backdrop */
int ApproachLinear(fx32 &value, fx32 target, fx32 step);

/* Black backdrop colour AdvanceFade reloads (first halfword). The symbol
   runs to FileLoader's gAssetHandleCount, so the object is four zero bytes. */
extern "C" {
char sFaderBlackBackdrop[4];
}

dFader_c::~dFader_c()
{
}

dFdBrightness_c::~dFdBrightness_c()
{
}

/* One frame of the brightness fade. Nothing reaches the hardware unless the
   interpolator actually moved, so a settled fade costs two loads. 0x400006c
   and 0x400106c are MASTER_BRIGHT for the main and sub engines; the level is
   negated and rescaled from 20.12 into the register's 5-bit field. Past full
   black the backdrop palette is reloaded as well. */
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

/* Fade out over `frames` frames: the same rate with the sign flipped.
   `extra` is not read. Callers still pass it (always 0). */
int dFdBrightness_c::SetBackwardTime(u32 frames, u32 extra) {
    if (frames == 0) {
        speed = -FX32_ONE;
    } else {
        speed = FX_Div(-FX32_ONE, (frames << 12));
    }
    return IsAtStart();
}

/* Fade in over `frames` frames: speed = 1.0 / frames. 0 means "instant". */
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

/* True while the fade is in motion: neither snapped to 0.0 nor to 1.0. Both
   calls go through the vtable (slots 5 and 6), which is how the ROM reaches
   them and how the slot assignment in dFader_c.h was established. */
int dFdBrightness_c::IsBetweenStartAndEnd()
{
    if (IsAtStart() == 0 && IsAtEnd() == 0)
        return 1;
    return 0;
}

/* Snaps the fade to its end: 1.0 in 20.12 fixed point. */
void dFdBrightness_c::SetToEnd()
{
    currInterp = FX32_ONE;
}

/* Snaps the fade to its start: 0.0 in 20.12 fixed point. */
void dFdBrightness_c::SetToStart()
{
    currInterp = 0;
}

/* Step currInterp one frame toward its target. A positive speed fades toward
   1.0, a negative one toward 0.0; the helper takes a nonnegative step. */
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

/* The empty C1 is the clearest single statement of the chain's shape:
   dFader_c's vptr, then dFdBrightness_c's plus its two field stores, then
   dFdColor_c's plus its field store, then this class's own, then
   dExtSimpleModel_c::dExtSimpleModel_c() at +0x10 -- all base ctors inline in their headers, which
   is why the whole chain flattens into this one body. */
dFdWipe_c::dFdWipe_c()
{
}

/* ~dFdWipe_c: store this class's vptr, destroy the dExtSimpleModel_c member (out of
   line), run the dFdColor_c sub-object destructor, and -- for D0 -- operator
   delete. */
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

/* Vtable slot 2. The whole body is a tail call into the base chain's own
   AdvanceInterp -- `this' rides through in r0 untouched, which is exactly
   what the inherited implementation wants. */
void dFdDummy_c::AdvanceFade()
{
    AdvanceInterp();
}

/* dFdDummy_c::SetBackwardTime -- writes speed = -0x1000, then a genuine
   virtual call through slot 5 (same inherited bodies as below). */
int dFdDummy_c::SetBackwardTime(u32, u32) {
    speed = -FX32_ONE;
    return IsAtStart();
}

/* dFdDummy_c::SetForwardTime -- writes speed = 0x1000, then makes a genuine
   virtual call through slot 6 (dFdDummy_c overrides none of slots 5-9, so
   this lands on dFdColor_c/dFdBrightness_c's own inherited body). */
int dFdDummy_c::SetForwardTime(u32, u32) {
    speed = FX32_ONE;
    return IsAtEnd();
}
