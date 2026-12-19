//cpp
/* Reconstructed ov019/daSldMng_c translation unit.
 *
 * Ice slide manager. Its RTTI names daSldMng_c; overlay_actors
 * maps ov019 ICE_SLIDE_MANAGER (356). ov019 also has RACING_PENGUIN -- this
 * TU is the slide manager.
 *
 * mwccarm emits ordinary function sections in reverse source order. Keep the
 * factory first. The inline destructor declared last in daSldMng_c emits the
 * retail D1/D0 pair first and emits no D2 body.
 *
 * What stays:
 * - sSldMngPos keeps its ROM-address name (the Vector3 spawn
 *   position; nothing in the ROM names it).
 * - g_profile_SLIDER_MANAGER stays outside this TU (S14):
 *   defining it here would emit .data this entry is not licensed to own.
 * - pad_0d7 is never dereferenced.
 */

#include "daSldMng_c.h"
#include "Sound.h"
#include "math/CalcLib.h"
#include "sound_data.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define SLD_MNG_INIT_RESOURCES_KILL_TIMER_FRAMES 120

/* The spawn position, ov019 sSldMngPos. Nothing in the ROM names it.
 * The cartridge's initializer stores the three fields and registers
 * _ZN7Vector3D1Ev, so the object sits in .bss and mwcc's
 * __sinit_d_a_sld_mng.cpp emits the stores. The wrapper is local; the
 * manifest aliases its destructor to the ROM's _ZN7Vector3D1Ev. */
struct SldMngVec3 : Vector3 {
    SldMngVec3(fx32 a, fx32 b, fx32 c) {
        x = a;
        y = b;
        z = c;
    }
    ~SldMngVec3();
};

SldMngVec3 sSldMngPos(-0x12a0000, 0x700000, -0x200000);

/* Reconstructed source-style name. SM64DS proves daSldMng_c through RTTI,
 * allocation size, vtable identity, and the SLIDER_MANAGER registry profile;
 * later EAD lineage supplies classInit. Exact original spelling is not
 * preserved. Historical alias: daSldMng_c_Spawn. */
daSldMng_c *daSldMng_c_classInit() {
    return new daSldMng_c();
}

int daSldMng_c::InitResources() {
    mPos.x = sSldMngPos.x;
    mPos.y = sSldMngPos.y;
    mPos.z = sSldMngPos.z;
    mKillTimer = SLD_MNG_INIT_RESOURCES_KILL_TIMER_FRAMES;
    return 1;
}

int daSldMng_c::Behavior() {
    switch (mState) {
    case 0:
        if (DistToCPlayer() < FX32_CONST(384)) {
            Sound::PlaySub(NCS_BGM_NAZO, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), false);
            ++mState;
        }
        break;
    case 1:
        if (DecIfAbove0_Short(&mKillTimer) == 0) {
            Sound::PlaySub(NCS_BGM_NAZO, SOUND_VOLUME_MAX, 0, FX32_CONST(21.4), false);
            KillAndTrackInDeathTable();
        }
        break;
    }
    return 1;
}
/* -------------------------------------------------------------------------- */
/* ROM ordinals 0 and 1 -- _ZN10daSldMng_cD1Ev daSldMng_c size 0x24 and       */
/* _ZN10daSldMng_cD0Ev daSldMng_c size 0x38 -- are NOT written here.         */
/*                                                                            */
/* The destructor is defined INLINE in include/daSldMng_c.h. Written           */
/* out-of-line here the real destructor makes mwccarm emit D0 BEFORE D1, the   */
/* reverse of the cartridge's order, which objisolate refuses for the whole    */
/* translation unit, and it emits a third D2 body with no ROM home. The inline */
/* definition gives the retail D1/D0 pair in ROM order and no D2, while        */
/* InitResources -- declared out-of-line above and first in the class body --  */
/* keeps this TU as the class's key-function TU, so it still owns the complete */
/* _ZTV/_ZTI/_ZTS group declared in this entry's compiler_only_output. D0 is   */
/* that destructor plus dActor_c's inherited inline `operator delete`; slot 17 */
/* is the deleting variant.                                                    */
/*                                                                            */
/* The body is genuinely empty: the class adds no member with a destructor to  */
/* dActor_c, so the ROM's D1 is a vptr store and the base chain, nothing more. */
/* -------------------------------------------------------------------------- */
