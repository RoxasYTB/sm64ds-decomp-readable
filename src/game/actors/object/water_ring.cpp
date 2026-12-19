#pragma defer_codegen off

#include "game/game_common.h"
#include "game/actors/object/water_ring.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_texture_srt.h"
#include "game/player/player_actor.h"
#include "engine/math/approach_helpers.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "game/actors/object/manta_ray.h"
#include "game/actors/object/jet_stream.h"

#define ACTOR_PLAYER 191
#define WATER_RING_HEAL_AMOUNT 0x100
#define WATER_RING_ALPHA_FULL 0x1f
#define WATER_RING_ALPHA_MIN 2
#define WATER_RING_PASSED_FADE_STEP 2
#define WATER_RING_PASSED_GROW_STEP 0x199
#define WATER_RING_PASSED_MAX_SCALE 0x2ffd
#define WATER_RING_PASSED_FRAMES 100
#define WATER_RING_ACTIVE_FRAMES 200
#define WATER_RING_FADE_START_FRAMES 30
#define WATER_RING_TYPE_MANTA 1
#define WATER_RING_TYPE_HAKIDASI 2
#define WATER_RING_TYPE_PARAM_MASK 0xff
#define WATER_RING_BASE_SCALE_STEP_MANTA 0x333
#define WATER_RING_BASE_SCALE_STEP 0x199
#define WATER_RING_WOBBLE_PHASE_STEP 0x1000
#define WATER_RING_WOBBLE_AMPLITUDE 0x400
#define WATER_RING_SPIN_PHASE_STEP 0x800
#define WATER_RING_SPIN_AMPLITUDE 0x100

extern daWater_Ring_c::MachineState s_passed_state;
extern daWater_Ring_c::MachineState s_active_state;
extern FxVec3 s_water_ring_collider_offset;
extern BTAFile g_w_ring_bta;

extern "C" {
int angle_delta(int a, int b);
}

extern ModelFileRef g_w_ring_model_file;

daWater_Ring_c::~daWater_Ring_c()
{ }

void daWater_Ring_c::check_player_pass()
{
    FxVec3 other_pos;
    FxVec3 offset;
    dActor_c* other;
    int isPlayer;
    u32 id;

    m_texture_transformer.speed = FX32_ONE;
    offset = s_water_ring_collider_offset;
    md_cc_ac_pos_c.set_pos_relative_to_actor(offset);
    id = md_cc_ac_pos_c.other_owner;
    if (id == 0)
        return;
    other = dActor_c::find_with_id(id);
    if (other == 0)
        return;
    isPlayer = (other->actor_id_value == ACTOR_PLAYER);
    if (isPlayer == 0)
        return;

    {
        const FxVec3& pos = other->m_pos;
        other_pos.x = pos.x;
        other_pos.y = pos.y;
        other_pos.z = pos.z;
    }
    if (angle_delta(m_angle.x, vec3_vert_angle(&m_pos, &other_pos)) >= DEG(67.5))
        return;
    if ((m_ring_type == 1 && ((m_prev_player_angle >> 16) & 1) != ((horz_angle_to_c_player() >> 16) & 1))
        || m_ring_type != 1) {
        if (m_ring_type == 1)
            static_cast<daPly_c*>(other)->heal(WATER_RING_HEAL_AMOUNT);
        m_texture_transformer.speed = FX32_CONST(4);
        set_state(&s_passed_state);
    } else {
        m_prev_player_angle = horz_angle_to_c_player();
    }
}

int daWater_Ring_c::state_passed()
{
    m_opacity -= WATER_RING_PASSED_FADE_STEP;
    if (m_opacity < WATER_RING_ALPHA_MIN)
        m_opacity = WATER_RING_ALPHA_MIN;
    approach_linear(m_scale.x, FX32_CONST(3), WATER_RING_PASSED_GROW_STEP);
    m_scale.z = m_scale.x;
    m_scale.y = m_scale.z;
    if (m_state_timer == 0 || m_scale.x >= WATER_RING_PASSED_MAX_SCALE)
        mark_for_destruction();
    return 1;
}

int daWater_Ring_c::init_state_passed()
{
    m_opacity = WATER_RING_ALPHA_FULL;
    m_state_timer = WATER_RING_PASSED_FRAMES;
    int type = m_ring_type;
    if (type == WATER_RING_TYPE_MANTA || type == WATER_RING_TYPE_HAKIDASI) {
        dActor_c* spawner = m_spawner;
        if (spawner != 0) {
            if (type == WATER_RING_TYPE_MANTA) {
                static_cast<daManta_c*>(spawner)->m_hit_ring = this;
            } else {
                static_cast<daWater_Hakidasi_c*>(spawner)->m_passed_ring = this;
            }
        }
    }
    return 1;
}

