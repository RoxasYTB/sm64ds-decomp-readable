enum DaKiraiCAssetId {
    ASSET_KOOPA_BOMB_BMD = 0x0382
};

#include "game/actors/enemy/spike_bomb.h"
#include "game/actor/spawn_params.h"
#include "game/game_common.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_types.h"
#include "audio/sound_ids.h"

#define KIRAI_HURT_DAMAGE 2

#define KIRAI_NUM_OTHER_BOMB_IDS 8

#define KIRAI_STATE_EXPLODING_TIMER_FRAMES_LIMIT 28
#define KIRAI_STATE_SWELLING_TIMER_FRAMES_LIMIT 28

#define KIRAI_OPACITY_FULL 0xff
#define KIRAI_ACTOR_ID 0x11c
#define KIRAI_HOME_HORZ_MARGIN FX32_CONST(300)
#define KIRAI_SCALE_GROWTH_NUM 9
#define KIRAI_SCALE_GROWTH_DEN 14
#define KIRAI_FADE_STEP 10
#define KIRAI_MIN_VISIBLE_OPACITY 8

#define STATE_ARMED 0
#define STATE_SWELLING 1
#define STATE_SPENT 3

#define MFLAG_OFF_SCREEN 0x8

#define ACTOR_PLAYER 191

#pragma defer_codegen off

typedef void (daKirai_c::*kirai_state)();

void clear_spike_bomb(int idx);
extern "C" int add_spike_bomb(dActor_c* p);
void play_bank3_sound_at_position(unsigned int a, const FxVec3* b);

extern ModelFileRef g_koopa_bomb_model_file;
extern kirai_state s_kirai_states[4];

static inline int is_off_screen(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_OFF_SCREEN) != 0;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

daKirai_c::~daKirai_c()
{ }

void daKirai_c::disarm()
{
    int i;
    int j;
    unsigned int id;
    dActor_c* a;

    clear_spike_bomb(m_slot_index);
    md_cc_ac_pos_c.flags |= DCC_DISABLED;
    m_state_index = STATE_SPENT;
    a = 0;
    for (i = 0; i < KIRAI_NUM_OTHER_BOMB_IDS; i++)
        m_other_bomb_i_ds[i] = 0;
    j = 0;
    id = KIRAI_ACTOR_ID;
    while (1) {
        a = dActor_c::find_with_actor_id(id, a);
        if (a == 0)
            break;
        if (a != this) {
            m_other_bomb_i_ds[j] = a->unique_id;
            j++;
            if (j == KIRAI_NUM_OTHER_BOMB_IDS)
                break;
        }
    }
}

int daKirai_c::is_in_trigger_range(FxVec3* pos)
{
    int horz, home_horz;
    if (m_state_index != STATE_ARMED)
        return 0;
    horz = vec3_horz_len(pos);
    home_horz = m_home_horz_dist;
    if (horz >= home_horz - KIRAI_HOME_HORZ_MARGIN && horz <= home_horz + KIRAI_HOME_HORZ_MARGIN) {
        if (vec3_dist(&m_home_pos, pos) < m_home_y_offset)
            return 1;
    }
    return 0;
}

void daKirai_c::explode()
{
    FxVec3 v;
    m_state_index = STATE_SWELLING;
    ParticleFx::EffectSystem::new_simple(PTCL_SPIKE_BOMB_EXPLODE_A, m_pos.x, m_pos.y, m_pos.z);
    ParticleFx::EffectSystem::new_simple(PTCL_SPIKE_BOMB_EXPLODE_B, m_pos.x, m_pos.y, m_pos.z);
    ParticleFx::EffectSystem::new_simple(PTCL_SPIKE_BOMB_EXPLODE_C, m_pos.x, m_pos.y, m_pos.z);
    ParticleFx::EffectSystem::new_simple(PTCL_SPIKE_BOMB_EXPLODE_D, m_pos.x, m_pos.y, m_pos.z);
    ParticleFx::EffectSystem::new_simple(PTCL_SPIKE_BOMB_EXPLODE_E, m_pos.x, m_pos.y, m_pos.z);
    play_bank3_sound_at_position(NCS_SE_SCT_KUPPABOMB, &m_cam_space_pos);
    v.x = m_pos.x;
    v.y = m_pos.y;
    v.z = m_pos.z;
    earthquake(v, FX32_CONST(2000));
    m_timer = 0;
    disarm();
}

void daKirai_c::update_model_transform()
{
    matrix4_x3_from_translation(&m_model.mat4x3, m_pos.x >> 3, m_pos.y >> 3, m_pos.z >> 3);
    m_model.apply_opacity((u8)(m_opacity >> 3), 1);
}

void daKirai_c::rearm()
{
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    m_opacity = KIRAI_OPACITY_FULL;
    m_state_index = STATE_ARMED;
    md_cc_ac_pos_c.flags &= ~DCC_DISABLED;
    m_timer = 0;
    m_slot_index = add_spike_bomb(this);
}

void daKirai_c::state_spent()
{
    FxVec3 v;
    daPly_c* player;
    daKirai_c* best_actor;
    daKirai_c* actor;
    int best;
    int i;

    player = closest_player();
    if (!is_off_screen(this))
        return;
    if (player == 0)
        return;

    {
        FxVec3* pp = &player->m_pos;
        v.x = pp->x;
        v.y = pp->y;
        v.z = pp->z;
    }
    best = vec3_dist(&m_pos, &v);
    best_actor = this;

    for (i = 0; i < KIRAI_NUM_OTHER_BOMB_IDS; i++) {
        int id = m_other_bomb_i_ds[i];
        if (id == 0)
            continue;
        actor = (daKirai_c*)dActor_c::find_with_id(id);
        if (actor != 0) {
            if (actor->m_state_index != STATE_SPENT)
                return;
            if (!is_off_screen(actor))
                continue;
            {
                int d = vec3_dist(&v, &actor->m_pos);
                if (d < best) {
                    best = d;
                    best_actor = actor;
                }
            }
        } else {
            m_other_bomb_i_ds[i] = 0;
        }
    }
    best_actor->rearm();
}

