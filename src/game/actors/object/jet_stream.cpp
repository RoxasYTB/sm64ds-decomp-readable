#include "game/actors/object/jet_stream.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "game/actors/object/water_ring.h"
#include "engine/model/model_simple.h"
#include "audio/sound_player.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_types.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#pragma defer_codegen off

#define ACTOR_STAR 178
#define ACTOR_WATER_RING 244
#define WATER_HAKIDASI_RINGS_NEEDED 5
#define WATER_HAKIDASI_RINGS_DONE 0xa
#define WATER_HAKIDASI_RING_SPAWN_INTERVAL 80
#define WATER_HAKIDASI_REWARD_DELAY 30
#define WATER_HAKIDASI_STAR_NO_MARKER 0x40
#define WATER_HAKIDASI_RING_PARAM 2
#define WATER_HAKIDASI_RING_TILT 0x4000
#define WATER_HAKIDASI_STAR_ID_MASK 0xf
#define WATER_HAKIDASI_KIND_MASK 0xf
#define WATER_HAKIDASI_PUSH_DIVISOR 30

extern daWater_Hakidasi_c::MachineState s_hakidasi_state;

extern "C" {
extern int sublevel_to_level(int);
}
extern int is_star_collected(int level, int star_id);

extern ModelFileRef g_w_ring_model_file;
extern ModelFileRef g_number_model_file;
extern signed char g_current_sublevel;
extern unsigned char g_current_star_id;

daWater_Hakidasi_c::~daWater_Hakidasi_c()
{ }

int daWater_Hakidasi_c::update_blow()
{
    FxVec3 vector;
    FxVec3 delta;
    FxVec3 reward_pos;
    FxVec3 hit_pos1;
    FxVec3 hit_pos2;
    daPly_c* player;
    int dist;
    daWater_Ring_c* ring;
    int i;
    dActor_c* hit;
    int uid;
    FxVec3* player_pos;
    FxVec3* posp;

    player = closest_player();
    if (player != 0 && player->m_is_metal == 0) {
        dist = dist_to_c_player();
        if (dist < FX32_CONST(1000)) {
            dist = (FX32_CONST(1000) - dist) / WATER_HAKIDASI_PUSH_DIVISOR;
            vector.x = 0;
            vector.y = 0;
            vector.z = dist;
            delta.x = 0;
            delta.y = 0;
            delta.z = 0;
            matrix4_x3_from_rotation_y(&g_scratch_mtx, (s16)(horz_angle_to_c_player() + DEG(180)));
            matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, -DEG(90));
            MTX_MultVec43(&vector, &g_scratch_mtx, &delta);
            player_pos = &player->m_pos;
            vector.x = player_pos->x;
            vector.y = player_pos->y;
            vector.z = player_pos->z;
            vector.x += delta.x;
            vector.y += delta.y;
            vector.z += delta.z;
            player->m_pos.x = vector.x;
            player->m_pos.y = vector.y;
            player->m_pos.z = vector.z;
        }
        md_cc_ac_c.clear();
        md_cc_ac_c.dCc_c::refresh_frame();
        if (dist > FX32_CONST(2000) && m_rings_passed < WATER_HAKIDASI_RINGS_NEEDED) {
            m_rings_passed = 0;
        }
    }

    if (m_no_rings == 0) {
        m_particle
                = ParticleFx::EffectSystem::New(m_particle, PTCL_WATER_SPOUT_RINGS, m_pos.x, m_pos.y, m_pos.z, 0, 0);
        if (m_rings_passed < WATER_HAKIDASI_RINGS_NEEDED) {
            if (m_state_timer == 0) {
                Vector316 rot = m_angle;
                rot.x += WATER_HAKIDASI_RING_TILT;
                ring = static_cast<daWater_Ring_c*>(dActor_c::spawn(
                        ACTOR_WATER_RING, WATER_HAKIDASI_RING_PARAM, m_pos, &rot, m_area_id, -1
                ));
                if (ring != 0) {
                    m_spawned_i_ds[m_spawned_head] = ring->unique_id;
                    m_spawned_head++;
                    if (m_spawned_head >= SPAWNED_RING_NUM) {
                        m_spawned_head = 0;
                    }
                    ring->m_spawner = this;
                    ring->m_speed.x = 0;
                    ring->m_speed.y = FX32_CONST(5);
                    ring->m_speed.z = 0;
                }
                m_state_timer = WATER_HAKIDASI_RING_SPAWN_INTERVAL;
            }
            hit = m_passed_ring;
            if (hit != 0) {
                if (m_rings_passed == 0) {
                    uid = hit->unique_id;
                    for (i = 0; i < SPAWNED_RING_NUM; i++) {
                        u32 slot = m_spawned_i_ds[i];
                        if (slot == uid) {
                            m_matched_slot = i;
                            m_rings_passed++;
                            sound_play_bank2_2_d(NCS_SE_SYS_SECRETPOINT);
                            hit = m_passed_ring;
                            posp = &hit->m_pos;
                            hit_pos1.x = posp->x;
                            hit_pos1.y = posp->y;
                            hit_pos1.z = posp->z;
                            spawn_number(hit_pos1, m_rings_passed, 0, 0, 0);
                            m_passed_ring = 0;
                            return 1;
                        }
                    }
                } else {
                    m_matched_slot++;
                    if (m_matched_slot >= SPAWNED_RING_NUM) {
                        m_matched_slot = 0;
                    }
                    {
                        uid = m_passed_ring->unique_id;
                        i = m_matched_slot;
                        while (1) {
                            u32 slot = m_spawned_i_ds[i];
                            if (slot == uid) {
                                m_rings_passed++;
                                sound_play_bank2_2_d(NCS_SE_SYS_SECRETPOINT);
                                hit = m_passed_ring;
                                posp = &hit->m_pos;
                                hit_pos2.x = posp->x;
                                hit_pos2.y = posp->y;
                                hit_pos2.z = posp->z;
                                spawn_number(hit_pos2, m_rings_passed, 0, 0, 0);
                                m_passed_ring = 0;
                                return 1;
                            }
                            break;
                        }
                    }
                }
                m_rings_passed = 0;
                m_matched_slot = 0;
                m_passed_ring = 0;
            }
        }
    } else {
        m_particle = ParticleFx::EffectSystem::New(m_particle, PTCL_WATER_SPOUT, m_pos.x, m_pos.y, m_pos.z, 0, 0);
    }

    if (m_rings_passed == WATER_HAKIDASI_RINGS_NEEDED) {
        reward_pos.x = m_pos.x;
        reward_pos.y = m_pos.y;
        reward_pos.z = m_pos.z;
        reward_pos.y = reward_pos.y - FX32_CONST(100);
        m_reward_timer++;
        if (m_reward_timer > WATER_HAKIDASI_REWARD_DELAY) {
            dActor_c::spawn(
                    ACTOR_STAR, mStarID | WATER_HAKIDASI_STAR_NO_MARKER, reward_pos, &m_angle, m_area_id, -1
            );
            m_rings_passed = WATER_HAKIDASI_RINGS_DONE;
        }
    }
    return 1;
}

