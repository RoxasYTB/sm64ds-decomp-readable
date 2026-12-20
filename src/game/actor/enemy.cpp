#include "game/actor/enemy.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/collision/surface_hit_decls.h"
#include "engine/collision/terrain_query_ray.h"
#include "game/player/player_actor.h"
#include "engine/collision/surface_attributes.h"
#include "engine/collision/terrain_query_actor.h"
#include "audio/sound_player.h"
#include "msl/msl_core.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"
#include "game/actor/enemy_defeat_ids.h"

#define ENEMY_COIN_SPEED_MIN_PERCENT   100
#define ENEMY_COIN_SPEED_RANGE_PERCENT 50
#define ENEMY_STOMP_SQUASH_FRAMES      5
#define ENEMY_STOMP_MIN_SCALE_Y        0x4cc
#define ENEMY_YOSHI_THROW_SPEED        FX32_CONST(20)
#define ENEMY_YOSHI_THROW_BONUS        FX32_CONST(10)
#define ENEMY_YOSHI_THROW_SCALE        0x14cc
#define ENEMY_PERCENT                  100
#define ENEMY_DCC_YOSHI_EATEN          0x20000

#define ENEMY_ACTOR_ID_PLAYER   0xbf
#define ENEMY_ACTOR_ID_COIN     0x120
#define ENEMY_ACTOR_ID_RED_COIN 0x121
#define ENEMY_STOMP_DEATH_FRAMES          15
#define ENEMY_SHORT_KNOCKBACK_DEATH_FRAMES 8
#define ENEMY_INVINCIBLE_DEATH_FRAMES     30
#define ENEMY_SPIT_OUT_FRAMES             5
#define ENEMY_NUM_COIN_TYPES              4
#define ENEMY_CLSN_CONTINUOUS_NO_LAVA 1
#define ENEMY_CLSN_DISCRETE_NO_LAVA   2
#define ENEMY_CLSN_DISCRETE_NO_LAVA_2 3
#define ENEMY_KILL_SPAWN_COIN  0x1
#define ENEMY_KILL_TRACK_DEATH 0x2

dEnemyBase_c::dEnemyBase_c()
{ }

dEnemyBase_c::~dEnemyBase_c()
{ }

void dEnemyBase_c::update_wm_clsn(dBgCh_Actr& clsn, unsigned int sel)
{
    switch (sel) {
        case ENEMY_CLSN_CONTINUOUS_NO_LAVA:
            d_bg_ch_actr_update_continuous_no_lava_veneer(&clsn);
            break;
        case ENEMY_CLSN_DISCRETE_NO_LAVA:
            d_bg_ch_actr_update_discrete_no_lava_veneer(&clsn);
            break;
        case ENEMY_CLSN_DISCRETE_NO_LAVA_2:
            clsn.update_discrete_no_lava2_veneer();
            break;
        default:
            d_bg_ch_actr_update_continuous_veneer(&clsn);
            break;
    }
    if (clsn.is_on_ground()) {
        clsn.get_floor_result()->surface.copy_normal_to(m_floor_normal);
        if (clsn.get_lim_mov_flag() == 0) {
            int dz = m_floor_normal.y;
            if (dz != 0) {
                int nx = m_floor_normal.x;
                int vx = m_speed.x;
                int nz = m_floor_normal.z;
                int vz = m_speed.z;
                int a = FX_MUL(nx, vx);
                int b = FX_MUL(nz, vz);
                int num = a + b;
                int q = FX_Div(num, dz);
                m_speed.y = -(q + FX32_CONST(8));
            }
        }
    }
    if (clsn.is_on_wall()) {
        clsn.get_wall_result()->surface.copy_normal_to(m_wall_normal);
    }
}

extern const u16 s_enemy_coin_actor_ids[];

