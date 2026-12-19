#ifndef DACTOR_C_H
#define DACTOR_C_H

#include "base_types.h"

#ifndef VECTOR3_16_DEFINED
#define VECTOR3_16_DEFINED
struct Vector316 {
    s16 x, y, z;
};
#endif

#ifdef __cplusplus
#include "game/framework/process_base.h"
#include "game/framework/process_tree_node.h"
#endif

#ifdef __cplusplus

struct daPly_c;
struct Vector3;
struct dCc_c;

union Matrix4x3;
struct dExtShadowModel_c;

extern "C" mHeap::Heap_t *GAME_HEAP_PTR;

struct dActor_c : dBase_c {
    FLiNdBaC m_actor_list_node;
    Vector3 m_pos;
    Vector3 m_prev_pos;
    Vector3 m_cam_space_pos;
    Vector3 m_scale;
    Vector316 m_angle;
    Vector316 m_prev_angle;
    s32 m_horz_speed;
    s32 m_vert_accel;
    s32 m_terminal_velocity;

    Vector3 m_speed;

    u32 m_flags;

    s32 m_clip_offset_y;
    s32 m_clip_radius;
    s32 m_clip_distance;
    s32 m_far_distance;
    u8  m_clip_result;

    union Matrix4x3 *m_carry_matrix;
    s8  m_area_id;
    u8  pad_0cd[0x1];
    s16 m_death_table_id;

    daPly_c *m_eating_player;

    virtual ~dActor_c();

    dActor_c();

    virtual bool before_init_resources();
    virtual void after_init_resources(u32 vf_success);
    virtual int  before_cleanup_resources();
    virtual void after_cleanup_resources(u32 vf_success);
    virtual int  before_behavior();
    virtual void after_behavior(u32 vf_success);
    virtual int  before_render();
    virtual void after_render(u32 vf_success);

    virtual int  on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c &player);
    virtual int  virtual50();

    virtual void on_ground_pounded(dActor_c &pounder);
    virtual void on_attacked1(dActor_c &attacker);
    virtual void on_attacked2(dActor_c &attacker);
    virtual void on_kicked(dActor_c &kicker);
    virtual void on_pushed(dActor_c &pusher);
    virtual void on_hit_by_cannon_blasted_char(dActor_c &attacker);
    virtual void on_hit_by_mega_char(daPly_c &player);
    virtual void on_hit_from_underneath(dActor_c &attacker);
    virtual int  on_aimed_at_with_egg();

    virtual Vector3 on_aimed_at_with_egg_return_vec();

    daPly_c *closest_player();
    daPly_c *closest_non_vanish_player();
    daPly_c *farthest_player();
    s32     dist_to_c_player();

    s16  horz_angle_to_c_player();
    s16  horz_angle_to_f_player();
    s16  horz_angle_to_c_player_or_ang();

    void set_ranges(fx32, fx32, fx32, fx32);
    int is_too_far_away_from_player(fx32);
    void earthquake(const Vector3 &, fx32);

    bool is_player_in_range(s32 max_dist);
    bool is_player_in_range(const Vector3 &pos, s32 max_dist);

    static dActor_c *find_with_actor_id(u32 actorID, dActor_c *after);
    static dActor_c *Next(const dActor_c *after);

    void update_pos_with_horz_speed_and_ang();
    int bumped_underneath_by_player(daPly_c &player);
    int  get_subtraction(short a, short b);
    s16 get_pitch_along_heading(Vector3 *, s16);

    Matrix4x3 *update_carry(daPly_c &player, const Vector3 &vec);

    dActor_c *find_egg(dCc_c &clsn);
    dActor_c *find_explosion_actor(dCc_c &clsn);
    void make_vanish_luigi_work(dCc_c &clsn);
    int jumped_on_by_player(dCc_c &clsn, daPly_c &player);
    void play_landing_sound(u32);
    void update_pos(dCc_c *clsn);
    void update_pos_with_only_speed(dCc_c *clsn);

    void make_vanish_luigi_work_by_ptr(dCc_c *clsn);

    daPly_c *get_grabbing_player(dCc_c *clsn);
    void clamp_pos_to_world_bounds();

    void poof_dust();
    void poof_dust_at(const Vector3 &pos);
    void small_poof_dust();
    void disappear_poof_dust_at(const Vector3 &pos);
    void triple_poof_dust();
    void triple_poof_dust_at(const Vector3 &pos);
    void landing_dust(bool do_raycast);
    void huge_landing_dust(bool do_raycast);
    void huge_landing_dust_at(Vector3 &pos, bool do_raycast);
    void landing_dust_at(Vector3 &pos, bool do_raycast);
    void *spawn_boss_landing_dust(Vector3 *, int);
    void spawn_boss_landing_dust_here(int);

    int spawn_ground_puff_here(int);

    int spawn_ground_puff(Vector3 *, int);

    int  get_bit_in_death_table();
    void kill_and_track_in_death_table();
    void track_in_death_table();
    void untrack_in_death_table();

    dActor_c *spawn_sound_obj(u32 sound_obj_param);

    void unload_blue_coin_model();
    void load_blue_coin_model();
    s32  get_water_height_wdw();
    bool detect_raycast_clsn(Vector3 &start, Vector3 &end, bool store_hit_pos);

    static dActor_c *find_with_id(u32 id);

    s32    track_star(u32 star_idx, u32 marker_type);
    void   untrack_star(s8 &star_id);
    dActor_c *untrack_and_spawn_star(s8 &track_star_id, u32 star_id,
                               const Vector3 &spawn_pos, u8 how_to_spawn_star);

    dActor_c *spawn_number(const Vector3 &pos, u32 value, bool pack_low_nibble,
                       u16 delay, dActor_c *owner);
    void give_player_coins(daPly_c &player, u8 count, u32 coin_kind);
    dActor_c *closest_with_actor_id(u32 actorID);

    static dActor_c *spawn(u32 actorID, u32 spawn_param, const Vector3 &pos,
                        const Vector316 *rot, s8 areaID, s16 death_table_id);

    dActor_c *spawn_fireball(const Vector3 &pos, const Vector316 *rot, fx32 horz_speed,
                            fx32 target_speed, u32 param1);
    bool is_player_in_range(fx32 posX, fx32 posY, fx32 pos_z, s32 max_dist);
    void drop_shadow_scale_xyz(dExtShadowModel_c &, Matrix4x3 &matrix, fx32 scale_x, fx32 scale_y,
                            fx32 scale_z, u8 opacity);
    s16 reflect_angle(fx32 normal_x, fx32 normal_z, s16 ang_to_reflect);
    void spawn_coins(const Vector3 &pos, s32 count, fx32 spread, s16 angle);
    void drop_shadow_rad_height(dExtShadowModel_c &, Matrix4x3 &matrix, fx32 radius, fx32 depth,
                             u8 opacity);

    void operator delete(void *ptr) {
        Memory::deallocate(ptr, GAME_HEAP_PTR);
    }
};

