#include "game/game_common.h"
#include "engine/math/vector3_s16.h"
#include "game/actors/enemy/fire_piranha_plant.h"
#include "game/actors/enemy/piranha_plant.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/approach.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"

#pragma defer_codegen off

enum {
    ACTOR_STAR = 178,
    ACTOR_PLAYER = 191,
    ACTOR_PAKUN = 250,
    ACTOR_FIREPAKUN = 251,
    ACTOR_FIREPAKUN_S = 252,
    ACTOR_PAKUN2 = 253
};

enum {
    STATE_INIT = 0,
    STATE_WAIT = 1,
    STATE_SPIT = 2,
    STATE_GROW = 3,
    STATE_DEFEATED = 4
};

#define PKN_NUM_CLSN_BONES 5
#define PKN_NUM_ANIMS 6
#define PKN_POS_SHIFT 3
#define PKN_BONE_CLSN 6
#define PKN_CLSN_OFFSET 0x32
#define PKN_SPIN_FRAMES 0xa
#define PKN_FLAGS_BASE 0x10000000
#define PKN_BITE_FRAME_0 0x10
#define PKN_BITE_FRAME_1 0x20
#define PKN_BITE_FRAME_2 0x34
#define PKN_BITE_FRAME_3 0x4b
#define PKN_NO_REWARD 2
#define PKN_FIRE_AIM_FRAMES 58
#define PKN_FIRE_FRAME 0x3a
#define PKN_MOUTH_FORWARD 0x3c
#define PKN_MOUTH_HEIGHT 0x5a
#define PKN_DEATH_COINS 2
#define PKN_GROUP_SIZE 5
#define PKN_RESPAWN_FRAMES 100
#define PKN_MARKER_COLLECTED 3
#define PKN_MARKER_UNCOLLECTED 2
#define PKN_STAR_ID_MASK 0xf
#define PKN_YOSHI_EAT_RESULT 4
#define PKN_BASE_REACH 100

enum {
    MFLAG_YOSHI_MOUTH_A = 0x20000,
    MFLAG_YOSHI_MOUTH_B = 0x40000
};

enum {
    HIT_MEGA_CHARACTER = 0x10,
    HIT_DAMAGE = 0x66ff0
};

enum {
    SND_HIT_S = 0xa,
    SND_JUMPED_ON = 0xb6,
    SND_GROW_BITE = 0xc0,
    SND_SPIT_END_S = 0xe3,
    SND_EMERGE_S = 0x104,
    SND_FIREBALL_S = 0x105,
    SND_SPUN_DOWN = 0x11f,
    SND_SPIT_END = 0x120,
    SND_EMERGE = 0x121,
    SND_FIREBALL = 0x122,
    SND_MEGA_KILL = 0x1d,
    SND_HIT = 0x1e
};

void play_bank3_sound_at_position(u32 id, const FxVec3* pos);
int is_star_collected_in_cur_level(s32 flag);
void set_star_marker(int i, dActor_c* self, int v);

extern ModelFileRef g_pakkun_model_model_file;
extern SharedFileRef* const s_pkn_anim_files[];
extern ModelFileRef g_abuku_model_file;
extern AnimationFileRef g_pakkun_sleep_loop_animation_file;
extern AnimationFileRef g_pakkun_fire_animation_file;
extern AnimationFileRef g_pakkun_attack_animation_file;
extern AnimationFileRef g_pakkun_fire_ed_animation_file;
extern AnimationFileRef g_pakkun_dead_animation_file;

extern const int s_death_burst_reach[10] = { 0x78, 0x70, 0x40, 0x10, 0, -8, -0x20, -0x30, -0x40, -0x40 };
extern const int s_death_burst_heights[10] = { 0x40, 0x80, 0xc0, 0xd0, 0xd0, 0xd0, 0xd0, 0xc8, 0xc0, 0xc0 };
extern const u8 s_clsn_rotation_bones[8] = { 0, 3, 4, 5, 6, 0, 0, 0 };

daFPkn_c::~daFPkn_c()
{ }