void dEnemyBase_c::spawn_coin()
{
    int i;
    FxVec3 v;
    if (m_coin_type != 0) {
        int tz = m_pos.z;
        int ty = m_pos.y + FX32_CONST(120);
        int tx = m_pos.x;
        v.x = tx;
        v.y = ty;
        v.z = tz;
        if (m_coin_type >= ENEMY_NUM_COIN_TYPES)
            m_coin_type = 1;
        for (i = 0; i < m_extra_coin_count + 1; i++) {
            dActor_c* coin
                    = dActor_c::spawn(s_enemy_coin_actor_ids[m_coin_type - 1], 0xf2, v, 0, m_area_id, -1);
            if (coin != 0) {
                u32 rnd1 = random_int_internal(&g_actor_rng.value);
                u32 rnd2 = random_int_internal(&g_actor_rng.value);
                int a = (int)(rnd1 >> 16 << 27) >> 16;
                u32 b = rnd2 >> 16;
                coin->m_prev_angle.x = 0;
                coin->m_prev_angle.y = (s16)(a * i);
                coin->m_prev_angle.z = 0;
                coin->m_horz_speed
                        = (((b % ENEMY_COIN_SPEED_RANGE_PERCENT) + ENEMY_COIN_SPEED_MIN_PERCENT) << 15)
                        / ENEMY_PERCENT;
            }
        }
    }
    poof_dust();
}

typedef void (dEnemyBase_c::*death_start_pmf)(dActor_c*, dBgCh_Actr*);
extern death_start_pmf s_enemy_death_start_funcs[];

void dEnemyBase_c::kill_by_attack(dActor_c* a, dBgCh_Actr* b)
{
    if (m_death_state == ENEMY_DEATH_NONE)
        return;
    m_flags &= ~0x10000000;
    m_death_timer = 0;
    (this->*s_enemy_death_start_funcs[m_death_state - 1])(a, b);
    m_vert_accel = -FX32_CONST(2);
    m_flags &= ~0x10000000;
}

void dEnemyBase_c::start_invincible_char_death(dActor_c*, dBgCh_Actr*)
{ }

int dEnemyBase_c::update_invincible_char_death(dBgCh_Actr&)
{
    return 0;
}

void dEnemyBase_c::start_stomp_death(dActor_c*, dBgCh_Actr*)
{
    m_horz_speed = 0;
    m_speed.y = 0;
    m_death_timer = ENEMY_STOMP_DEATH_FRAMES;
    m_flags &= ~0x1;
}

extern "C" {
extern const u16 s_player_knockback_strength[];
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ENEMY_ACTOR_ID_PLAYER;
}

void dEnemyBase_c::set_low_knockback(dActor_c* arg)
{
    m_speed.y = FX32_CONST(20);
    if (is_player_actor(arg)) {
        u16 t = s_player_knockback_strength[(u16)arg->create_param];
        m_horz_speed = (t << 0xf) / 50;
    } else {
        m_horz_speed = FX32_CONST(20);
    }
    m_flags &= ~1;
    Audio::play_bank0(NCS_SE_PT_HIT_S, m_cam_space_pos);
}

void dEnemyBase_c::start_punch_death(dActor_c* a, dBgCh_Actr*)
{
    m_prev_angle.y = a->m_angle.y;
    set_low_knockback(a);
}

void dEnemyBase_c::set_high_knockback(dActor_c* arg)
{
    if (is_player_actor(arg)) {
        u16 t = s_player_knockback_strength[(u16)arg->create_param];
        int scaled = t << 3;
        int ip = scaled << 12;
        int d1 = ip / ENEMY_PERCENT;
        int d2 = scaled / ENEMY_PERCENT;
        m_horz_speed = d1;
        m_speed.y = (d2 + 0x20) << 12;
    } else {
        m_horz_speed = FX32_CONST(10);
        m_speed.y = FX32_CONST(40);
    }
    m_flags &= ~1;
}

void dEnemyBase_c::start_kick_death(dActor_c* a, dBgCh_Actr*)
{
    m_prev_angle.y = a->m_angle.y;
    set_high_knockback(a);
    Audio::play_bank0(NCS_SE_PT_HIT_H, m_cam_space_pos);
}

void dEnemyBase_c::start_fire_death(dActor_c* a, dBgCh_Actr*)
{
    m_prev_angle.y = a->m_angle.y;
    set_high_knockback(a);
}

void dEnemyBase_c::start_dive_death(dActor_c* a, dBgCh_Actr*)
{
    s16 angle = vec3_horz_angle(&a->m_pos, &m_pos);
    m_prev_angle.y = angle;
    set_low_knockback(a);
}

void dEnemyBase_c::start_explosion_death(dActor_c* a, dBgCh_Actr*)
{
    m_prev_angle.y = vec3_horz_angle(&a->m_pos, &m_pos);
    set_high_knockback(a);
}

