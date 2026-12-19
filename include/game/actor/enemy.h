#ifndef DENEMYBASE_C_H
#define DENEMYBASE_C_H
#include "base_types.h"
#include "game/actor/game_actor.h"

#define YOSHI_EAT_STATE_NONE 0
#define YOSHI_EAT_STATE_SWALLOWED 1
#define YOSHI_EAT_STATE_HELD 2
#define YOSHI_EAT_STATE_SPAT_OUT 3

#define ENEMY_COIN_NONE 0
#define ENEMY_COIN_PLAIN 1
#define ENEMY_COIN_RED 2
#define ENEMY_COIN_BLUE 3

struct dCc_c;
struct dExtAnmModel_c;
struct daPly_c;
struct Vector316;
struct dBgCh_Actr;
struct dExtSimpleModel_c;
struct anchor1;
struct anchor2;
struct collision_;
struct state_flags;
struct model_;
struct OutAngle;
struct ww_;

extern "C" mHeap::Heap_t* g_game_heap;

struct dEnemyBase_c : dActor_c {
    FxVec3 m_floor_normal;
    FxVec3 m_wall_normal;
    s16 m_spin_rate_x;
    s16 m_spin_rate_y;
    s16 m_spin_rate_z;
    u8 pad_0f2[0x2];

    u32 m_dormant_flags;

    u32 m_death_particle_id0;
    u32 m_death_particle_id1;

    u16 m_state_timer;
    u16 m_death_timer;

    u16 m_spit_out_timer;

    u8 m_cliff_state;

    u8 m_eaten_by_yoshi;

    u8 m_coin_type;
    u8 pad_109[0x1];

    u8 m_extra_coin_count;
    u8 pad_10b[0x1];
    s32 m_death_state;

    dEnemyBase_c();

    virtual ~dEnemyBase_c();

    void operator delete(void* ptr)
    {
        Memory::deallocate(ptr, g_game_heap);
    }

    int angle_away_from_wall_or_cliff(dBgCh_Actr& collision_, short& OutAngle);
    int update_death(dBgCh_Actr& collision_);
    int update_yoshi_eat(dBgCh_Actr& collision_);
    void update_wm_clsn(dBgCh_Actr& collision_, unsigned int sel);

    int is_going_off_cliff(
            dBgCh_Actr& collision_, fx32 down_, s16 max_slope_, bool detect_water_, bool allow_obj_floor_, fx32 up_
    );
    void spawn_coin();
    int spawn_particles_if_hit_other_obj(dCc_c& collision_);

    void spawn_mega_char_particles(dActor_c& other_, char* p_);
    int update_kill_by_invincible_char(dBgCh_Actr& collision_, dExtAnmModel_c& anim_, unsigned int flags_);

    void kill_by_invincible_char(const Vector316& spin_, daPly_c& player_, fx32 unused_);
    int update_kill_by_wall_or_ground(dBgCh_Actr* clsn, dExtSimpleModel_c* model, int state_flags);

    void kill_by_attack(dActor_c*, dBgCh_Actr*);
    void start_stomp_death(dActor_c*, dBgCh_Actr*);
    void start_punch_death(dActor_c*, dBgCh_Actr*);
    void start_kick_death(dActor_c*, dBgCh_Actr*);
    void start_fire_death(dActor_c*, dBgCh_Actr*);
    void start_dive_death(dActor_c*, dBgCh_Actr*);
    void start_explosion_death(dActor_c*, dBgCh_Actr*);
    void start_short_knockback_death(dActor_c*, dBgCh_Actr*);
    void start_invincible_char_death(dActor_c*, dBgCh_Actr*);
    int update_stomp_death(dBgCh_Actr&);
    int update_knockback_death(dBgCh_Actr&);
    int update_fire_death(dBgCh_Actr&);
    int update_short_knockback_death(dBgCh_Actr&);
    int update_invincible_char_death(dBgCh_Actr&);

    void set_low_knockback(dActor_c*);
    void set_high_knockback(dActor_c*);
    int finish_stomp_death(int);
};

typedef char DEnemyBaseCSizeMustBe0x110[sizeof(dEnemyBase_c) == 0x110 ? 1 : -1];

#endif