void daKirai_c::state_exploding()
{
    int scale = (m_timer * KIRAI_SCALE_GROWTH_NUM << 12) / KIRAI_SCALE_GROWTH_DEN + FX32_ONE;
    m_scale.x = scale;
    m_scale.y = scale;
    m_scale.z = scale;
    m_opacity -= KIRAI_FADE_STEP;
    if (m_opacity < KIRAI_FADE_STEP)
        m_opacity = 0;
    m_pos.y += m_speed.y;
    if (m_timer == KIRAI_STATE_EXPLODING_TIMER_FRAMES_LIMIT)
        disarm();
    m_timer++;
}

void daKirai_c::state_swelling()
{
    int scale;
    md_cc_ac_pos_c.flags |= DCC_DISABLED;
    scale = (m_timer * KIRAI_SCALE_GROWTH_NUM << 12) / KIRAI_SCALE_GROWTH_DEN + FX32_ONE;
    m_scale.x = scale;
    m_scale.y = scale;
    m_scale.z = scale;
    if (m_timer == KIRAI_STATE_SWELLING_TIMER_FRAMES_LIMIT)
        disarm();
    m_timer++;
}

void daKirai_c::state_armed()
{
    dActor_c* a;
    FxVec3 quake_pos, hurt_pos;
    unsigned int id;
    id = md_cc_ac_pos_c.other_owner;
    if (id == 0)
        return;
    a = dActor_c::find_with_id(id);
    if (a == 0)
        return;
    if (!is_player_actor(a))
        return;
    ParticleFx::EffectSystem::new_simple(PTCL_SPIKE_BOMB_EXPLODE_A, m_pos.x, m_pos.y, m_pos.z);
    ParticleFx::EffectSystem::new_simple(PTCL_SPIKE_BOMB_EXPLODE_B, m_pos.x, m_pos.y, m_pos.z);
    ParticleFx::EffectSystem::new_simple(PTCL_SPIKE_BOMB_EXPLODE_C, m_pos.x, m_pos.y, m_pos.z);
    ParticleFx::EffectSystem::new_simple(PTCL_SPIKE_BOMB_EXPLODE_D, m_pos.x, m_pos.y, m_pos.z);
    ParticleFx::EffectSystem::new_simple(PTCL_SPIKE_BOMB_EXPLODE_E, m_pos.x, m_pos.y, m_pos.z);
    play_bank3_sound_at_position(NCS_SE_SCT_KUPPABOMB, &m_cam_space_pos);
    quake_pos.x = m_pos.x;
    quake_pos.y = m_pos.y;
    quake_pos.z = m_pos.z;
    earthquake(quake_pos, FX32_CONST(2000));
    hurt_pos.x = m_pos.x;
    hurt_pos.y = m_pos.y;
    hurt_pos.z = m_pos.z;
    ((daPly_c*)a)->hurt(hurt_pos, KIRAI_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
    disarm();
}

int daKirai_c::cleanup_resources()
{
    g_koopa_bomb_model_file.release();
    return 1;
}

int daKirai_c::render()
{
    if (m_state_index != STATE_ARMED)
        return 1;
    if (m_opacity < KIRAI_MIN_VISIBLE_OPACITY)
        return 1;
    m_model.render(0);
    return 1;
}

int daKirai_c::behavior()
{
    (this->*s_kirai_states[m_state_index])();
    update_model_transform();
    md_cc_ac_pos_c.clear();
    FxVec3 v;
    v.x = 0;
    v.y = -FX32_CONST(150);
    v.z = 0;
    md_cc_ac_pos_c.set_pos_relative_to_actor(v);
    md_cc_ac_pos_c.refresh_frame();
    return 1;
}

int daKirai_c::init_resources()
{
    FxVec3 v;
    FxVec3 z;

    m_model.set_file(dExtSimpleModel_c::load_file(g_koopa_bomb_model_file), 1, -1);
    v.x = 0;
    v.y = -FX32_CONST(150);
    v.z = 0;
    md_cc_ac_pos_c.init(
            this, v, FX32_CONST(150), FX32_CONST(300), DCC_CHAR_PROJECTILE | DCC_EXPLOSION | DCC_ENEMY, 0
    );
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    m_opacity = KIRAI_OPACITY_FULL;
    z.x = 0;
    z.y = 0;
    z.z = 0;
    vec3_horz_angle(&z, &m_pos);
    m_home_y_offset = FX32_CONST(750);
    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_home_pos.y += m_home_y_offset >> 3;
    m_home_horz_dist = vec3_horz_len(&m_pos);
    m_state_index = STATE_ARMED;
    m_slot_index = add_spike_bomb(this);
    return 1;
}

ModelFileRef g_koopa_bomb_model_file(ASSET_KOOPA_BOMB_BMD);

kirai_state s_kirai_states[4] = {
    &daKirai_c::state_armed,
    &daKirai_c::state_swelling,
    &daKirai_c::state_exploding,
    &daKirai_c::state_spent,
};

daKirai_c* da_kirai_c_class_init(void)
{
    return new daKirai_c;
}

extern "C" SpawnInfo<daKirai_c> g_profile_kirai
        = { da_kirai_c_class_init, 0x011c, 0x0093, 0x00000002, 0, 400 * FX32_ONE, 24000 * FX32_ONE, 0 };