void dEnemyBase_c::start_short_knockback_death(dActor_c* a, dBgCh_Actr*)
{
    m_prev_angle.y = vec3_horz_angle(&a->m_pos, &m_pos);
    m_speed.y = FX32_CONST(10);

    if (is_player_actor(a))
        m_horz_speed = (s_player_knockback_strength[(unsigned short)a->create_param] << 15) / 50;
    else
        m_horz_speed = FX32_CONST(20);

    m_horz_speed /= 6;
    m_death_timer = ENEMY_SHORT_KNOCKBACK_DEATH_FRAMES;
    m_flags &= ~1;
    Audio::play_bank0(NCS_SE_PT_HIT_H, m_cam_space_pos);
}

typedef int (dEnemyBase_c::*death_pmf)(dBgCh_Actr&);
extern death_pmf s_enemy_death_funcs[];

int dEnemyBase_c::update_death(dBgCh_Actr& clsn)
{
    int ret;
    if (m_death_state == ENEMY_DEATH_NONE)
        return 0;
    dec_if_above0_short(&m_death_timer);
    ret = (this->*s_enemy_death_funcs[m_death_state - 1])(clsn);
    update_pos(0);
    update_wm_clsn(clsn, 0);
    return ret;
}

int dEnemyBase_c::update_stomp_death(dBgCh_Actr& clsn)
{
    int x = (int)&clsn;
    if (m_death_timer >= ENEMY_STOMP_SQUASH_FRAMES) {
        int v = m_scale.y - FX32_CONST(0.14);
        if (v < ENEMY_STOMP_MIN_SCALE_Y)
            v = ENEMY_STOMP_MIN_SCALE_Y;
        m_scale.y = v;
        m_scale.z = FX32_CONST(2) - m_scale.y;
        m_scale.x = m_scale.z;
    }
    return finish_stomp_death(x);
}

int dEnemyBase_c::update_knockback_death(dBgCh_Actr& clsn)
{
    if (clsn.is_on_ground() == 0)
        return 0;
    spawn_coin();
    kill_and_track_in_death_table();
    m_death_state = ENEMY_DEATH_NONE;
    return 1;
}

int dEnemyBase_c::finish_stomp_death(int x)
{
    if (m_death_timer != 0)
        return 0;
    spawn_coin();
    kill_and_track_in_death_table();
    m_death_state = ENEMY_DEATH_NONE;
    return 1;
}

int dEnemyBase_c::update_fire_death(dBgCh_Actr& clsn)
{
    FxVec3 v;
    int n = m_scale.y;
    if (n == 0) {
        int z = m_pos.z;
        int y = m_pos.y + FX32_CONST(80);
        int x = m_pos.x;
        v.x = x;
        v.y = y;
        v.z = z;
    } else {
        int z = m_pos.z;
        int y = m_pos.y + n * 0x50;
        int x = m_pos.x;
        v.x = x;
        v.y = y;
        v.z = z;
    }
    if (clsn.is_on_ground()) {
        spawn_coin();
        kill_and_track_in_death_table();
        m_death_state = ENEMY_DEATH_NONE;
        return 1;
    }
    m_death_particle_id0 = ParticleFx::EffectSystem::New(m_death_particle_id0, PTCL_DEATH_A, v.x, v.y, v.z, 0, 0);
    m_death_particle_id1
            = ParticleFx::EffectSystem::new_clean_particle(m_death_particle_id1, PTCL_DEATH_B, v.x, v.y, v.z, 0);
    return 0;
}

int dEnemyBase_c::update_short_knockback_death(dBgCh_Actr& clsn)
{
    if (m_death_timer == 0 || clsn.is_on_ground() != 0 || clsn.is_on_wall() != 0) {
        spawn_coin();
        kill_and_track_in_death_table();
        m_death_state = ENEMY_DEATH_NONE;
        return 1;
    }
    return 0;
}

