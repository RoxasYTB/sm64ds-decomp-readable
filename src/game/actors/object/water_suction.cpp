#include "game/actor/spawn_params.h"
#include "game/actors/object/water_suction.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_types.h"

extern daWater_Suikomi_c::StateFn sSuikomiInitState0Pmf;
extern daWater_Suikomi_c::StateFn sSuikomiState0Pmf;

struct SuikomiStateTable {
    daWater_Suikomi_c::State state;
    u8 tailFill[0x18];
};
extern SuikomiStateTable sSuikomiState;

extern Vector3 sSuikomiColliderOffset;
#define WATER_SUIKOMI_UNUSED_PARAM_MASK 0xff

#pragma defer_codegen off

daWater_Suikomi_c::~daWater_Suikomi_c() {}

void daWater_Suikomi_c::CheckContact() {
    unsigned int id = mdCcAcPos_c.otherOwner;
    if (id == 0)
        return;
    dActor_c *other = dActor_c::FindWithID(id);
    if (other == 0)
        return;
}

int daWater_Suikomi_c::State0() {
    CheckContact();
    return 1;
}

int daWater_Suikomi_c::InitState0() {
    return 1;
}

int daWater_Suikomi_c::SetState(State *state) {
    mState = state;
    State *s = mState;
    if (s->mInit == 0)
        return 1;
    return (this->*(s->mInit))();
}

void daWater_Suikomi_c::EmptySuikomiStep() {}

int daWater_Suikomi_c::CleanupResources() {
    return 1;
}

void daWater_Suikomi_c::OnPendingDestroy() {}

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
    mUnusedParam = param1 & WATER_SUIKOMI_UNUSED_PARAM_MASK;
    vec = sSuikomiColliderOffset;
    mdCcAcPos_c.Init(this, vec, FX32_CONST(100), FX32_CONST(164), DCC_CHAR_MOVEMENT | DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);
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