void daFPkn_c::spawn_death_smoke()
{
    ParticleFx::EffectSystem* particle;
    if (m_anm_model.file != g_pakkun_dead_animation_file.file_ptr)
        return;

    m_particle_handle1 = ParticleFx::EffectSystem::New(
            m_particle_handle1, PTCL_PIRANHA_DEATH_SMOKE_A, m_pos.x, m_pos.y + FX32_CONST(30), m_pos.z, 0, 0
    );
    if (m_particle_handle1 != 0) {
        particle = ParticleFx::EffectSystem::from_unique_id(m_particle_handle1);
        if (particle != 0) {
            particle->callback_scale = (short)FX_MUL(m_max_scale, FX32_CONST(2.5));
        }
    }

    m_particle_handle2 = ParticleFx::EffectSystem::New(
            m_particle_handle2, PTCL_PIRANHA_DEATH_SMOKE_B, m_pos.x, m_pos.y + FX32_CONST(30), m_pos.z, 0, 0
    );
    if (m_particle_handle2 == 0)
        return;
    particle = ParticleFx::EffectSystem::from_unique_id(m_particle_handle2);
    if (particle == 0)
        return;
    particle->callback_scale = (short)FX_MUL(m_max_scale, FX32_CONST(2.5));
}

void daFPkn_c::spawn_death_burst()
{
    FxVec3 pos;
    int frame, burst_reach, product;

    if (m_anm_model.file != g_pakkun_dead_animation_file.file_ptr)
        return;
    frame = (unsigned)(m_anm_model.curr_frame << 4) >> 16;
    if (frame >= 0xa)
        return;

    pos.x = m_pos.x;
    pos.y = m_pos.y;
    pos.z = m_pos.z;
    burst_reach = s_death_burst_reach[frame];
    product = burst_reach * FX_SinIdx((u16)m_angle.y >> 4);
    pos.x = pos.x + FX_MUL(product, m_scale);
    product = burst_reach * FX_CosIdx((u16)m_angle.y >> 4);
    pos.z = pos.z + FX_MUL(product, m_scale);
    pos.y = pos.y + m_scale * s_death_burst_heights[frame];
    m_particle_handle1
            = ParticleFx::EffectSystem::New(m_particle_handle1, PTCL_PIRANHA_DEATH_BURST, pos.x, pos.y, pos.z, 0, 0);
}

void daFPkn_c::on_group_member_defeated()
{ }

void daFPkn_c::update_clsn_offset()
{
    ShortVec3 rot;
    FxVec3 pos;
    int scaled_sin_pitch, sin_yaw, cos_yaw, scaled_cos_pitch, is_firepakun;

    matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = m_pos.y >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;

    if ((u32)(m_state - STATE_SPIT) > 1)
        return;
    if (m_scale != m_max_scale)
        return;

    rot.x = 0;
    rot.y = 0;
    rot.z = 0;
    {
        ModelJoint* bones = m_anm_model.data.bones;
        int i;
        for (i = 0; i < PKN_NUM_CLSN_BONES; i++) {
            const u8* p = s_clsn_rotation_bones + i;
            rot.x += (s16)bones[*p].rot_x;
            rot.y += (s16)bones[*p].rot_y;
            rot.z += (s16)bones[*p].rot_z;
        }
    }

    m_clsn_offset.x = 0;
    m_clsn_offset.y = 0;
    m_clsn_offset.z = 0;

    vec3_asr(&pos, &m_pos, PKN_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, pos.x, pos.y, pos.z);
    MTX_Concat43(&m_anm_model.data.transforms[PKN_BONE_CLSN], &g_scratch_mtx, &g_scratch_mtx);
    m_clsn_offset.x = g_scratch_mtx.t.x;
    m_clsn_offset.y = g_scratch_mtx.t.y;
    m_clsn_offset.z = g_scratch_mtx.t.z;
    vec3_lsl_in_place(&m_clsn_offset, PKN_POS_SHIFT);
    VEC_Subtract(&m_clsn_offset, &m_pos, &m_clsn_offset);

    scaled_sin_pitch = FX_SinIdx((u16)rot.x >> 4) * PKN_CLSN_OFFSET;
    sin_yaw = FX_SinIdx((u16)rot.y >> 4);

    m_clsn_offset.x = m_clsn_offset.x + FX_MUL(scaled_sin_pitch, sin_yaw);

    is_firepakun = (actor_id_value == ACTOR_FIREPAKUN);
    if (is_firepakun != false) {
        scaled_cos_pitch = FX_CosIdx((u16)rot.x >> 4) * PKN_CLSN_OFFSET;
        m_clsn_offset.y = m_clsn_offset.y - (FX32_CONST(25.0) - scaled_cos_pitch);
    } else {
        scaled_cos_pitch = FX_CosIdx((u16)rot.x >> 4) * PKN_CLSN_OFFSET;
        m_clsn_offset.y = m_clsn_offset.y - (FX32_CONST(50.0) - scaled_cos_pitch);
    }

    cos_yaw = FX_CosIdx((u16)rot.y >> 4);
    m_clsn_offset.z = m_clsn_offset.z + FX_MUL(scaled_sin_pitch, cos_yaw);

    m_clsn_offset.x = FX_MUL(m_clsn_offset.x, m_scale);
    m_clsn_offset.y = FX_MUL(m_clsn_offset.y, m_scale);
    m_clsn_offset.z = FX_MUL(m_clsn_offset.z, m_scale);
}