int daWater_Hakidasi_c::init_blow()
{
    int i = 0;
    m_passed_ring = 0;
    m_spawned_head = i;
    m_matched_slot = i;
    for (int v = i; i < SPAWNED_RING_NUM; i++) {
        m_spawned_i_ds[i] = v;
    }
    return 1;
}

int daWater_Hakidasi_c::set_state(MachineState* state)
{
    m_state = state;
    MachineState* s = m_state;
    if (s->m_init == 0)
        return 1;
    return (this->*(s->m_init))();
}

void daWater_Hakidasi_c::empty_hakidasi_step()
{ }

s32 daWater_Hakidasi_c::cleanup_resources()
{
    g_w_ring_model_file.release();
    g_number_model_file.release();
    return 1;
}

void daWater_Hakidasi_c::on_pending_destroy()
{ }

s32 daWater_Hakidasi_c::render()
{
    return 1;
}

s32 daWater_Hakidasi_c::behavior()
{
    dec_if_above0_short(&m_state_timer);
    MachineState* h = m_state;
    if (h->m_main != 0) {
        (this->*(h->m_main))();
    }
    m_angle.x = m_prev_angle.x;
    m_angle.y = m_prev_angle.y;
    m_angle.z = m_prev_angle.z;
    empty_hakidasi_step();
    return 1;
}

s32 daWater_Hakidasi_c::init_resources()
{
    dExtSimpleModel_c::load_file(g_w_ring_model_file);
    dExtSimpleModel_c::load_file(g_number_model_file);
    mStarID = (create_param >> 0xc) & WATER_HAKIDASI_STAR_ID_MASK;
    m_no_rings = create_param & 1;
    if ((create_param & WATER_HAKIDASI_KIND_MASK) > 1)
        m_no_rings = 0;
    if (g_current_sublevel == SUBLEVEL_KAIZOKU_IRIE
        && (g_current_star_id == 1 || is_star_collected(sublevel_to_level(SUBLEVEL_KAIZOKU_IRIE), 1) == 0)) {
        return 0;
    }
    md_cc_ac_c.init(this, FX32_CONST(200), FX32_CONST(400), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);
    set_state((MachineState*)&s_hakidasi_state);
    return 1;
}

daWater_Hakidasi_c* da_water_hakidasi_c_class_init()
{
    return new daWater_Hakidasi_c();
}

daWater_Hakidasi_c::MachineState s_hakidasi_state = {
    &daWater_Hakidasi_c::init_blow,
    &daWater_Hakidasi_c::update_blow,
};
