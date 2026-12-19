#ifndef DAKRB_C_H
#define DAKRB_C_H
#include "base_types.h"
#include "game/actor/capturable_enemy.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_material_anim.h"

struct daPly_c;

struct daKrb_c : dCapEnemy_c {
    dCcAc_c md_cc_ac_c;
    dBgCh_Actr m_with_mesh_clsn;
    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c m_shadow_model;
    dExtAnmMaterial_c m_material_changer;

    Vector3 m_safe_pos;

    Vector3 m_home_pos;
    Vector3 m_stuck_check_pos;
    s32 m_state;
    daPly_c *m_closest_player;
    s32 m_target_unique_id;

    s32 m_dist_to_player;

    s32 m_target_horz_speed;

    s32 m_chase_radius;

    s32 m_saved_param;
    u16 m_heading_hold_timer;
    u16 m_bounce_countdown;
    s16 m_wander_reroll_timer;

    u16 m_stuck_timer;

    u16 m_unstick_timer;

    s16 m_init_angle_y;
    s16 m_target_angle_y;
    u8  pad_45e[0x2];
    s32 m_goomba_type;
    u8  m_reward_type;
    s8  m_star_tracked;
    u8  mStarID;
    u8 m_bounce_count;
    u8  m_move_flags;
    u8  pad_469[0x3];
    u32 m_last_hit_flags;
    u8  pad_470[0x4];

    u8  m_minion_index;

    u8 m_free_roam_timer;
    u8  pad_476[0x2];

    virtual ~daKrb_c();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int Render();

    int on_yoshi_try_eat();
    void on_turn_into_egg(daPly_c &player);
    int on_aimed_at_with_egg();

    u32 get_param1() const;

    void update_chase_radius();
    void enter_tumble(dActor_c *actor);
    void check_hazard_below();
    void play_footstep_sound();
    void remove_self();
    void check_ground_surface();
    void set_home_pos(Vector3 *pos);
    void pay_out_reward();
    void track_silver_star();
    int update_death_state();
    int update_yoshi_eat_and_hit();

    void begin_jump();
    void choose_target(fx32 dist_thresh);
    void react_to_collision();
    void act_pause();
    void act_tumble();
    void act_attacked_mario();
    void update_walk();
    void update_minion_walk();
    void act_walk();
    void update_pose();
    void act_jump();

    enum GoombaType {
        GOOMBA_SMALL = 0,
        GOOMBA_NORMAL = 1,
        GOOMBA_LARGE = 2,
        GOOMBA_KING_MINION = 3
    };

    enum State {
        STATE_WALK = 0,

        STATE_ATTACKED_MARIO = 1,
        STATE_JUMP = 2,

        STATE_TUMBLE = 3,

        STATE_PAUSE = 4
    };

    enum RewardType {
        REWARD_NONE = 0,
        REWARD_SILVER_STAR = 1,
        REWARD_SILVER_STAR_IF_CURRENT = 2,
        REWARD_SPENT = 3
    };

    enum DeathState {
        DEATH_NONE = 0,
        DEATH_STOMPED = 1,
        DEATH_PUNCHED = 2,
        DEATH_KICKED = 3,
        DEATH_FIRE = 4,
        DEATH_DIVE_OR_EGG =
            5,
        DEATH_EXPLOSION = 6,
        DEATH_HIT_20000 =
            7
    };

    enum CoinKind {
        COIN_NONE = 0,
        COIN_PLAIN = 1,
        COIN_RED = 2,
        COIN_BLUE = 3
    };

    enum MoveFlags {
        MOVE_AVOIDING = 1,
        MOVE_STEP_SOUND_LATCH = 2
    };
};

typedef char DaKrbCSizeMustBe0x478[sizeof(daKrb_c) == 0x478 ? 1 : -1];

#define KURIBO_PARAM_KING_MINION_NO_COIN 0xeeee
#define KURIBO_PARAM_KING_MINION 0xeeef

#endif