int dEnemyBase_c::is_going_off_cliff(
        dBgCh_Actr& clsn, fx32 down, s16 max_slope, bool detect_water, bool allow_obj_floor, fx32 up
)
{
    FxVec3 start;
    FxVec3 end;
    m_cliff_state = 0;
    if (clsn.is_on_ground() != 0) {
        dBgCh_Lin line;
        start.x = m_pos.x;
        start.y = m_pos.y;
        start.z = m_pos.z;
        start.y += up;
        end.x = m_pos.x;
        end.y = m_pos.y;
        end.z = m_pos.z;
        end.y -= down;
        line.set_obj_and_line(start, end, this);
        if (detect_water)
            line.start_detecting_water();
        if (line.detect_clsn()) {
            if (line.clsn_dist - up >= down)
                m_cliff_state = 1;
            if (!allow_obj_floor) {
                dBgPi result;
                line.copy_to(result);
                if (result.get_clsn_id() != -1) {
                    m_cliff_state = 1;
                    return 1;
                }
            }
            FxVec3 normal;
            line.surface.copy_normal_to(normal);
            if (normal.y < FX_CosIdx((u16)max_slope >> 4))
                m_cliff_state = 2;
        } else {
            m_cliff_state = 1;
        }
    }
    return m_cliff_state != 0;
}

int dEnemyBase_c::angle_away_from_wall_or_cliff(dBgCh_Actr& clsn, short& out_angle)
{
    if (clsn.is_on_wall()) {
        out_angle = reflect_angle(m_wall_normal.x, m_wall_normal.z, out_angle);
    } else if (m_cliff_state) {
        out_angle = (short)(m_prev_angle.y + DEG(180));
    } else {
        return 0;
    }
    return 1;
}

enum {
    YOSHI_SWALLOWED = 0x20000,
    YOSHI_HOLDING = 0x40000,
    YOSHI_SPAT_OUT = 0x80000
};

static inline int has_flag(int flags, int bit)
{
    return (flags & bit) != 0;
}

int dEnemyBase_c::update_yoshi_eat(dBgCh_Actr& clsn)
{
    int flags;
    int v;
    int lim;

    flags = m_flags;
    if (has_flag(flags, YOSHI_HOLDING)) {
        if (m_eating_player == 0) {
            m_flags &= ~YOSHI_HOLDING;
        } else {
            FxVec3* o = &m_eating_player->m_pos;
            m_pos.x = o->x;
            m_pos.y = o->y;
            m_pos.z = o->z;
            m_pos.y += FX32_CONST(48);
        }
        m_eaten_by_yoshi = 0;
        return 2;
    }
    if (has_flag(flags, YOSHI_SWALLOWED)) {
        m_eaten_by_yoshi = 0;
        return 1;
    }
    if (has_flag(flags, YOSHI_SPAT_OUT) || m_eaten_by_yoshi != 0) {
        if (m_spit_out_timer != 0)
            m_spit_out_timer -= 1;
        if (has_flag(m_flags, YOSHI_SPAT_OUT)) {
            m_eaten_by_yoshi = 1;
            m_spit_out_timer = ENEMY_SPIT_OUT_FRAMES;
            m_flags &= ~YOSHI_SPAT_OUT;
            if (m_eating_player != 0) {
                FxVec3* o2 = &m_eating_player->m_pos;
                m_pos.x = o2->x;
                m_pos.y = o2->y;
                m_pos.z = o2->z;
                m_pos.y += FX32_CONST(50);
                {
                    u16 ang = m_eating_player->m_angle.y;
                    m_pos.x += FX_MUL(FX_SinIdx(ang >> 4), FX32_CONST(50));
                    m_pos.z += FX_MUL(FX_CosIdx(ang >> 4), FX32_CONST(50));
                }
                {
                    Vector316* p = &m_eating_player->m_angle;
                    m_prev_angle.x = p->x;
                    m_prev_angle.y = p->y;
                    m_prev_angle.z = p->z;
                }
                v = m_eating_player->m_horz_speed;
            } else {
                v = ENEMY_YOSHI_THROW_SPEED;
            }
            if (v >= ENEMY_YOSHI_THROW_SPEED)
                m_horz_speed = v + ENEMY_YOSHI_THROW_BONUS;
            else
                m_horz_speed = FX_MUL(v, FX32_CONST(0.5)) + FX32_CONST(20.0);
            m_horz_speed = FX_MUL(m_horz_speed, ENEMY_YOSHI_THROW_SCALE);
            m_speed.y = FX32_CONST(12);
            m_eating_player = 0;
        }
        lim = clsn.get_lim_mov_flag();
        clsn.set_lim_mov_flag();
        update_pos(0);
        d_bg_ch_actr_update_continuous_veneer(&clsn);
        if (clsn.is_on_ground() != 0) {
            dBgPi* fr = clsn.get_floor_result();
            fr->surface.copy_normal_to(m_floor_normal);
            if (clsn.just_hit_ground() == 0) {
                m_speed.y = 0;
                m_eaten_by_yoshi = 0;
            } else {
                fr->surface.copy_normal_to(m_floor_normal);
                m_speed.y = FX_Div((m_speed.y * -50) / 100, m_floor_normal.y);
            }
            m_speed.x += m_floor_normal.x << 3;
            m_speed.z += m_floor_normal.z << 3;
            m_horz_speed = vec3_horz_len(&m_speed);
        }
        m_angle.y = m_prev_angle.y;
        if (lim == 0)
            clsn.clear_lim_mov_flag();
        return 3;
    }
    m_eating_player = 0;
    m_flags &= ~(YOSHI_SWALLOWED | YOSHI_HOLDING | YOSHI_SPAT_OUT);
    m_eaten_by_yoshi = 0;
    return 0;
}