#else

struct dActor_c {
    void **vtable;
    u32 unique_id;
    u32 param1;
    u16 actorID;
    u8  alive_state;
    u8  should_be_killed;
    u8  pad_010[0x4];
    u8  scene_node[0x14];
    u8  behav_node[0x10];
    u8  render_node[0x10];
    void *lifecycle_state;
    void *heap;
    void *m_list_prev;
    void *m_list_next;
    struct dActor_c *m_list_owner;
    Vector3 m_pos;
    Vector3 m_prev_pos;
    Vector3 m_cam_space_pos;
    Vector3 m_scale;
    struct Vector316 m_angle;
    struct Vector316 m_prev_angle;
    s32 m_horz_speed;
    s32 m_vert_accel;
    s32 m_terminal_velocity;

    Vector3 m_speed;
    u32 m_flags;
    s32 m_clip_offset_y;
    s32 m_clip_radius;
    s32 m_clip_distance;
    s32 m_far_distance;
    u8  m_clip_result;

    union Matrix4x3 *m_carry_matrix;
    s8  m_area_id;
    u8  pad_0cd[0x1];
    s16 m_death_table_id;
    struct daPly_c *m_eating_player;
};

#endif

typedef char DActorCSizeMustBe0xd4[sizeof(struct dActor_c) == 0xd4 ? 1 : -1];

#define ACTOR_UPDATE_MASK_STAGE_ENDING 0x40000000

#define ACTOR_UPDATE_MASK_TALK          0x00800000
#define ACTOR_UPDATE_MASK_KUPPA_SCRIPT  0x20000000
#define ACTOR_UPDATE_MASK_MESSAGE       0x80000000u

#define ACTOR_UPDATE_MASK_STAR_CUTSCENE 0x04000000

#define ACTOR_FLAG_SPAWN_IF_DEAD 0x08000000

#define ACTOR_FLAG_GRABBABLE  0x80
#define ACTOR_FLAG_NOT_THROWABLE 0x200
#define ACTOR_FLAG_CARRY_HIGH 0x8000
#define ACTOR_FLAG_HELD       0x100
#define ACTOR_FLAG_THROWN     0x400
#define ACTOR_FLAG_SWUNG      0x800
#define ACTOR_FLAG_LET_GO     0x1000
#define ACTOR_FLAG_DROPPED    0x2000
#define ACTOR_FLAG_CARRIED    0x4000
#define ACTOR_FLAG_SPAT_OUT   0x80000

#define ACTOR_MFLAG_CLIP_BEHAVIOR 0x1
#define ACTOR_MFLAG_CLIP_RENDER   0x2
#define ACTOR_MFLAG_OFF_SCREEN    0x8
#define ACTOR_MFLAG_BEYOND_FAR    0x10
#define ACTOR_MFLAG_AREA_HIDDEN   0x20
#define ACTOR_MFLAG_NOT_VISIBLE   (ACTOR_MFLAG_OFF_SCREEN | ACTOR_MFLAG_BEYOND_FAR | ACTOR_MFLAG_AREA_HIDDEN)
#define ACTOR_MFLAG_NO_FORCE_THINK 0x10000

#define YOSHI_EAT_NONE     0
#define YOSHI_EAT_PLAYER   1
#define YOSHI_EAT_HURTS    2
#define YOSHI_EAT_POWER    3
#define YOSHI_EAT_SWALLOW  4
#define YOSHI_EAT_FIRE     5
#define YOSHI_EAT_HOLD     6
#define YOSHI_EAT_CARRY    7

#define STAR_ID_NONE 0xff

#endif