void daFPkn_c::check_clsn_hits()
{
    dActor_c* hitter;
    int cmp;
    int hit_bits;
    FxVec3 pos1;
    FxVec3 pos2;
    u32 otherId;

    otherId = md_cc_ac_c.other_owner;
    if (otherId == 0)
        goto second;

    hit_bits = md_cc_ac_c.hit_flags & HIT_DAMAGE;
    if (hit_bits != 0) {
        cmp = (actor_id_value == ACTOR_FIREPAKUN);
        if (cmp != 0)
            play_bank3_sound_at_position(SND_HIT, &m_cam_space_pos);
        else
            Audio::play_bank0(SND_HIT_S, m_cam_space_pos);
    activate_path:
        cmp = (actor_id_value == ACTOR_FIREPAKUN_S);
        if (cmp != 0) {
            m_coin_type = ENEMY_COIN_PLAIN;
            spawn_coin();
            kill_and_track_in_death_table();
            Audio::play_bank0(SND_HIT_S, m_cam_space_pos);
        } else {
            m_state = STATE_WAIT;
            m_spin_count = PKN_SPIN_FRAMES;
            m_spin_speed = DEG(43.945);
            md_cc_ac_c.flags |= DCC_DISABLED;
            m_flags &= ~PKN_FLAGS_BASE;
            m_anm_model.set_anim(
                    (BCAFile*)g_pakkun_dead_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
            );
            m_suppress_death_reward = 0;
            m_particle_handle1 = 0;
        }
        if ((md_cc_ac_c.hit_flags & HIT_MEGA_CHARACTER) == 0)
            goto second;
        Audio::play_bank0(SND_HIT_S, m_cam_space_pos);
        hitter = dActor_c::find_with_id(md_cc_ac_c.other_owner);
        if (hitter == 0)
            goto second;
        ((daPly_c*)hitter)->inc_mega_kill_count();
        play_bank3_sound_at_position(SND_MEGA_KILL, &m_cam_space_pos);
        goto second;
    }

    hitter = dActor_c::find_with_id(otherId);
    if (hitter == 0)
        goto second;
    cmp = (hitter->actor_id_value == ACTOR_PLAYER);
    if (cmp == 0)
        goto second;
    if (((daPly_c*)hitter)->m_is_metal != 0) {
        Audio::play_bank0(SND_HIT_S, m_cam_space_pos);
        goto activate_path;
    }
    cmp = (actor_id_value == ACTOR_FIREPAKUN_S);
    if (cmp != 0) {
        daPly_c* player = (daPly_c*)hitter;
        if (jumped_on_by_player(md_cc_ac_c, *player) != 0) {
            Audio::play_bank0(SND_JUMPED_ON, m_cam_space_pos);
            ((daPly_c*)hitter)->bounce_off(FX32_CONST(40));
            goto activate_path;
        }
    }
    if (((daPly_c*)hitter)->m_is_vanish != 0)
        goto second;
    cmp = (actor_id_value == ACTOR_FIREPAKUN);
    if (cmp != 0)
        goto second;
    pos1.x = m_pos.x;
    pos1.y = m_pos.y;
    pos1.z = m_pos.z;
    ((daPly_c*)hitter)->hurt(pos1, 2, FX32_CONST(12), 1, 0, 1);

second:
    otherId = md_cc_ac_pos_c.other_owner;
    if (otherId == 0)
        return;
    hitter = dActor_c::find_with_id(otherId);
    if (hitter == 0)
        return;
    cmp = (hitter->actor_id_value == ACTOR_PLAYER);
    if (cmp == 0)
        return;

    hit_bits = md_cc_ac_pos_c.hit_flags & HIT_DAMAGE;
    if (hit_bits != 0) {
        if ((hit_bits & HIT_MEGA_CHARACTER) != 0) {
            ((daPly_c*)hitter)->inc_mega_kill_count();
            play_bank3_sound_at_position(SND_MEGA_KILL, &m_cam_space_pos);
        } else {
            cmp = (actor_id_value == ACTOR_FIREPAKUN);
            if (cmp != 0)
                play_bank3_sound_at_position(SND_HIT, &m_cam_space_pos);
            else
                Audio::play_bank0(SND_HIT_S, m_cam_space_pos);
        }
        m_state = STATE_WAIT;
        m_spin_count = PKN_SPIN_FRAMES;
        m_spin_speed = DEG(43.945);
        md_cc_ac_c.flags |= DCC_DISABLED;
        m_flags &= ~PKN_FLAGS_BASE;
        m_anm_model.set_anim((BCAFile*)g_pakkun_dead_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        m_suppress_death_reward = 0;
        m_particle_handle1 = 0;
        return;
    }

    if (((daPly_c*)hitter)->m_is_metal != 0)
        return;
    if (((daPly_c*)hitter)->m_is_vanish != 0)
        return;
    pos2.x = m_pos.x;
    pos2.y = m_pos.y;
    pos2.z = m_pos.z;
    ((daPly_c*)hitter)->hurt(pos2, 2, FX32_CONST(12), 1, 0, 1);
}

void daFPkn_c::state_grow()
{
    daPly_c* player;
    FxVec3 player_pos;
    short target_angle;
    daPkn_c* spawned;
    int* src;

    if (approach_linear(m_scale, m_max_scale, m_scale_rate) != 0) {
        if (m_anm_model.will_hit_frame(PKN_BITE_FRAME_0) || m_anm_model.will_hit_frame(PKN_BITE_FRAME_1)
            || m_anm_model.will_hit_frame(PKN_BITE_FRAME_2) || m_anm_model.will_hit_frame(PKN_BITE_FRAME_3)) {
            play_bank3_sound_at(SND_GROW_BITE, &m_cam_space_pos);
        }

        target_angle = m_angle.y;
        player = closest_player();
        src = &player->m_pos.x;
        player_pos.x = src[0];
        player_pos.y = src[1];
        player_pos.z = src[2];
        if (player != 0) {
            target_angle = vec3_horz_angle(&m_pos, &player_pos);
        }
        approach_linear(m_angle.y, target_angle, DEG(5.625));

        if (m_suppress_death_reward == 1) {
            spawned = (daPkn_c*)dActor_c::spawn(ACTOR_PAKUN, 0, m_pos, &m_angle, m_area_id, -1);
            if (spawned != 0) {
                m_suppress_death_reward = PKN_NO_REWARD;
                spawned->enter_lunge((short)((unsigned int)(m_anm_model.curr_frame << 4) >> 16));
                md_cc_ac_c.flags |= DCC_DISABLED;
                md_cc_ac_pos_c.flags |= DCC_DISABLED;
            }
        } else {
            mark_for_destruction();
        }
    } else {
        md_cc_ac_c.flags |= DCC_DISABLED;
    }
}

void daFPkn_c::state_spit()
{
    FxVec3 pos;
    s16 target_angle;
    int cmp;
    daPly_c* player;

    if (approach_linear(m_scale, m_max_scale, m_scale_rate) != 0) {
        if (m_anm_model.finished() != 0) {
            cmp = (actor_id_value == ACTOR_FIREPAKUN_S);
            if (cmp != 0)
                play_bank3_sound_at(SND_SPIT_END_S, &m_cam_space_pos);
            else
                play_bank3_sound_at(SND_SPIT_END, &m_cam_space_pos);
            m_state = STATE_WAIT;
            m_anm_model.set_anim((BCAFile*)g_pakkun_fire_ed_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
        } else if (m_state_timer < PKN_FIRE_AIM_FRAMES) {
            target_angle = m_angle.y;
            player = closest_player();
            if (player != 0)
                target_angle = vec3_horz_angle(&m_pos, &player->m_pos);
            approach_linear(m_angle.y, target_angle, DEG(5.625));
        }

        if (m_anm_model.will_hit_frame(PKN_FIRE_FRAME) != 0) {
            cmp = (actor_id_value == ACTOR_FIREPAKUN_S);
            if (cmp != 0)
                play_bank3_sound_at(SND_FIREBALL_S, &m_cam_space_pos);
            else
                play_bank3_sound_at(SND_FIREBALL, &m_cam_space_pos);

            pos.x = m_pos.x;
            pos.y = m_pos.y;
            pos.z = m_pos.z;
            pos.x += FX_MUL((m_max_scale * PKN_MOUTH_FORWARD), FX_SinIdx((u16)m_angle.y >> 4));
            pos.z += FX_MUL((m_max_scale * PKN_MOUTH_FORWARD), FX_CosIdx((u16)m_angle.y >> 4));
            pos.y += m_max_scale * PKN_MOUTH_HEIGHT;
            m_angle.x = DEG(22.5);

            spawn_fireball(pos, &m_angle, FX32_CONST(30.0), FX32_CONST(10.0), 3);
        }
    } else if (m_scale > (m_max_scale >> 1)) {
        md_cc_ac_c.flags &= ~DCC_DISABLED;
        m_flags |= PKN_FLAGS_BASE;
    }
}

void daFPkn_c::state_wait()
{
    FxVec3 coin_pos;
    FxVec3 coin_pos2;
    daFPkn_c* leader;
    daPly_c* player;
    int dist;
    int cmp;

    if (m_spin_count != 0) {
        m_angle.y += m_spin_speed;
        approach_linear(m_spin_speed, 0, DEG(1.1));
        spawn_death_burst();
        if (m_anm_model.finished() == 0)
            return;
        m_spin_count--;
        if (m_spin_count != 0)
            return;
        play_bank3_sound_at_position(SND_SPUN_DOWN, &m_cam_space_pos);
        m_particle_handle2 = 0;
        m_particle_handle1 = m_particle_handle2;
        return;
    }

    spawn_death_smoke();
    if (approach_linear(m_scale, 0, m_scale_rate) == 0)
        return;
    m_flags &= ~PKN_FLAGS_BASE;
    md_cc_ac_c.flags |= DCC_DISABLED;

    if (m_emerged != 0) {
        m_emerged = 0;
        cmp = 0;
        if (actor_id_value == ACTOR_FIREPAKUN)
            cmp = 1;
        if (cmp != false) {
            leader = (daFPkn_c*)dActor_c::find_with_id(m_group_leader_id);
            if (leader == 0)
                return;
            leader->m_group_alive_count--;
            if (m_suppress_death_reward != 0)
                return;
            leader->m_group_defeated_count++;
            if (m_alive != 0) {
                coin_pos.x = m_pos.x;
                coin_pos.y = m_pos.y;
                coin_pos.z = m_pos.z;
                spawn_coins(coin_pos, PKN_DEATH_COINS, FX32_CONST(10), 0);
            }
            if (leader->m_group_defeated_count == PKN_GROUP_SIZE) {
                dActor_c::spawn(ACTOR_STAR, mStarID | 0x40, m_pos, 0, m_area_id, -1);
                leader->kill_and_track_in_death_table();
                kill_and_track_in_death_table();
                return;
            }
            on_group_member_defeated();
            if (m_respawn_mode != 1) {
                kill_and_track_in_death_table();
                return;
            }
            track_in_death_table();
            m_state = STATE_DEFEATED;
            return;
        }
        cmp = actor_id_value == ACTOR_PAKUN2;
        if (cmp == false)
            return;
        if (m_suppress_death_reward != 0)
            return;
        coin_pos2.x = m_pos.x;
        coin_pos2.y = m_pos.y;
        coin_pos2.z = m_pos.z;
        spawn_coins(coin_pos2, 1, FX32_CONST(10), 0);
        kill_and_track_in_death_table();
        return;
    }

    dist = dist_to_c_player();
    cmp = actor_id_value == ACTOR_FIREPAKUN;
    if (cmp != false) {
        leader = (daFPkn_c*)dActor_c::find_with_id(m_group_leader_id);
        if (leader == 0)
            return;
    }
    if (m_state_timer <= PKN_RESPAWN_FRAMES)
        return;
    if (dist <= FX32_CONST(100))
        return;
    if (dist >= FX32_CONST(800))
        return;
    cmp = actor_id_value == ACTOR_FIREPAKUN;
    if (cmp != false) {
        if (leader->m_group_alive_count >= 2)
            return;
    }
    cmp = actor_id_value == ACTOR_FIREPAKUN_S;
    if (cmp != false)
        play_bank3_sound_at(SND_EMERGE_S, &m_cam_space_pos);
    else
        play_bank3_sound_at(SND_EMERGE, &m_cam_space_pos);
    cmp = 1;
    m_emerged = 1;
    if (actor_id_value != ACTOR_FIREPAKUN)
        cmp = 0;
    if (cmp != false)
        leader->m_group_alive_count++;
    cmp = actor_id_value == ACTOR_PAKUN2;
    if (cmp != false) {
        m_state = STATE_GROW;
        m_anm_model.set_anim((BCAFile*)g_pakkun_attack_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    } else {
        m_state = STATE_SPIT;
        m_anm_model.set_anim((BCAFile*)g_pakkun_fire_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        m_anm_model.curr_frame = 0;
    }
    cmp = actor_id_value == ACTOR_FIREPAKUN;
    if (cmp != false) {
        if (leader->m_star_marker_idx >= 0) {
            int marker;
            if (is_star_collected_in_cur_level(mStarID) != 0)
                marker = PKN_MARKER_COLLECTED;
            else
                marker = PKN_MARKER_UNCOLLECTED;
            set_star_marker(leader->m_star_marker_idx, this, marker);
            leader->m_marked_member_id = unique_id;
        }
    }
    player = closest_player();
    if (player == 0)
        return;
    m_angle.y = vec3_horz_angle(&m_pos, &player->m_pos);
}

int daFPkn_c::state_init()
{
    daFPkn_c* member;
    if (m_respawn_mode == 0) {
        m_star_marker_idx = -1;
        m_group_leader_id = unique_id;
        m_marked_member_id = unique_id;
        m_respawn_mode = 1;
        member = 0;
        for (;;) {
            member = (daFPkn_c*)find_with_actor_id(ACTOR_FIREPAKUN, member);
            if (member == 0)
                break;
            if (member != this) {
                member->m_respawn_mode = 2;
                member->m_group_leader_id = unique_id;
            }
        }
    }
    m_state = STATE_WAIT;
    return 1;
}

int daFPkn_c::cleanup_resources()
{
    g_pakkun_model_model_file.release();
    for (int i = 0; i < PKN_NUM_ANIMS; i++)
        s_pkn_anim_files[i]->release();
    g_abuku_model_file.release();
    unload_blue_coin_model();
    return 1;
}

int daFPkn_c::render()
{
    int scale = m_scale;
    int in_mouth;
    if (scale == 0 || (in_mouth = (m_flags & MFLAG_YOSHI_MOUTH_B) != 0, in_mouth != 0)) {
        return 1;
    }
    FxVec3 size;
    size.x = scale;
    size.y = scale;
    size.z = scale;
    m_anm_model.render(&size);
    return 1;
}

int daFPkn_c::behavior()
{
    make_vanish_luigi_work(md_cc_ac_c);
    int in_yoshi_mouth = (m_flags & (MFLAG_YOSHI_MOUTH_A | MFLAG_YOSHI_MOUTH_B)) != 0;
    if (in_yoshi_mouth != 0) {
        update_clsn_offset();
        return 1;
    }
    m_anm_model.advance();
    int prev_state = m_state;
    switch (prev_state) {
        case STATE_INIT:
            state_init();
            break;
        case STATE_WAIT:
            state_wait();
            break;
        case STATE_SPIT:
            state_spit();
            break;
        case STATE_GROW:
            state_grow();
            break;
        case STATE_DEFEATED:
            break;
    }
    m_state_timer++;
    if (prev_state != m_state)
        m_state_timer = 0;
    check_clsn_hits();
    update_clsn_offset();
    md_cc_ac_c.clear();
    md_cc_ac_c.radius = m_scale * m_clsn_radius_factor;
    md_cc_ac_c.height = m_scale * m_clsn_height_factor;
    md_cc_ac_c.refresh_frame();
    md_cc_ac_pos_c.clear();
    int is_firepakun_s = actor_id_value == ACTOR_FIREPAKUN_S;
    if (is_firepakun_s == 0 && (unsigned int)(m_state - STATE_SPIT) <= 1 && m_scale == m_max_scale) {
        md_cc_ac_pos_c.set_pos_relative_to_actor(m_clsn_offset);
        md_cc_ac_pos_c.refresh_frame();
    }
    return 1;
}

int daFPkn_c::init_resources()
{
    int i;
    FxVec3 clsn_pos;
    int type;
    int cmp;

    m_anm_model.set_file(dExtSimpleModel_c::load_file(g_pakkun_model_model_file), 1, -1);

    for (i = 0; i < PKN_NUM_ANIMS; i++)
        dExtFrameCtrl_c::load_file(*s_pkn_anim_files[i]);

    dExtSimpleModel_c::load_file(g_abuku_model_file);
    load_blue_coin_model();

    m_anm_model.set_anim((BCAFile*)g_pakkun_sleep_loop_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);

    md_cc_ac_c.init(this, 0, 0, DCC_DISABLED | DCC_ENEMY, HIT_DAMAGE & ~HIT_MEGA_CHARACTER);

    clsn_pos.x = 0;
    clsn_pos.y = 0;
    clsn_pos.z = 0;
    md_cc_ac_pos_c.init(
            this,
            clsn_pos,
            FX32_CONST(75),
            FX32_CONST(100),
            DCC_CHAR_MOVEMENT | DCC_ENEMY,
            HIT_DAMAGE & ~HIT_MEGA_CHARACTER
    );

    m_scale = 0;
    m_respawn_mode = 0;
    m_state = STATE_INIT;
    m_group_leader_id = 0;
    m_marked_member_id = 0;
    m_group_alive_count = 0;
    m_group_defeated_count = 0;
    m_emerged = 0;
    m_spin_count = 0;
    m_suppress_death_reward = 1;
    m_particle_handle2 = 0;
    m_particle_handle1 = m_particle_handle2;

    type = actor_id_value;
    cmp = (type == ACTOR_FIREPAKUN_S);
    if (cmp != 0) {
        m_clsn_radius_factor = 0x3c;
        m_clsn_height_factor = 0xaa;
        m_max_scale = FX32_CONST(0.5);
        m_scale_rate = 0x52;
        m_state = STATE_WAIT;
        md_cc_ac_c.vuln_flags |= DCC_YOSHI_TONGUE;
    } else {
        cmp = (type == ACTOR_PAKUN2);
        if (cmp != 0) {
            m_clsn_radius_factor = 0x28;
            m_clsn_height_factor = 0xaa;
            m_max_scale = FX32_CONST(1.0);
            m_scale_rate = 0xa4;
            m_state = STATE_WAIT;
        } else {
            m_clsn_radius_factor = 0x28;
            m_clsn_height_factor = 0x96;
            m_max_scale = FX32_CONST(2.0);
            m_scale_rate = 0x147;
            md_cc_ac_pos_c.radius = FX32_CONST(100);
            md_cc_ac_pos_c.height = FX32_CONST(100);
            if (get_bit_in_death_table() != 0)
                m_alive = 0;
            else
                m_alive = 1;
        }
    }

    mStarID = (unsigned char)(create_param & PKN_STAR_ID_MASK);
    return 1;
}

s32 daFPkn_c::on_aimed_at_with_egg()
{
    if (md_cc_ac_c.flags & DCC_DISABLED)
        return m_scale * PKN_BASE_REACH;
    int reach = m_scale * m_clsn_height_factor >> 1;
    int floor = m_scale * PKN_BASE_REACH;
    if (reach <= floor)
        reach = floor;
    return reach;
}

void daFPkn_c::on_turn_into_egg(daPly_c& player)
{
    give_player_coins(player, 1, 0);
    kill_and_track_in_death_table();
}

s32 daFPkn_c::on_yoshi_try_eat()
{
    int r;
    if (actor_id_value == ACTOR_FIREPAKUN_S)
        r = 1;
    else
        r = 0;
    if (r != 0)
        r = PKN_YOSHI_EAT_RESULT;
    else
        r = 0;
    return r;
}

daFPkn_c* da_f_pkn_c_class_init_pakun2()
{
    return new daFPkn_c();
}

daFPkn_c* da_f_pkn_c_class_init_firepakun_s()
{
    return new daFPkn_c();
}

daFPkn_c* da_f_pkn_c_class_init_firepakun()
{
    return new daFPkn_c();
}