int dEnemyBase_c::spawn_particles_if_hit_other_obj(dCc_c& clsn)
{
    if (m_eaten_by_yoshi != 0) {
        unsigned int id = clsn.other_owner;
        if (id != 0) {
            dActor_c* other = dActor_c::find_with_id(id);
            if (other != 0) {
                unsigned short otherID = other->actor_id_value;
                int is_coin = otherID == ENEMY_ACTOR_ID_COIN;
                if (!is_coin) {
                    int is_red_coin = otherID == ENEMY_ACTOR_ID_RED_COIN;
                    if (!is_red_coin) {
                        spawn_mega_char_particles(*other, (char*)&clsn);
                        return 1;
                    }
                }
            }
        }
        clsn.flags |= ENEMY_DCC_YOSHI_EATEN;
    } else {
        clsn.flags &= ~ENEMY_DCC_YOSHI_EATEN;
    }
    return 0;
}

extern "C" { }

void dEnemyBase_c::spawn_mega_char_particles(dActor_c& other, char* p)
{
    s16 dirvec[3];
    FxVec3 v;
    FxVec3 dst, src;

    dst.x = m_pos.x;
    dst.y = m_pos.y;
    {
        FxVec3* pv = &other.m_pos;
        dst.z = m_pos.z;
        src.x = pv->x;
        src.y = pv->y;
        src.z = pv->z;
    }

    dirvec[0] = FX_SinIdx((u16)m_angle.y >> 4);
    dirvec[1] = 0;
    dirvec[2] = FX_CosIdx((u16)m_angle.y >> 4);

    if (p != 0) {
        FxVec3 delta;
        s32 w = ((dCc_c*)p)->radius;
        s32 a_x, a_y;
        s32 i_x, i_y;
        s32 s;

        vec3_sub(&delta, &src, &dst);

        v.x = delta.x;
        v.y = delta.y;
        v.z = delta.z;

        a_x = CoreLib::atan2(v.x, v.z);
        a_y = CoreLib::atan2(v.y, vec3_horz_len(&v));

        i_x = (u16)a_x >> 4;
        i_y = (u16)a_y >> 4;

        s = FX_MUL(w, FX_CosIdx(i_y));
        dst.x += FX_MUL(s, FX_SinIdx(i_x));
        dst.y += FX_MUL(w, FX_SinIdx(i_y));
        dst.z += FX_MUL(s, FX_CosIdx(i_x));

        dst.y += ((dCc_c*)p)->height >> 1;
    } else {
        FxVec3 delta;
        vec3_sub(&delta, &src, &dst);
        dst.x = delta.x;
        dst.y = delta.y;
        dst.z = delta.z;
        vec3_asr_in_place(&dst, 1);
        dst.y += FX32_CONST(70);
    }

    ParticleFx::EffectSystem::New(0, PTCL_KNOCK_AWAY_A, dst.x, dst.y, dst.z, 0, 0);
    ParticleFx::EffectSystem::New(0, PTCL_KNOCK_AWAY_B, dst.x, dst.y, dst.z, 0, 0);
    ParticleFx::EffectSystem::New(0, PTCL_ATTACK_HIT_A, dst.x, dst.y, dst.z, (const Vector316f*)(dirvec), 0);
    ParticleFx::EffectSystem::New(0, PTCL_ATTACK_HIT_B, dst.x, dst.y, dst.z, 0, 0);
}

