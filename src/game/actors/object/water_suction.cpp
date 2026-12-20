#include "game/actor/spawn_params.h"
#include "game/actors/object/water_suction.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_types.h"

extern daWater_Suikomi_c::state_fn s_suikomi_init_state0_pmf;
extern daWater_Suikomi_c::state_fn s_suikomi_state0_pmf;

struct SuikomiStateTable {
    daWater_Suikomi_c::MachineState state;
    u8 tail_fill[0x18];
};
extern SuikomiStateTable s_suikomi_state;

extern FxVec3 s_suikomi_collider_offset;
#define WATER_SUIKOMI_UNUSED_PARAM_MASK 0xff

#pragma defer_codegen off

daWater_Suikomi_c::~daWater_Suikomi_c()
{ }

void daWater_Suikomi_c::check_contact()
{
    unsigned int id = md_cc_ac_pos_c.other_owner;
    if (id == 0)
        return;
    dActor_c* other = dActor_c::find_with_id(id);
    if (other == 0)
        return;
}

int daWater_Suikomi_c::update_suck()
{
    check_contact();
    return 1;
}

int daWater_Suikomi_c::init_suck()
{
    return 1;
}

int daWater_Suikomi_c::set_state(MachineState* state)
{
    m_state = state;
    MachineState* s = m_state;
    if (s->m_init == 0)
        return 1;
    return (this->*(s->m_init))();
}

void daWater_Suikomi_c::empty_suikomi_step()
{ }

int daWater_Suikomi_c::cleanup_resources()
{
    return 1;
}

void daWater_Suikomi_c::on_pending_destroy()
{ }

int daWater_Suikomi_c::render()
{
    return 1;
}

int daWater_Suikomi_c::behavior()
{
    dec_if_above0_short(&m_state_timer);
    MachineState* s = m_state;
    if (s->m_main != 0) {
        (this->*(s->m_main))();
    }
    update_pos(&md_cc_ac_pos_c);
    m_angle.x = m_prev_angle.x;
    m_angle.y = m_prev_angle.y;
    m_angle.z = m_prev_angle.z;
    empty_suikomi_step();
    md_cc_ac_pos_c.clear();
    md_cc_ac_pos_c.refresh_frame();
    return 1;
}

int daWater_Suikomi_c::init_resources()
{
    FxVec3 vec;
    m_unused_param = create_param & WATER_SUIKOMI_UNUSED_PARAM_MASK;
    vec = s_suikomi_collider_offset;
    md_cc_ac_pos_c.init(
            this,
            vec,
            FX32_CONST(100),
            FX32_CONST(164),
            DCC_CHAR_MOVEMENT | DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT,
            0
    );
    set_state(&s_suikomi_state.state);
    return 1;
}

daWater_Suikomi_c* da_water_suikomi_c_class_init()
{
    return new daWater_Suikomi_c();
}

SuikomiStateTable s_suikomi_state = {
    { s_suikomi_init_state0_pmf, s_suikomi_state0_pmf },
    {},
};

#pragma cplusplus off
FxVec3 s_suikomi_collider_offset;
#pragma cplusplus on

extern "C" SpawnInfo<daWater_Suikomi_c> g_profile_water_suikomi = {
    da_water_suikomi_c_class_init, 247, 105, 0x00000002, 0x01000000, 0x01000000, 0x01000000, 0x01000000
};