int daWater_Ring_c::state_active()
{
    int spd;
    check_player_pass();
    if (m_state_timer < WATER_RING_FADE_START_FRAMES) {
        if (m_opacity >= WATER_RING_ALPHA_MIN)
            m_opacity--;
    }
    spd = (m_ring_type == WATER_RING_TYPE_MANTA) ? WATER_RING_BASE_SCALE_STEP_MANTA
                                                 : WATER_RING_BASE_SCALE_STEP;
    m_wobble_phase += WATER_RING_WOBBLE_PHASE_STEP;
    {
        s16 phase = m_wobble_phase;
        int wobble = FX_MUL(FX_SinIdx((u16)phase >> 4), WATER_RING_WOBBLE_AMPLITUDE);
        int target = wobble + m_scale_base;
        approach_linear(m_scale_base, FX32_CONST(2), spd);
        approach_linear(m_scale.x, target, spd);
    }
    m_spin_phase += WATER_RING_SPIN_PHASE_STEP;
    {
        s16 phase = m_spin_phase;
        m_prev_angle.x += FX_MUL(FX_SinIdx((u16)phase >> 4), WATER_RING_SPIN_AMPLITUDE);
    }
    m_scale.z = m_scale.x;
    m_scale.y = m_scale.z;
    if (m_state_timer == 0 || m_opacity <= 1)
        mark_for_destruction();
    return 1;
}

s32 daWater_Ring_c::init_state_active()
{
    m_state_timer = WATER_RING_ACTIVE_FRAMES;
    m_prev_player_angle = horz_angle_to_c_player();
    return 1;
}

int daWater_Ring_c::set_state(const MachineState* state)
{
    m_state = state;
    if (m_state->m_init_slot == 0)
        return 1;
    return (this->*m_state->m_init_slot)();
}

void daWater_Ring_c::update_model()
{
    FxVec3 v;
    vec3_asr(&v, &m_pos, 3);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    m_model.apply_opacity(m_opacity, 1);
    m_model.mat4x3 = g_scratch_mtx;
}

int daWater_Ring_c::cleanup_resources()
{
    g_w_ring_model_file.release();
    return 1;
}

void daWater_Ring_c::on_pending_destroy()
{ }

int daWater_Ring_c::render()
{
    m_texture_transformer.refresh_frame(m_model.data);
    m_model.render(&m_scale);
    return 1;
}

int daWater_Ring_c::behavior()
{
    dec_if_above0_short(&m_state_timer);
    if (m_state->execute)
        (this->*m_state->execute)();
    update_pos(&md_cc_ac_pos_c);
    m_angle.x = m_prev_angle.x;
    m_angle.y = m_prev_angle.y;
    m_angle.z = m_prev_angle.z;
    update_model();
    md_cc_ac_pos_c.clear();
    md_cc_ac_pos_c.refresh_frame();
    m_texture_transformer.advance();
    return 1;
}

int daWater_Ring_c::init_resources()
{
    BMDFile* f = dExtSimpleModel_c::load_file(g_w_ring_model_file);
    if (m_model.set_file(f, 1, -1) == 0)
        return 0;

    m_ring_type = param1 & WATER_RING_TYPE_PARAM_MASK;
    if (m_ring_type > WATER_RING_TYPE_HAKIDASI || m_ring_type == WATER_RING_TYPE_PARAM_MASK) {
        m_ring_type = 0;
    }

    dExtAnmTexSRT_c::prepare(*(BMDFile*)g_w_ring_model_file.file_ptr, g_w_ring_bta);
    m_texture_transformer.set_file(g_w_ring_bta, ANIM_LOOP, FX32_ONE, 0);

    m_texture_transformer.speed = FX32_ONE;
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;

    FxVec3 v = s_water_ring_collider_offset;
    md_cc_ac_pos_c.init(
            this,
            v,
            FX32_CONST(136),
            FX32_CONST(232),
            DCC_CHAR_MOVEMENT | DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT,
            0
    );

    m_opacity = WATER_RING_ALPHA_FULL;
    set_state(&s_active_state);
    return 1;
}

daWater_Ring_c* da_water_ring_c_class_init()
{
    return new daWater_Ring_c();
}

daWater_Ring_c::MachineState s_active_state = {
    &daWater_Ring_c::init_state_active,
    &daWater_Ring_c::state_active,
};
daWater_Ring_c::MachineState s_passed_state = {
    &daWater_Ring_c::init_state_passed,
    &daWater_Ring_c::state_passed,
};