void dEnemyBase_c::kill_by_invincible_char(const Vector316& spin, daPly_c& player, fx32)
{
    m_flags &= ~0x10000001;
    m_prev_angle.y = vec3_horz_angle(&player.m_pos, &m_pos);
    m_horz_speed = FX32_CONST(10);
    m_speed.y = FX32_CONST(40);
    m_death_timer = ENEMY_INVINCIBLE_DEATH_FRAMES;
    m_spin_rate_x = spin.x;
    m_spin_rate_y = spin.y;
    m_spin_rate_z = spin.z;
    m_death_state = ENEMY_DEATH_INVINCIBLE_CHAR;
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(50);
    Audio::play_bank0(NCS_SE_PT_HIT_S, m_cam_space_pos);
    FxVec3 pos = m_pos;
    pos.y += on_aimed_at_with_egg();
    ParticleFx::EffectSystem::new_simple(PTCL_KNOCK_AWAY_A, pos.x, pos.y, pos.z);
    ParticleFx::EffectSystem::new_simple(PTCL_KNOCK_AWAY_B, pos.x, pos.y, pos.z);
    player.inc_mega_kill_count();
}

int dEnemyBase_c::update_kill_by_invincible_char(dBgCh_Actr& clsn, dExtAnmModel_c& anim, unsigned int flags)
{
    FxVec3 v;

    if (m_death_state != ENEMY_DEATH_INVINCIBLE_CHAR)
        return 0;

    if (m_death_timer != 0)
        m_death_timer -= 1;

    if (m_death_timer == 0 || (&clsn != 0 && clsn.is_on_ground() != 0 && m_speed.y < 0)) {
        if (flags & ENEMY_KILL_SPAWN_COIN)
            spawn_coin();
        if (flags & ENEMY_KILL_TRACK_DEATH)
            kill_and_track_in_death_table();
        m_death_state = ENEMY_DEATH_NONE;
        return 2;
    }

    update_pos(0);
    if (&clsn != 0) {
        update_wm_clsn(clsn, 0);
        if (clsn.is_on_wall() != 0)
            m_prev_angle.y = reflect_angle(m_wall_normal.x, m_wall_normal.z, m_prev_angle.y);
    }

    if (&anim != 0) {
        m_angle.x += m_spin_rate_x;
        m_angle.y += m_spin_rate_y;
        m_angle.z += m_spin_rate_z;
        vec3_asr(&v, &m_pos, 3);
        matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
        matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, on_aimed_at_with_egg() >> 3, 0);
        matrix4_x3_apply_in_place_to_rotation_zxy_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
        matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, (-on_aimed_at_with_egg()) >> 3, 0);
        anim.mat4x3 = g_scratch_mtx;
    }
    return 1;
}

death_start_pmf s_enemy_death_start_funcs[8] = {
    &dEnemyBase_c::start_stomp_death,
    &dEnemyBase_c::start_punch_death,
    &dEnemyBase_c::start_kick_death,
    &dEnemyBase_c::start_fire_death,
    &dEnemyBase_c::start_dive_death,
    &dEnemyBase_c::start_explosion_death,
    &dEnemyBase_c::start_short_knockback_death,
    &dEnemyBase_c::start_invincible_char_death,
};

death_pmf s_enemy_death_funcs[8] = {
    &dEnemyBase_c::update_stomp_death,           &dEnemyBase_c::update_knockback_death,
    &dEnemyBase_c::update_knockback_death,       &dEnemyBase_c::update_fire_death,
    &dEnemyBase_c::update_knockback_death,       &dEnemyBase_c::update_knockback_death,
    &dEnemyBase_c::update_short_knockback_death, &dEnemyBase_c::update_invincible_char_death,
};

const unsigned short s_enemy_coin_actor_ids[4] = { 288, 289, 290, 0 };
const unsigned short s_player_knockback_strength[6] = { 150, 150, 400, 80, 400, 0 };
