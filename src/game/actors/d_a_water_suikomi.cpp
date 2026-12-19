//cpp
/* The out-of-line destructor is the key function, so this TU emits
 * _ZTV/_ZTI/_ZTS17daWater_Suikomi_c; the manifest's compiler_only_output rows
 * route those (and the homeless D2) to the cartridge's own copies. The
 * registry factory daWater_Suikomi_c_classInit closes the unit
 * and ov026's .text.
 *
 * Under `#pragma defer_codegen off` .text is laid down in source order, so
 * this file is ROM-ascending.
 */
#include "SpawnInfo.h"
#include "daWater_Suikomi_c.h"
#include "math/CalcLib.h"
#include "nitro/fx/fx.h"

/* dCc_c flags / vulnFlags / hitFlags bits, after the bit table in include/dCc_c.h. */
enum {
    CC_CHAR_MOVE = 0x2,
    CC_CHAR_PROJECTILE = 0x4,
    CC_PLAYER_INTERACT = 0x800000
};

/* The ROM member-function-pointer constants the state table copies from
 * (unlicensed .data). */
extern daWater_Suikomi_c::StateFn sSuikomiInitState0Pmf;
extern daWater_Suikomi_c::StateFn sSuikomiState0Pmf;

struct SuikomiStateTable {
    daWater_Suikomi_c::State state;
    u8 tailFill[0x18];
};
extern SuikomiStateTable sSuikomiState;

/* The collider offset. */
extern Vector3 sSuikomiColliderOffset;

#pragma defer_codegen off

/* The key function. D1 stores the vtable, destroys mWithMeshClsn (+0x150)
 * and mdCcAcPos_c (+0x110) in reverse declaration order, then runs
 * dEnemyBase_c's D2; D0 does the same and hands the object to the inline
 * operator delete. The base-object D2 mwcc also emits has no home in the
 * cartridge. */
daWater_Suikomi_c::~daWater_Suikomi_c() {}

/* Looks up the actor the collider last touched (mdCcAcPos_c.otherOwner) and
 * does nothing with it: the ROM body returns either way. */
void daWater_Suikomi_c::CheckContact() {
    unsigned int id = mdCcAcPos_c.otherOwner;
    if (id == 0)
        return;
    dActor_c *other = dActor_c::FindWithID(id);
    if (other == 0)
        return;
}

/* The state's per-frame function (the record's second member pointer). */
int daWater_Suikomi_c::State0() {
    CheckContact();
    return 1;
}

/* The state's entry function (the record's first member pointer). */
int daWater_Suikomi_c::InitState0() {
    return 1;
}

/* Installs a state record at +0x30c and runs its entry function. */
int daWater_Suikomi_c::SetState(State *state) {
    mState = state;
    State *s = mState;
    if (s->mInit == 0)
        return 1;
    return (this->*(s->mInit))();
}

/* Empty in the ROM: four bytes, `bx lr`. Behavior still calls it. */
void daWater_Suikomi_c::EmptySuikomiStep() {}

int daWater_Suikomi_c::CleanupResources() {
    return 1;
}

/* fBase_c slot 12. Empty in the ROM: four bytes, `bx lr`. */
void daWater_Suikomi_c::OnPendingDestroy() {}

/* Draws nothing: the suction has no model of its own. */
int daWater_Suikomi_c::Render() {
    return 1;
}

int daWater_Suikomi_c::Behavior() {
    DecIfAbove0_Short(&mStateTimer);
    State *s = mState;
    if (s->mMain != 0) {
        (this->*(s->mMain))();
    }
    UpdatePos(&mdCcAcPos_c);
    mAngle.x = mPrevAngle.x;
    mAngle.y = mPrevAngle.y;
    mAngle.z = mPrevAngle.z;
    EmptySuikomiStep();
    mdCcAcPos_c.Clear();
    mdCcAcPos_c.Update();
    return 1;
}

int daWater_Suikomi_c::InitResources() {
    Vector3 vec;
    mUnusedParam = param1 & 0xff;
    vec = sSuikomiColliderOffset;
    mdCcAcPos_c.Init(this, vec, 0x64000, 0xa4000, CC_CHAR_MOVE | CC_CHAR_PROJECTILE | CC_PLAYER_INTERACT, 0);
    SetState(&sSuikomiState.state);
    return 1;
}

daWater_Suikomi_c *daWater_Suikomi_c_classInit() {
    return new daWater_Suikomi_c();
}

SuikomiStateTable sSuikomiState = {
    {sSuikomiInitState0Pmf, sSuikomiState0Pmf},
    {},
};

/* The collider offset InitState passes to mdCcAcPos_c::Init. Zero-filled, so
 * it is storage only; the consumer above reads it as a Vector3, which is also
 * the symbol's 12-byte extent to the next datum.
 * Parsed as C: a C++ Vector3 declares a destructor, and a global one would add
 * its __sinit registration to .init, which the cartridge does not have. */
#pragma cplusplus off
Vector3 sSuikomiColliderOffset;
#pragma cplusplus on

extern "C" SpawnInfo<daWater_Suikomi_c> g_profile_WATER_SUIKOMI = {daWater_Suikomi_c_classInit,
                                                                   247,
                                                                   105,
                                                                   0x00000002,
                                                                   0x01000000,
                                                                   0x01000000,
                                                                   0x01000000,
                                                                   0x01000000};
