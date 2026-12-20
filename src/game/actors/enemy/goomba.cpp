enum DaKrbCAssetId {
    ASSET_KURIBO_MODEL_BMD = 0x0386,
    ASSET_KURIBO_RECOVER_BCA = 0x0387,
    ASSET_KURIBO_ROLLING_BCA = 0x0388,
    ASSET_KURIBO_RUN_BCA = 0x0389,
    ASSET_KURIBO_STRETCH_BCA = 0x038a,
    ASSET_KURIBO_UNBALANCE_BCA = 0x038b,
    ASSET_KURIBO_WAIT_BCA = 0x038c,
    ASSET_KURIBO_WALK_BCA = 0x038d,
    ASSET_KURIBO__LOW_MODEL_BMD = 0x038e
};

#pragma defer_codegen off

#include "game/actors/enemy/goomba.h"
#include "nitro/fx/fx_types.h"
#include "game/actor/spawn_params.h"
#include "game/game_common.h"
#include "engine/collision/terrain_query_ground.h"
#include "base_types.h"
#include "engine/collision/terrain_query_actor.h"
#include "game/game_decls.h"
#include "engine/file/shared_file_ref.h"
#include "game/actor/capturable_enemy_decls.h"
#include "engine/math/course_random.h"
#include "engine/model/model_material_anim.h"
#include "game/player/player_actor.h"
#include "game/actors/boss/goomboss.h"
#include "game/actors/item/star_marker.h"
#include "engine/math/approach.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "game/actors/item/power_star.h"
#include "game/stage/area_ids.h"

#define KRB_NO_CAP 6
#define KRB_CAP_ID_MASK 0xf
#define KRB_STAR_PARAM_MARKER 0x50
#define KRB_SILVER_STAR_PARAM 0x10
#define KRB_STAR_PARAM_VS 0x30
#define KRB_SAND_SOUND_TYPE 8
#define KRB_SPIT_TURN_FRAME 5
#define KRB_EAT_STATE_SWALLOWING 3
#define KRB_DIVE_SPEED_BOOST 0x20
#define KRB_BOUNCE_STEP 0x500
#define KRB_BOUNCE_REBOUND_PERCENT 80
#define KRB_PERCENT 100
#define KRB_LATER_BOUNCES 2
#define KRB_WANDER_RAND_MASK 3
#define KRB_MINION_TURN_DIV 4
#define KRB_MINION_SPEED_DIV 4
#define KRB_KING_STATE_PLAYER_BEHIND 4
#define KRB_KILL_MODE 3
#define KRB_KILL_RELEASES_CAP 2
#define KRB_CLIFF_ANGLE_LIMIT 0x1f49
#define KRB_WMCLSN_NORMAL 2
#define KRB_WMCLSN_FAST 3

#define KRB_NO_FLOOR_Y 0x80000000
#define KRB_DIST_NONE 0x7fffffff

#define KRB_FLAGS_BASE 0x10000000

#define KRB_NUM_KURIBO_ANIMATION_FILES 7

#define KRB_ENTER_TUMBLE_BOUNCE_COUNTDOWN_FRAMES 60
#define KRB_ACT_TUMBLE_BOUNCE_COUNTDOWN_FRAMES_LIMIT 60
#define KRB_ACT_TUMBLE_BOUNCE_COUNTDOWN_FRAMES 30
#define KRB_UPDATE_WALK_UNSTICK_TIMER_FRAMES_LIMIT 0
#define KRB_UPDATE_WALK_STUCK_TIMER_FRAMES_LIMIT 30
#define KRB_UPDATE_MINION_WALK_FREE_ROAM_TIMER_FRAMES 30
#define KRB_BEHAVIOR_UNSTICK_TIMER_FRAMES 90
#define KRB_BEHAVIOR_UNSTICK_TIMER_FRAMES_LIMIT 0

#define KRB_PARAM1_PARAM_MASK 0xff0f
#define KRB_REWARD_TYPE_PARAM_SHIFT 4
#define KRB_REWARD_TYPE_PARAM_MASK 0xf
#define KRB_HAD_BANK1_CAP_PARAM_SHIFT 8
#define KRB_HAD_BANK1_CAP_PARAM_MASK 0xf
#define KRB_STAR_ID_PARAM_SHIFT 0xc
#define KRB_STAR_ID_PARAM_MASK 0xf
#define KRB_PARAM1_2_PARAM_MASK 0xf0ff

#define KRB_VULN_FLAGS (DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_YOSHI_TONGUE | DCC_FIRE | DCC_ENEMY | DCC_PLAYER_INTERACT | 0x20800)

#define KRB_SHADOW_ALPHA 15

#define KRB_STUCK_GRACE_FRAMES 10
#define KRB_CHASE_RADIUS_MAX FX32_CONST(500)
#define KRB_CHASE_RADIUS_SHRINK_PER_FRAME 20
#define KRB_SHADOW_RADIUS 0x50
#define KRB_CLSN_UNITS_PER_SCALE 0x3c
#define KRB_MOUTH_OFFSET 10
#define KRB_WALK_HORZ_ACCEL 0x500
#define KRB_TURN_STEP_SLOW DEG(2.8125)
#define KRB_TURN_STEP_HOME DEG(5.625)
#define KRB_TURN_STEP_UNSTICK DEG(8.4375)
#define KRB_TURN_STEP_RUN DEG(11.25)
#define KRB_LOST_TARGET_HOLD_FRAMES 25
#define KRB_WANDER_HOLD_FRAMES 100
#define KRB_WANDER_REROLL_MIN_FRAMES 30
#define KRB_STUCK_PAYOUT_FRAMES 300

#define MFLAG_CLIP_RENDER 0x2
#define MFLAG_OFF_SCREEN 0x8
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define KRB_NO_TARGET_DIST 0x61a8000

typedef struct {
    unsigned char avoiding : 1;
    unsigned char step_sound_latch : 1;
} MoveFlagBits;

typedef void (daKrb_c::*state_handler)();

enum {
    ACTOR_SILVER_STAR = 179,
    ACTOR_STARBASE = 180,
    ACTOR_PLAYER = 191,
    ACTOR_KURIKING = 198,
    ACTOR_KURIBO = 200,
    ACTOR_KURIBO_S = 201,
    ACTOR_KURIBO_L = 202
};

enum {
    HIT_BY_MEGA = 0x10,
    HIT_BY_SPIN_OR_POUND = 0x20,
    HIT_BY_PUNCH = 0x40,
    HIT_BY_KICK = 0x80,
    HIT_BY_BREAKDANCE = 0x100,
    HIT_BY_SLIDE_KICK = 0x200,
    HIT_BY_DIVE = 0x400,
    HIT_BY_EGG = 0x2000,
    HIT_BY_EXPLOSION = 0x4000,
    HIT_BY_YOSHI_TONGUE = 0x8000,
    HIT_BY_UNLISTED_20000 = 0x20000,
    HIT_BY_FIRE = 0x40000,
    HIT_BY_PLAYER = 0x400000
};

enum {
    SND_FOOTSTEP = 0xd0,
    SND_STOMPED = 0xe0,
    SND_DEATH_SMALL = 0x110,
    SND_DEATH_NORMAL = 0xd6,
    SND_DEATH_LARGE = 0x111,
    SND_HOP = 0x118,
    SND_TUMBLE_BOUNCE_FIRST = 0x13a,
    SND_TUMBLE_BOUNCE_LATER = 0x13b
};

extern AnimationFileRef g_kuribo_unbalance_animation_file;
extern AnimationFileRef g_kuribo_wait_animation_file;
extern AnimationFileRef g_kuribo_stretch_animation_file;
extern AnimationFileRef g_kuribo_recover_animation_file;
extern AnimationFileRef g_kuribo_rolling_animation_file;
extern AnimationFileRef g_kuribo_walk_animation_file;
extern AnimationFileRef g_kuribo_run_animation_file;
extern ModelFileRef g_kuribo_model_model_file;
extern ModelFileRef g_kuribo_low_model_model_file;
extern state_handler s_krb_states[];
extern "C" int clps_is_toxic(int* p);
void play_bank3_sound_at_position(unsigned int id, const FxVec3* pos);
int clps_is_water(int* p);
extern u8 g_num_vs_stars_collected;
extern u8* g_vs_star_spawn_order;
extern const u8 s_hurt_damage_by_type[4];
extern const int s_hit_height_by_type[4];
extern const int s_death_sound_by_type[4];
extern const int s_walk_speed_by_type[4];
extern const int s_gravity_by_type[4];
extern const int s_jump_speed_by_type[4];
extern const int s_scale_by_type[4];
extern const int s_run_speed_by_type[4];
extern BMAFile s_kuribo_eaten_material_animation;
extern BMAFile s_kuribo_tumble_material_animation;
extern "C" int approach_asymptotic_min_step(int* ptr, int target, int rate, int limit, int step);
extern s8 g_current_sublevel;
void load_silver_star_and_number(void);
extern SharedFileRef* const s_kuribo_animation_files[7];

daKrb_c::~daKrb_c()
{ }

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

static inline int is_off_screen(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_OFF_SCREEN) != 0;
}

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
}

inline s32* chase_radius(daKrb_c* goomba)
{
    return &goomba->m_chase_radius;
}

void daKrb_c::update_chase_radius()
{
    daKrb_c* self2;
    int state;
    if (m_unstick_timer != 0) {
        state = m_state;
        if (state == daKrb_c::STATE_ATTACKED_MARIO) {
            m_unstick_timer = 0;
        } else {
            m_unstick_timer--;
        }
        return;
    }
    if ((self2 = this)->m_cap_id < KRB_NO_CAP) {
        *chase_radius(self2) = FX32_CONST(500);
        return;
    }
    unsigned short stuck = m_stuck_timer;
    if (stuck > KRB_STUCK_GRACE_FRAMES) {
        *chase_radius(self2) = KRB_CHASE_RADIUS_MAX
                - (((stuck - KRB_STUCK_GRACE_FRAMES) * KRB_CHASE_RADIUS_SHRINK_PER_FRAME) << 12);
        if ((*chase_radius(self2)) < FX32_CONST(10)) {
            *chase_radius(self2) = FX32_CONST(10);
        }
        return;
    }
    *chase_radius(self2) = FX32_CONST(500);
}

void daKrb_c::enter_tumble(dActor_c* actor)
{
    m_bounce_countdown = KRB_ENTER_TUMBLE_BOUNCE_COUNTDOWN_FRAMES;
    m_speed.y = FX_Div(FX32_CONST(13) - m_vert_accel, m_floor_normal.y);
    m_horz_speed = vec3_horz_len(&m_speed) * -1;
    if (actor != 0)
        m_prev_angle.y = vec3_horz_angle(&m_pos, &actor->m_pos);
    m_anm_model.set_anim((BCAFile*)g_kuribo_unbalance_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_state = daKrb_c::STATE_TUMBLE;
    m_eaten_by_yoshi = 0;
    m_with_mesh_clsn.set_lim_mov_flag();
    m_with_mesh_clsn.reset_sphere_query();
    m_with_mesh_clsn.clear_just_hit_ground_flag();
    m_with_mesh_clsn.clear_ground_flag();
    play_bank3_sound_at_position(SND_TUMBLE_BOUNCE_FIRST, &m_cam_space_pos);
    m_bounce_count = 0;
}

void daKrb_c::check_hazard_below()
{
    if (m_with_mesh_clsn.is_on_ground() != 0)
        return;
    {
        FxVec3 pos;
        {
            int vx = m_pos.x;
            int vz = m_pos.z;
            int vy = m_pos.y + FX32_CONST(400);
            pos.x = vx;
            pos.y = vy;
            pos.z = vz;
        }
        dBgCh_Gnd rg;
        rg.start_detecting_water();
        rg.start_detecting_toxic();
        rg.stop_detecting_ordinary();
        rg.set_obj_and_pos(pos, this);
        if (rg.detect_clsn() != 0) {
            if (clps_is_toxic((int*)&rg.surface) != 0) {
                if (rg.clsn_y != KRB_NO_FLOOR_Y) {
                    if (m_pos.y < rg.clsn_y) {
                        spawn_coin();
                        poof_dust();
                        remove_self();
                        {
                            FxVec3 cap;
                            cap.x = 0;
                            cap.y = FX32_CONST(108);
                            cap.z = 0;
                            release_cap(cap);
                        }
                        m_pos.x = m_home_pos.x;
                        m_pos.y = m_home_pos.y;
                        m_pos.z = m_home_pos.z;
                        respawn_if_has_cap();
                    }
                }
            }
        }
    }
}

void daKrb_c::play_footstep_sound()
{
    unsigned int kind;
    int frame;
    int type;

    if (m_state != daKrb_c::STATE_WALK)
        return;

    if (!m_with_mesh_clsn.is_on_ground())
        return;

    frame = m_anm_model.curr_frame;
    kind = (unsigned short)((unsigned)frame >> 12);
    type = (int)m_anm_model.file;

    if (type == (int)g_kuribo_walk_animation_file.file_ptr) {
        if (kind <= 4 || (kind >= 0xc && kind <= 0x10)) {
            if (((MoveFlagBits*)&m_move_flags)->step_sound_latch)
                return;
            play_bank3_sound_at_position(SND_FOOTSTEP, &m_cam_space_pos);
            m_move_flags |= daKrb_c::MOVE_STEP_SOUND_LATCH;
            return;
        }
        m_move_flags &= ~daKrb_c::MOVE_STEP_SOUND_LATCH;
        return;
    }

    if (type == (int)g_kuribo_run_animation_file.file_ptr) {
        if (kind <= 3 || (kind >= 0x10 && kind <= 0x13)) {
            if (((MoveFlagBits*)&m_move_flags)->step_sound_latch)
                return;
            play_bank3_sound_at_position(SND_FOOTSTEP, &m_cam_space_pos);
            m_move_flags |= daKrb_c::MOVE_STEP_SOUND_LATCH;
            return;
        }
        m_move_flags &= ~daKrb_c::MOVE_STEP_SOUND_LATCH;
    }
}

void daKrb_c::remove_self()
{
    if ((m_cap_id & KRB_CAP_ID_MASK) < KRB_NO_CAP)
        mark_for_destruction();
    else
        kill_and_track_in_death_table();
}

void daKrb_c::check_ground_surface()
{
    if (!m_with_mesh_clsn.is_on_ground())
        return;

    if (clps_is_water((int*)&m_with_mesh_clsn.get_floor_result()->surface)) {
        pay_out_reward();
        spawn_coin();
        remove_self();
        release_cap(FxVec3(0, FX32_CONST(108), 0));
        m_pos = m_home_pos;
        respawn_if_has_cap();
        return;
    }

    dBgPi floor(*m_with_mesh_clsn.get_floor_result());
    int surface_type = floor.surface.clps.get_surface_type();
    if ((floor.surface.clps.get_sound_type() == KRB_SAND_SOUND_TYPE
         && (surface_type == SURFACE_TYPE_QUICKSAND_SHALLOW || surface_type == SURFACE_TYPE_QUICKSAND_MEDIUM
             || surface_type == SURFACE_TYPE_QUICKSAND_DEEP || surface_type == SURFACE_TYPE_QUICKSAND_SINK))
        || surface_type == SURFACE_TYPE_WIND || surface_type == SURFACE_TYPE_LAVA
        || surface_type == SURFACE_TYPE_DEATH_PIT || surface_type == SURFACE_TYPE_SAFE_PIT) {
        spawn_coin();
        remove_self();
        if ((m_cap_id & KRB_CAP_ID_MASK) < KRB_NO_CAP || m_reward_type == REWARD_SILVER_STAR_IF_CURRENT) {
            m_pos = m_home_pos;
            release_cap(FxVec3(0, FX32_CONST(108), 0));
            respawn_if_has_cap();
        }
    }
}

void daKrb_c::set_home_pos(FxVec3* pos)
{
    daKrb_c* goomba = (daKrb_c*)this;
    goomba->m_home_pos.x = pos->x;
    goomba->m_home_pos.y = pos->y;
    goomba->m_home_pos.z = pos->z;
}

inline u32 daKrb_c::get_param1() const
{
    return create_param;
}

void daKrb_c::pay_out_reward()
{
    if (m_reward_type == daKrb_c::REWARD_SILVER_STAR) {
        char* star_marker;
        char* silver_star;
        untrack_star(m_star_tracked);
        star_marker
                = (char*)dActor_c::spawn(ACTOR_STARBASE, KRB_STAR_PARAM_MARKER, m_home_pos, 0, m_area_id, -1);
        silver_star
                = (char*)dActor_c::spawn(ACTOR_SILVER_STAR, KRB_SILVER_STAR_PARAM, m_pos, 0, m_area_id, -1);
        if (star_marker != 0 && silver_star != 0) {
            ((daStar_c*)silver_star)->m_marker_id = ((dActor_c*)star_marker)->unique_id;
            ((daStarBase_c*)star_marker)->link_silver_star_and_star_marker((daStar_c*)silver_star);
            spawn_sound_obj(1);
        }
        create_param = get_param1() & KRB_PARAM1_PARAM_MASK;
        return;
    }
    if (m_reward_type != daKrb_c::REWARD_SILVER_STAR_IF_CURRENT)
        return;
    if (mStarID != g_vs_star_spawn_order[g_num_vs_stars_collected])
        return;
    untrack_star(m_star_tracked);
    dActor_c::spawn(ACTOR_STARBASE, mStarID | KRB_STAR_PARAM_VS, m_pos, 0, m_area_id, -1);
    dActor_c::spawn(ACTOR_SILVER_STAR, mStarID | KRB_STAR_PARAM_VS, m_pos, 0, m_area_id, -1);
    m_reward_type = daKrb_c::REWARD_SPENT;
    create_param = get_param1() & KRB_PARAM1_PARAM_MASK;
    spawn_sound_obj(1);
}

void daKrb_c::track_silver_star()
{
    if (m_reward_type != daKrb_c::REWARD_SILVER_STAR_IF_CURRENT)
        return;
    if (m_star_tracked >= 0)
        return;
    unsigned int current = g_vs_star_spawn_order[g_num_vs_stars_collected];
    if (mStarID != current)
        return;
    m_star_tracked = track_star(mStarID, 1);
}

int daKrb_c::update_death_state()
{
    int death_state = update_death(m_with_mesh_clsn);
    if ((unsigned int)(m_death_state - DEATH_PUNCHED) <= DEATH_EXPLOSION - DEATH_PUNCHED) {
        m_anm_model.speed = FX32_ONE;
        (&m_anm_model)->advance();
        if (m_goomba_type == daKrb_c::GOOMBA_KING_MINION) {
            unsigned int id = md_cc_ac_c.other_owner;
            if (id != 0) {
                dActor_c* r = dActor_c::find_with_id(id);
                if (r != 0) {
                    if (is_actor_id(r, ACTOR_KURIKING)) {
                        spawn_coin();
                        remove_self();
                    }
                }
            }
            md_cc_ac_c.flags |= HIT_BY_UNLISTED_20000;
            md_cc_ac_c.clear();
            md_cc_ac_c.refresh_frame();
        }
    }
    if (death_state != 0) {
        play_bank3_sound_at_position(s_death_sound_by_type[m_goomba_type], &m_cam_space_pos);
        pay_out_reward();
        if ((m_cap_id & KRB_CAP_ID_MASK) < KRB_NO_CAP
            || m_reward_type == daKrb_c::REWARD_SILVER_STAR_IF_CURRENT) {
            m_pos.x = m_home_pos.x;
            m_pos.y = m_home_pos.y;
            m_pos.z = m_home_pos.z;
            respawn_if_has_cap();
        }
        if ((m_cap_id & KRB_CAP_ID_MASK) < KRB_NO_CAP)
            untrack_in_death_table();
    }
    return death_state;
}

int daKrb_c::update_yoshi_eat_and_hit()
{
    int eat_state = update_yoshi_eat(m_with_mesh_clsn);
    if (eat_state != 0) {
        if (eat_state == YOSHI_EAT_STATE_SWALLOWED) {
            FxVec3 v;
            dActor_c* actor = m_eating_player;
            v.x = 0;
            v.y = FX32_CONST(108);
            v.z = 0;
            if (get_cap_eaten_off_it(v) != 0) {
                enter_tumble(actor);
                m_horz_speed = -FX32_CONST(15);
                m_speed.y = FX32_CONST(20);
                dExtAnmMaterial_c::prepare(
                        *(BMDFile*)(g_kuribo_model_model_file.file_ptr), s_kuribo_eaten_material_animation
                );
                m_material_changer.set_file(s_kuribo_eaten_material_animation, ANIM_PLAY_ONCE, FX32_ONE, 0);
                m_material_changer.curr_frame = 0;
                (&md_cc_ac_c)->clear();
                return 0;
            }
        } else if (eat_state == YOSHI_EAT_STATE_SPAT_OUT) {
            if (m_with_mesh_clsn.is_on_ground())
                m_horz_speed >>= 1;
        }

        if (spawn_particles_if_hit_other_obj(md_cc_ac_c) != 0) {
            void* actor = dActor_c::find_with_id(md_cc_ac_c.other_owner);
            m_death_state = daKrb_c::DEATH_HIT_20000;
            kill_by_attack((dActor_c*)actor, &m_with_mesh_clsn);
            m_anm_model.set_anim(
                    (BCAFile*)g_kuribo_rolling_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
            );
            md_cc_ac_c.flags |= DCC_DISABLED;
            return 1;
        }

        update_pose();
        (&md_cc_ac_c)->clear();
        if (m_eaten_by_yoshi != 0) {
            check_ground_surface();
            {
                u16 s = m_spit_out_timer;
                if (s == 0) {
                    (&md_cc_ac_c)->refresh_frame();
                } else if (s == KRB_SPIT_TURN_FRAME) {
                    m_anm_model.set_anim(
                            (BCAFile*)g_kuribo_rolling_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
                    );
                    m_prev_angle.y += 0x8000;
                    m_horz_speed = -m_horz_speed;
                    dExtAnmMaterial_c::prepare(
                            *(BMDFile*)(g_kuribo_model_model_file.file_ptr), s_kuribo_eaten_material_animation
                    );
                    m_material_changer.set_file(
                            s_kuribo_eaten_material_animation, ANIM_PLAY_ONCE, FX32_ONE, 0
                    );
                    m_material_changer.curr_frame = 0;
                }
            }
            (&m_anm_model)->advance();
            if (m_with_mesh_clsn.just_hit_ground())
                enter_tumble(0);
        }

        if (m_goomba_type == daKrb_c::GOOMBA_KING_MINION && eat_state >= KRB_EAT_STATE_SWALLOWING
            && m_pos.y < m_home_pos.y - FX32_CONST(1000)) {
            mark_for_destruction();
            return 1;
        }
        return 1;
    }
    return 0;
}

void daKrb_c::begin_jump()
{
    play_bank3_sound_at_position(SND_HOP, &m_cam_space_pos);
    m_state = daKrb_c::STATE_JUMP;
    m_horz_speed = 0;
    m_speed.y = s_jump_speed_by_type[m_goomba_type];
    m_with_mesh_clsn.clear_ground_flag();
    md_cc_ac_c.flags |= DCC_CHAR_PROJECTILE;
}

void daKrb_c::choose_target(fx32 dist_thresh)
{
    struct FxVec3 ppos;

    m_closest_player = closest_player();

    if (m_closest_player == 0 || (vec3_dist(&m_pos, &m_home_pos) > dist_thresh && m_cap_id >= KRB_NO_CAP)) {
        m_init_angle_y = vec3_horz_angle(&m_pos, &m_home_pos);
        m_dist_to_player = KRB_NO_TARGET_DIST;
        return;
    }

    {
        int* ppos_src = (&m_closest_player->m_pos.x);
        ppos.x = ppos_src[0];
        ppos.y = ppos_src[1];
        ppos.z = ppos_src[2];
    }

    if (m_cap_id < KRB_NO_CAP) {
        if (vec3_dist(&m_pos, &m_home_pos) > dist_thresh && !m_with_mesh_clsn.is_on_wall()) {
            m_dist_to_player = KRB_NO_TARGET_DIST;
            m_init_angle_y = vec3_horz_angle(&m_pos, &m_home_pos);
            return;
        }

        if (vec3_dist(&m_pos, &ppos) < m_chase_radius) {
            m_dist_to_player = vec3_dist(&m_pos, &ppos);
            if (m_unstick_timer != 0) {
                m_init_angle_y = vec3_horz_angle(&m_pos, &ppos);
                return;
            }
            m_init_angle_y = vec3_horz_angle(&ppos, &m_pos);
            return;
        }
        m_dist_to_player = KRB_NO_TARGET_DIST;
        return;
    }

    if (vec3_dist(&m_home_pos, &ppos) > dist_thresh) {
        m_dist_to_player = KRB_NO_TARGET_DIST;
        return;
    }
    m_dist_to_player = vec3_dist(&m_pos, &ppos);
    m_init_angle_y = vec3_horz_angle(&m_pos, &ppos);
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

void daKrb_c::react_to_collision()
{
    Vector316 kill_dir_normal;
    Vector316 kill_dir_variant;
    Vector316 kill_dir_player;
    FxVec3 player_pos;
    FxVec3 player_pos_jump;
    FxVec3 cap_release_on_hit;
    FxVec3 cap_release_on_kill;
    FxVec3 hurt_origin_first_hit;
    FxVec3 hurt_origin_repeat;
    FxVec3 hurt_origin_jumped;
    FxVec3 cap_release_on_exit;
    daPly_c* other;
    u32 flags;
    s32 turnAround;
    s32 hurt_knockback;
    u32 id;

    id = md_cc_ac_c.other_owner;
    if (id == 0)
        return;
    other = static_cast<daPly_c*>(dActor_c::find_with_id(id));
    if (other == 0)
        return;

    flags = md_cc_ac_c.hit_flags;
    hurt_knockback = 0xc000;
    m_last_hit_flags = flags;
    turnAround = 0;
    if (m_goomba_type == daKrb_c::GOOMBA_KING_MINION)
        hurt_knockback = 0x5000;
    if (!is_actor_id(this, ACTOR_KURIBO_S) && (flags & HIT_BY_MEGA)) {
        cap_release_on_hit.x = 0;
        cap_release_on_hit.y = FX32_CONST(108);
        cap_release_on_hit.z = 0;
        release_cap(cap_release_on_hit);
        if (is_actor_id(this, ACTOR_KURIBO)) {
            kill_dir_normal.x = -FX32_CONST(2);
            kill_dir_normal.y = 0;
            kill_dir_normal.z = 0;
            kill_by_invincible_char(kill_dir_normal, *other, FX32_CONST(65));
            return;
        }
        kill_dir_variant.x = -FX32_CONST(1.5);
        kill_dir_variant.y = 0;
        kill_dir_variant.z = 0;
        kill_by_invincible_char(kill_dir_variant, *other, FX32_CONST(150));
        return;
    }

    if (flags & HIT_BY_SPIN_OR_POUND) {
        m_death_state = daKrb_c::DEATH_STOMPED;
        if (m_goomba_type == daKrb_c::GOOMBA_LARGE)
            m_coin_type = daKrb_c::COIN_BLUE;
        m_scale.x = FX32_ONE;
        m_scale.y = FX32_ONE;
        m_scale.z = FX32_ONE;
        play_bank3_sound_at_position(SND_STOMPED, &m_cam_space_pos);
    } else if (flags & HIT_BY_FIRE) {
        turnAround = 1;
        m_anm_model.set_anim((BCAFile*)g_kuribo_stretch_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        m_death_state = daKrb_c::DEATH_FIRE;
    } else {
        if (!is_actor_id(this, ACTOR_KURIBO_L)) {
            if (flags & HIT_BY_UNLISTED_20000) {
                m_death_state = daKrb_c::DEATH_HIT_20000;
                m_anm_model.set_anim(
                        (BCAFile*)g_kuribo_rolling_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
                );
                md_cc_ac_c.flags |= DCC_DISABLED;
            } else if (flags & (HIT_BY_EGG | HIT_BY_DIVE)) {
                m_death_state = daKrb_c::DEATH_DIVE_OR_EGG;
                m_anm_model.set_anim(
                        (BCAFile*)g_kuribo_rolling_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
                );
            } else if (flags & HIT_BY_EXPLOSION) {
                m_death_state = daKrb_c::DEATH_EXPLOSION;
                m_anm_model.set_anim(
                        (BCAFile*)g_kuribo_stretch_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
                );
            } else if (flags & (HIT_BY_KICK | HIT_BY_BREAKDANCE | HIT_BY_SLIDE_KICK)) {
                turnAround = 1;
                m_anm_model.set_anim(
                        (BCAFile*)g_kuribo_stretch_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
                );
                m_death_state = daKrb_c::DEATH_KICKED;
            } else if (flags & HIT_BY_PUNCH) {
                m_anm_model.set_anim(
                        (BCAFile*)g_kuribo_rolling_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
                );
                m_death_state = daKrb_c::DEATH_PUNCHED;
                turnAround = 1;
            } else if (!(flags & HIT_BY_YOSHI_TONGUE)) {
                if (is_player_actor(other)) {
                    if (other->m_is_metal != 0) {
                        cap_release_on_kill.x = 0;
                        cap_release_on_kill.y = FX32_CONST(108);
                        cap_release_on_kill.z = 0;
                        release_cap(cap_release_on_kill);
                        kill_dir_player.x = FX32_CONST(2);
                        kill_dir_player.y = 0;
                        kill_dir_player.z = 0;
                        kill_by_invincible_char(kill_dir_player, *other, FX32_CONST(65));
                        return;
                    }
                    {
                        const FxVec3& p = other->m_pos;
                        player_pos = p;
                    }
                    if (other->is_on_shell() != 0) {
                        m_death_state = daKrb_c::DEATH_DIVE_OR_EGG;
                        turnAround = 1;
                        m_anm_model.set_anim(
                                (BCAFile*)g_kuribo_rolling_animation_file.file_ptr,
                                ANIM_PLAY_ONCE,
                                FX32_ONE,
                                0
                        );
                    } else if (jumped_on_by_player(md_cc_ac_c, *other) != 0) {
                        other->bounce_off(FX32_CONST(40));
                        play_bank3_sound_at_position(SND_STOMPED, &m_cam_space_pos);
                        m_death_state = daKrb_c::DEATH_STOMPED;
                        m_scale.x = FX32_ONE;
                        m_scale.y = FX32_ONE;
                        m_scale.z = FX32_ONE;
                    } else {
                        if (other->m_is_vanish != 0)
                            return;
                        if (m_state == daKrb_c::STATE_WALK) {
                            if (m_goomba_type == daKrb_c::GOOMBA_SMALL) {
                                small_poof_dust();
                                hurt_origin_first_hit = m_pos;
                                other->hurt(hurt_origin_first_hit, 0, hurt_knockback, 1, 0, 1);
                                remove_self();
                                play_bank3_sound_at_position(SND_DEATH_SMALL, &m_cam_space_pos);
                                return;
                            }
                            if ((md_cc_ac_c.hit_flags & HIT_BY_PLAYER) == 0)
                                return;
                            hurt_origin_repeat = m_pos;
                            other->hurt(
                                    hurt_origin_repeat,
                                    s_hurt_damage_by_type[m_goomba_type],
                                    hurt_knockback,
                                    1,
                                    0,
                                    1
                            );
                            m_state = daKrb_c::STATE_ATTACKED_MARIO;
                            return;
                        }
                    }
                }
            }
        } else {
            if (is_player_actor(other)) {
                {
                    const FxVec3& p = other->m_pos;
                    player_pos_jump = p;
                }
                if (jumped_on_by_player(md_cc_ac_c, *other) != 0) {
                    other->bounce_off(FX32_CONST(40));
                    play_bank3_sound_at_position(SND_STOMPED, &m_cam_space_pos);
                    m_death_state = daKrb_c::DEATH_STOMPED;
                    m_scale.x = FX32_ONE;
                    m_scale.y = FX32_ONE;
                    m_scale.z = FX32_ONE;
                } else {
                    if (other->m_is_vanish != 0)
                        return;
                    if (m_state == daKrb_c::STATE_WALK) {
                        m_state = daKrb_c::STATE_ATTACKED_MARIO;
                        if ((md_cc_ac_c.hit_flags & HIT_BY_PLAYER) == 0)
                            return;
                        hurt_origin_jumped = m_pos;
                        other->hurt(
                                hurt_origin_jumped,
                                s_hurt_damage_by_type[m_goomba_type],
                                hurt_knockback,
                                1,
                                0,
                                1
                        );
                        return;
                    }
                }
            }
        }
    }

    if (m_death_state != 0) {
        cap_release_on_exit.x = 0;
        cap_release_on_exit.y = FX32_CONST(108);
        cap_release_on_exit.z = 0;
        release_cap(cap_release_on_exit);
    }
    kill_by_attack((dActor_c*)other, &m_with_mesh_clsn);
    if (turnAround != 0) {
        m_angle.y = (m_prev_angle.y + 0x8000);
    }
    if (m_goomba_type != daKrb_c::GOOMBA_KING_MINION)
        return;
    if ((m_last_hit_flags & HIT_BY_PUNCH) || (m_last_hit_flags & (HIT_BY_KICK | HIT_BY_BREAKDANCE | HIT_BY_SLIDE_KICK))) {
        m_horz_speed += (other)->m_horz_speed;
    }
    if (m_last_hit_flags & HIT_BY_DIVE) {
        m_horz_speed += KRB_DIVE_SPEED_BOOST;
    }
}

void daKrb_c::update_pose()
{
    Vector316 rotation;
    FxVec3 pos;

    matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = m_pos.y >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;
    rotation = m_angle;
    if (!is_in_yoshi_mouth(this)) {
        if (m_with_mesh_clsn.is_on_ground())
            drop_shadow_rad_height(
                    m_shadow_model,
                    m_anm_model.mat4x3,
                    m_scale.x * KRB_SHADOW_RADIUS,
                    FX32_CONST(30),
                    KRB_SHADOW_ALPHA
            );
        else
            drop_shadow_rad_height(
                    m_shadow_model,
                    m_anm_model.mat4x3,
                    m_scale.x * KRB_SHADOW_RADIUS,
                    FX32_CONST(150),
                    KRB_SHADOW_ALPHA
            );
    }
    pos.x = 0;
    pos.z = 0;
    pos.y = FX32_CONST(108);
    pos.x += FX_SinIdx((u16)m_angle.y >> 4) * KRB_MOUTH_OFFSET;
    pos.z += FX_CosIdx((u16)m_angle.y >> 4) * KRB_MOUTH_OFFSET;
    update_cap_pos(FxVec3(pos), Vector316(rotation));
}

void daKrb_c::act_pause()
{
    m_horz_speed = 0;

    if (*(unsigned short*)&m_wander_reroll_timer) {
        *(unsigned short*)(&m_wander_reroll_timer) -= 1;
    }
    if (*(unsigned short*)&m_wander_reroll_timer)
        return;
    m_state = daKrb_c::STATE_WALK;
    m_anm_model.set_anim((BCAFile*)g_kuribo_walk_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
}

void daKrb_c::act_tumble()
{
    FxVec3 v;
    u16 h = m_bounce_countdown;

    if (h == 0) {
        (&m_material_changer)->advance();
        if ((&m_anm_model)->finished() == 0)
            return;
        m_flags = m_saved_param;
        m_state = daKrb_c::STATE_WALK;
        m_anm_model.set_anim((BCAFile*)g_kuribo_walk_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
        m_target_horz_speed = s_walk_speed_by_type[m_goomba_type];
        m_with_mesh_clsn.clear_lim_mov_flag();
        {
            m_prev_angle.y = m_angle.y;
            md_cc_ac_c.flags &= ~HIT_BY_UNLISTED_20000;
        }
        dExtAnmMaterial_c::prepare(
                *(BMDFile*)(g_kuribo_model_model_file.file_ptr), s_kuribo_tumble_material_animation
        );
        m_material_changer.set_file(s_kuribo_tumble_material_animation, ANIM_PLAY_ONCE, FX32_ONE, 0);
        m_material_changer.curr_frame = 0;
        return;
    }
    if (h <= KRB_ENTER_TUMBLE_BOUNCE_COUNTDOWN_FRAMES) {
        m_bounce_countdown -= 1;
        if (m_bounce_countdown == 0) {
            pay_out_reward();
            spawn_coin();
            remove_self();
            v.x = 0;
            v.y = FX32_CONST(108);
            v.z = 0;
            release_cap(v);
            m_pos.x = m_home_pos.x;
            m_pos.y = m_home_pos.y;
            m_pos.z = m_home_pos.z;
            respawn_if_has_cap();
        }
    }
    if (m_with_mesh_clsn.just_hit_ground() != 0) {
        int a8;
        int cnt;
        if (m_bounce_countdown > KRB_ACT_TUMBLE_BOUNCE_COUNTDOWN_FRAMES_LIMIT)
            m_bounce_countdown = KRB_ACT_TUMBLE_BOUNCE_COUNTDOWN_FRAMES;
        a8 = m_speed.y;
        cnt = m_bounce_countdown;
        {
            int aa = a8 < 0 ? -a8 : a8;
            if (aa <= cnt * KRB_BOUNCE_STEP) {
                m_speed.y = (cnt << 0xa) - m_vert_accel;
            } else {
                m_speed.y = FX_Div((a8 * -KRB_BOUNCE_REBOUND_PERCENT) / KRB_PERCENT, m_floor_normal.y);
            }
        }
        {
            m_horz_speed >>= 1;
        }
        {
            int horz_speed = m_horz_speed;
            int abs_speed = horz_speed < 0 ? -horz_speed : horz_speed;
            if (abs_speed < FX32_CONST(5)) {
                if (horz_speed < 0)
                    m_horz_speed = -FX32_CONST(5);
                else
                    m_horz_speed = FX32_CONST(5);
            }
        }

        if (m_bounce_count == 0) {
            play_bank3_sound_at_position(SND_TUMBLE_BOUNCE_FIRST, &m_cam_space_pos);
        } else if (m_bounce_count <= KRB_LATER_BOUNCES) {
            play_bank3_sound_at_position(SND_TUMBLE_BOUNCE_LATER, &m_cam_space_pos);
        }
        m_bounce_count += 1;
    } else {
        if (m_with_mesh_clsn.is_on_ground() != 0) {
            m_with_mesh_clsn.clear_lim_mov_flag();
            m_horz_speed = 0;
            m_speed.y = 0;
            if (m_bounce_countdown > KRB_ACT_TUMBLE_BOUNCE_COUNTDOWN_FRAMES_LIMIT)
                m_bounce_countdown = KRB_ACT_TUMBLE_BOUNCE_COUNTDOWN_FRAMES;
        }
    }
    m_eaten_by_yoshi = 1;
    if (spawn_particles_if_hit_other_obj(md_cc_ac_c) != 0) {
        void* a = dActor_c::find_with_id(md_cc_ac_c.other_owner);
        m_death_state = daKrb_c::DEATH_HIT_20000;
        kill_by_attack((dActor_c*)a, &m_with_mesh_clsn);
        m_anm_model.set_anim((BCAFile*)g_kuribo_rolling_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        md_cc_ac_c.flags |= DCC_DISABLED;
    }
    m_eaten_by_yoshi = 0;
}

void daKrb_c::act_jump()
{
    if (m_with_mesh_clsn.just_hit_ground()) {
        switch (m_goomba_type) {
            case GOOMBA_LARGE:
                huge_landing_dust(true);
                break;
            case GOOMBA_NORMAL:
                landing_dust(true);
                break;
        }
    }
    if (m_with_mesh_clsn.is_on_ground()) {
        m_state = STATE_WALK;
        md_cc_ac_c.flags &= ~DCC_CHAR_PROJECTILE;
    } else {
        approach_linear(m_prev_angle.y, m_target_angle_y, DEG(11.25));
    }
    m_angle.y = m_prev_angle.y;
}

void daKrb_c::act_attacked_mario()
{
    int large;
    begin_jump();
    large = (actor_id_value == ACTOR_KURIBO_L);
    if (large != 0) {
        m_speed.y = FX_MUL(m_speed.y, FX32_CONST(1.5));
    }
    m_target_angle_y = m_init_angle_y;
    m_move_flags &= ~daKrb_c::MOVE_AVOIDING;
    m_angle.y = m_prev_angle.y;
}

void daKrb_c::update_walk()
{
    short step = KRB_TURN_STEP_SLOW;
    choose_target(FX32_CONST(1000));
    approach_linear(m_horz_speed, m_target_horz_speed, KRB_WALK_HORZ_ACCEL);
    if (((MoveFlagBits*)&m_move_flags)->avoiding) {
        if (approach_linear(m_prev_angle.y, m_init_angle_y, step)) {
            m_move_flags &= ~daKrb_c::MOVE_AVOIDING;
            return;
        }
        {
            unsigned char* p = (&m_move_flags);
            *p = (*p & ~daKrb_c::MOVE_AVOIDING) | daKrb_c::MOVE_AVOIDING;
        }
        return;
    }
    if (m_unstick_timer != 0) {
        if (m_cap_id < KRB_NO_CAP) {
            if (m_target_horz_speed <= s_walk_speed_by_type[m_goomba_type]) {
                begin_jump();
            } else {
                m_anm_model.set_anim((BCAFile*)g_kuribo_run_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
            }
            step = KRB_TURN_STEP_RUN;
            m_target_horz_speed = s_run_speed_by_type[m_goomba_type];
            m_target_angle_y = m_init_angle_y;
        } else {
            m_target_horz_speed = s_walk_speed_by_type[m_goomba_type];
            m_anm_model.set_anim((BCAFile*)g_kuribo_walk_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
            m_target_angle_y = vec3_horz_angle(&m_pos, &m_home_pos);
            step = KRB_TURN_STEP_HOME;
        }
        approach_linear(m_prev_angle.y, m_target_angle_y, step);
        return;
    }
    if (m_dist_to_player >= KRB_NO_TARGET_DIST) {
        m_target_angle_y = m_init_angle_y;
        m_heading_hold_timer = KRB_LOST_TARGET_HOLD_FRAMES;
    }
    {
        int bit = angle_away_from_wall_or_cliff(m_with_mesh_clsn, m_target_angle_y);
        unsigned char* p = (&m_move_flags);
        bit &= 1;
        *p = (*p & ~daKrb_c::MOVE_AVOIDING) | bit;
    }
    if (!((MoveFlagBits*)&m_move_flags)->avoiding) {
        if (m_dist_to_player < m_chase_radius
            || (m_cap_id < KRB_NO_CAP && vec3_dist(&m_pos, &m_home_pos) > FX32_CONST(1000))) {
            if (m_target_horz_speed <= s_walk_speed_by_type[m_goomba_type]) {
                begin_jump();
            } else {
                m_anm_model.set_anim((BCAFile*)g_kuribo_run_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
            }
            if (m_cap_id >= KRB_NO_CAP || m_unstick_timer != KRB_UPDATE_WALK_UNSTICK_TIMER_FRAMES_LIMIT) {
                m_target_angle_y = m_init_angle_y;
            } else {
                step = KRB_TURN_STEP_UNSTICK;
                m_target_angle_y = m_init_angle_y;
            }
            m_target_horz_speed = s_run_speed_by_type[m_goomba_type];
        } else {
            m_target_horz_speed = s_walk_speed_by_type[m_goomba_type];
            m_anm_model.set_anim((BCAFile*)g_kuribo_walk_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);

            if (m_heading_hold_timer != 0) {
                m_heading_hold_timer--;
            } else if (((unsigned)random_int_internal(&g_actor_rng.value) >> 16) & KRB_WANDER_RAND_MASK) {
                m_target_angle_y
                        = m_prev_angle.y + (s16)((unsigned)random_int_internal(&g_actor_rng.value) >> 16);
                m_heading_hold_timer = KRB_WANDER_HOLD_FRAMES;
            } else {
                m_target_angle_y = ((unsigned)random_int_internal(&g_actor_rng.value) >> 16);
                begin_jump();
            }
        }
    }
    if (m_cap_id >= KRB_NO_CAP) {
        if (m_stuck_timer > KRB_UPDATE_WALK_STUCK_TIMER_FRAMES_LIMIT)
            m_unstick_timer = m_stuck_timer;
    }
    approach_linear(m_prev_angle.y, m_target_angle_y, step);
}

void daKrb_c::update_minion_walk()
{
    daKuriKing_c* king;
    s32 dist;
    s32 flag;
    s16 ang;
    u32 rnd;
    s32 lvl;
    u32 id;

    id = m_target_unique_id;
    if (id == 0) {
        m_goomba_type = daKrb_c::GOOMBA_NORMAL;
        return;
    }
    king = (daKuriKing_c*)dActor_c::find_with_id(id);
    if (king == 0) {
        m_goomba_type = daKrb_c::GOOMBA_NORMAL;
        return;
    }

    if (m_target_horz_speed == 0) {
        m_anm_model.set_anim((BCAFile*)g_kuribo_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    } else {
        m_anm_model.set_anim((BCAFile*)g_kuribo_walk_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    }

    FxVec3 target_pos = king->goomba_spawn_pos(m_minion_index);

    if (approach_angle(&m_prev_angle.y, m_init_angle_y, KRB_MINION_TURN_DIV, DEG(22.5), DEG(5.625)) == 0
        && m_with_mesh_clsn.is_on_ground() != 0) {
        vec3_horz_dist(&m_pos, &m_home_pos);
        dist = vec3_horz_dist(&m_pos, &target_pos);

        if ((king->m_state == KRB_KING_STATE_PLAYER_BEHIND && king->m_walk_speed == 0)
            || dec_if_above0_byte(&m_free_roam_timer) != 0 || dist > FX32_CONST(1000)) {
            ang = horz_angle_to_c_player();
            flag = 1;
            if (dist_to_c_player() < FX32_CONST(1000.0) && angle_delta(ang, m_angle.y) < DEG(67.5)) {
                m_init_angle_y = horz_angle_to_c_player();
                m_target_angle_y = m_init_angle_y;
                lvl = m_goomba_type;
                if (m_target_horz_speed == s_walk_speed_by_type[lvl]) {
                    m_target_horz_speed = s_run_speed_by_type[lvl];
                }
                lvl = m_goomba_type;
                if (m_target_horz_speed != s_run_speed_by_type[lvl]) {
                    flag = 0;
                    m_speed.y = s_jump_speed_by_type[lvl];
                    m_horz_speed = 0;
                    m_target_horz_speed = s_run_speed_by_type[m_goomba_type];
                }
                if (m_with_mesh_clsn.just_hit_ground() != 0) {
                    landing_dust(1);
                }
            } else {
                if (dec_if_above0_short(reinterpret_cast<unsigned short*>(&m_wander_reroll_timer)) == 0) {
                    rnd = random_int_internal(&g_actor_rng.value);
                    m_wander_reroll_timer = ((rnd >> 0x1b) + KRB_WANDER_REROLL_MIN_FRAMES);
                    m_init_angle_y = (rnd >> 0x10);
                }
                m_target_horz_speed = 0;
            }
            if (flag != 0) {
                approach_linear(m_horz_speed, m_target_horz_speed, KRB_WALK_HORZ_ACCEL);
            }
        } else {
            m_init_angle_y = vec3_horz_angle(&m_pos, &target_pos);
            if (vec3_horz_dist(&m_pos, &target_pos) < FX32_CONST(50)) {
                m_target_horz_speed = king->m_goomba_target_speed >> 2;
            } else if (vec3_horz_dist(&m_pos, &target_pos) < FX32_CONST(100)) {
                m_target_horz_speed = king->m_goomba_target_speed >> 1;
            } else if (vec3_horz_dist(&m_pos, &target_pos) < FX32_CONST(150)) {
                m_target_horz_speed = king->m_goomba_target_speed;
            } else {
                s32 idx = m_goomba_type;
                s32 v = s_run_speed_by_type[idx];
                m_target_horz_speed = v + king->m_goomba_target_speed;
            }
            approach_asymptotic_min_step(
                    &m_horz_speed, m_target_horz_speed, FX32_CONST(0.5), FX32_CONST(16), KRB_MINION_SPEED_DIV
            );
        }
    }

    if (m_pos.y < m_home_pos.y - FX32_CONST(1000)) {
        mark_for_destruction();
    }

    if (king->m_state != KRB_KING_STATE_PLAYER_BEHIND)
        return;
    if (king->m_walk_speed == 0)
        m_free_roam_timer = KRB_UPDATE_MINION_WALK_FREE_ROAM_TIMER_FRAMES;
}

void daKrb_c::act_walk()
{
    if (m_goomba_type == daKrb_c::GOOMBA_KING_MINION)
        update_minion_walk();
    else
        update_walk();
    m_angle.y = m_prev_angle.y;
}

int daKrb_c::on_aimed_at_with_egg()
{
    if (is_actor_id(this, ACTOR_KURIBO))
        return FX32_CONST(65);
    if (is_actor_id(this, ACTOR_KURIBO_L))
        return FX32_CONST(150);
    return FX32_CONST(20);
}

void daKrb_c::on_turn_into_egg(daPly_c& player_ref)
{
    daPly_c* player = &player_ref;
    int b5;
    bool b4;

    if ((m_cap_id & KRB_CAP_ID_MASK) < KRB_NO_CAP || m_reward_type == REWARD_SILVER_STAR_IF_CURRENT) {
        m_pos.x = m_home_pos.x;
        m_pos.y = m_home_pos.y;
        m_pos.z = m_home_pos.z;
        respawn_if_has_cap();
    }

    if (on_yoshi_try_eat() == YOSHI_EAT_HOLD) {
        if (player->is_collecting_cap()) {
            if (m_coin_type == COIN_PLAIN)
                give_player_coins(*player, 1, 0);
            pay_out_reward();
        } else {
            b5 = 0;
            b4 = b5;
            if (m_coin_type == COIN_PLAIN)
                b5 = 1;
            if (m_reward_type == REWARD_SILVER_STAR) {
                untrack_star(m_star_tracked);
                b4 = 1;
                dActor_c::spawn(ACTOR_STARBASE, KRB_STAR_PARAM_MARKER, m_home_pos, 0, m_area_id, -1);
                create_param = get_param1() & KRB_PARAM1_PARAM_MASK;
            } else if (m_reward_type == REWARD_SILVER_STAR_IF_CURRENT) {
                if (mStarID == g_vs_star_spawn_order[g_num_vs_stars_collected]) {
                    untrack_star(m_star_tracked);
                    m_reward_type = REWARD_SPENT;
                    b4 = 1;
                }
            }
            player->register_egg_coin_count(b5, b4, 0);
        }
    } else if (on_yoshi_try_eat() == YOSHI_EAT_SWALLOW) {
        if (m_coin_type == COIN_PLAIN)
            give_player_coins(*player, 1, 0);
    }

    remove_self();
}

int daKrb_c::cleanup_resources()
{
    int i;
    if (m_goomba_type == GOOMBA_LARGE)
        unload_blue_coin_model();
    g_kuribo_model_model_file.release();
    for (i = 0; i < KRB_NUM_KURIBO_ANIMATION_FILES; ++i)
        s_kuribo_animation_files[i]->release();
    if ((unsigned char)(m_reward_type + 0xff) <= 1)
        unload_silver_star_and_number();
    unload_cap_model();
    if (m_goomba_type == GOOMBA_KING_MINION) {
        unsigned int id = m_target_unique_id;
        if (id != 0) {
            daKuriKing_c* a = (daKuriKing_c*)dActor_c::find_with_id(id);
            if (a != 0) {
                unsigned char* p = (&a->m_spawned_count);
                *p = *p - 1;
            }
        }
    }
    return 1;
}

void daKrb_c::on_pending_destroy()
{ }

int daKrb_c::render()
{
    int locked = (m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
    if (locked || m_is_dormant != 0)
        return 1;

    FxVec3 backup = m_scale;

    if (m_death_state == DEATH_STOMPED) {
        m_scale.x = FX_MUL(m_scale.x, s_scale_by_type[m_goomba_type]);
        m_scale.y = FX_MUL(m_scale.y, s_scale_by_type[m_goomba_type]);
        m_scale.z = FX_MUL(m_scale.z, s_scale_by_type[m_goomba_type]);
    }

    m_anm_model.render(&m_scale);

    m_scale = backup;
    m_material_changer.refresh_frame(m_anm_model.data);
    render_cap_model(0);
    return 1;
}

int daKrb_c::behavior()
{
    FxVec3 v1;
    FxVec3 v2;
    int r;
    int st;

    track_silver_star();
    update_chase_radius();
    r = get_cap_state();
    if (r == 0)
        return 1;
    if (r == 1) {
        m_flags |= KRB_FLAGS_BASE;
        poof_dust();
    }
    if (m_goomba_type != GOOMBA_KING_MINION && m_state != STATE_TUMBLE && m_eaten_by_yoshi == 0
        && m_death_state == DEATH_NONE && is_too_far_away_from_player(FX32_CONST(1500)) != 0) {
        refresh_cap_ownership();
        return 1;
    }

    if (m_death_state != DEATH_NONE) {
        r = update_kill_by_invincible_char(m_with_mesh_clsn, m_anm_model, KRB_KILL_MODE);
        if (r != 0) {
            if (r == KRB_KILL_RELEASES_CAP) {
                remove_self();
                v1.x = 0;
                v1.y = FX32_CONST(108);
                v1.z = 0;
                release_cap(v1);
                m_pos.x = m_home_pos.x;
                m_pos.y = m_home_pos.y;
                m_pos.z = m_home_pos.z;
                m_angle.x = 0;
                m_angle.y = 0;
                m_angle.z = 0;
                respawn_if_has_cap();
                pay_out_reward();
            }
            return 1;
        }
        if (update_death_state() == 0)
            update_pose();
        return 1;
    }

    if (update_yoshi_eat_and_hit() != 0)
        return 1;

    if (m_state >= STATE_TUMBLE
        || (m_goomba_type == GOOMBA_KING_MINION
            && (int)m_anm_model.file == (int)g_kuribo_wait_animation_file.file_ptr)) {
        m_anm_model.speed = FX32_ONE;
    } else {
        int v = FX_Div(m_horz_speed, m_scale.x * 2);
        if (v > FX32_CONST(3))
            v = FX32_CONST(3);
        m_anm_model.speed = v;
    }

    make_vanish_luigi_work(md_cc_ac_c);

    if (m_state != STATE_JUMP) {
        play_footstep_sound();
        (&m_anm_model)->advance();
    }

    st = m_state;
    (this->*s_krb_states[st])();

    {
        u16* hp = (&m_state_timer);
        *hp += 1;
        if (st != m_state)
            *hp = 0;
    }

    react_to_collision();

    if (m_cap_id < KRB_NO_CAP)
        update_pos(0);
    else
        update_pos(&md_cc_ac_c);

    if (m_death_state == DEATH_NONE && m_state != STATE_JUMP && m_state != STATE_TUMBLE) {
        if (is_going_off_cliff(m_with_mesh_clsn, FX32_CONST(50), KRB_CLIFF_ANGLE_LIMIT, 0, 1, FX32_CONST(50))
            != 0) {
            m_pos.x = m_safe_pos.x;
            m_pos.y = m_safe_pos.y;
            m_pos.z = m_safe_pos.z;
        } else {
            m_safe_pos.x = m_pos.x;
            m_safe_pos.y = m_pos.y;
            m_safe_pos.z = m_pos.z;
        }
    }

    {
        int lvl = m_goomba_type;
        if (lvl == GOOMBA_SMALL) {
            update_wm_clsn(m_with_mesh_clsn, 0);
        } else if (g_current_sublevel == SUBLEVEL_BOMBHEI_MAP || g_current_sublevel == SUBLEVEL_CLOCK_TOWER) {
            if (m_target_horz_speed == s_walk_speed_by_type[lvl] && m_death_state != DEATH_HIT_20000)
                update_wm_clsn(m_with_mesh_clsn, KRB_WMCLSN_FAST);
            else
                update_wm_clsn(m_with_mesh_clsn, KRB_WMCLSN_NORMAL);
        } else {
            update_wm_clsn(m_with_mesh_clsn, KRB_WMCLSN_NORMAL);
        }
    }

    check_ground_surface();
    (&md_cc_ac_c)->clear();
    if (m_death_state == DEATH_NONE)
        (&md_cc_ac_c)->refresh_frame();
    update_pose();
    check_hazard_below();

    if (m_state == STATE_WALK && !is_off_screen(this)) {
        if (vec3_dist(&m_pos, &m_stuck_check_pos) < FX32_CONST(10)) {
            m_stuck_timer += 1;
            if (m_cap_id < KRB_NO_CAP && m_stuck_timer == KRB_UPDATE_WALK_STUCK_TIMER_FRAMES_LIMIT) {
                begin_jump();
                m_unstick_timer = KRB_BEHAVIOR_UNSTICK_TIMER_FRAMES;
            }
            if (m_stuck_timer >= KRB_STUCK_PAYOUT_FRAMES
                && m_unstick_timer == KRB_BEHAVIOR_UNSTICK_TIMER_FRAMES_LIMIT) {
                pay_out_reward();
                spawn_coin();
                remove_self();
                v2.x = 0;
                v2.y = FX32_CONST(108);
                v2.z = 0;
                release_cap(v2);
                m_pos.x = m_home_pos.x;
                m_pos.y = m_home_pos.y;
                m_pos.z = m_home_pos.z;
                respawn_if_has_cap();
                return 1;
            }
        } else {
            m_stuck_timer = 0;
            m_stuck_check_pos.x = m_pos.x;
            m_stuck_check_pos.y = m_pos.y;
            m_stuck_check_pos.z = m_pos.z;
        }
    } else if (m_unstick_timer == 0) {
        m_stuck_timer = 0;
    }
    return 1;
}

int daKrb_c::init_resources()
{
    int i;

    m_reward_type = (create_param >> KRB_REWARD_TYPE_PARAM_SHIFT) & KRB_REWARD_TYPE_PARAM_MASK;
    m_star_tracked = -1;
    m_had_bank1_cap = (create_param >> KRB_HAD_BANK1_CAP_PARAM_SHIFT) & KRB_HAD_BANK1_CAP_PARAM_MASK;
    mStarID = (create_param >> KRB_STAR_ID_PARAM_SHIFT) & KRB_STAR_ID_PARAM_MASK;

    if (m_reward_type == REWARD_SILVER_STAR) {
        m_star_tracked = track_star(mStarID, 1);
        load_silver_star_and_number();
    } else if (m_reward_type == REWARD_SILVER_STAR_IF_CURRENT) {
        load_silver_star_and_number();
    }

    dExtSimpleModel_c::load_file(g_kuribo_model_model_file);
    for (i = 0; i < KRB_NUM_KURIBO_ANIMATION_FILES; i++)
        dExtFrameCtrl_c::load_file(*s_kuribo_animation_files[i]);

    add_cap((unsigned char)(create_param & KRB_CAP_ID_MASK));

    if ((m_cap_id & KRB_CAP_ID_MASK) < KRB_NO_CAP)
        create_param = get_param1() & KRB_PARAM1_2_PARAM_MASK;

    if (destroy_if_cap_not_needed() == 0)
        return 0;

    if ((&m_anm_model)->set_file((BMDFile*)(g_kuribo_model_model_file.file_ptr), 1, -1) == 0)
        return 0;

    if (m_shadow_model.init_cylinder() == 0)
        return 0;

    dExtAnmMaterial_c::prepare(
            *(BMDFile*)g_kuribo_model_model_file.file_ptr, s_kuribo_tumble_material_animation
    );
    m_material_changer.set_file(s_kuribo_tumble_material_animation, ANIM_PLAY_ONCE, FX32_ONE, 0);

    m_coin_type = COIN_PLAIN;

    {
        if (is_actor_id(this, ACTOR_KURIBO_S)) {
            m_goomba_type = GOOMBA_SMALL;
        } else {
            if (is_actor_id(this, ACTOR_KURIBO)) {
                if (create_param == KURIBO_PARAM_KING_MINION_NO_COIN
                    || create_param == KURIBO_PARAM_KING_MINION) {
                    m_goomba_type = GOOMBA_KING_MINION;
                    m_flags &= ~MFLAG_CLIP_RENDER;
                    if (create_param == KURIBO_PARAM_KING_MINION_NO_COIN)
                        m_coin_type = COIN_NONE;
                } else {
                    m_goomba_type = GOOMBA_NORMAL;
                }
            } else {
                m_goomba_type = GOOMBA_LARGE;
                load_blue_coin_model();
            }
        }
    }

    {
        int scale = s_scale_by_type[m_goomba_type];
        m_scale.x = scale;
        m_scale.y = scale;
        m_scale.z = scale;
    }
    md_cc_ac_c.init(
            this,
            m_scale.x * KRB_CLSN_UNITS_PER_SCALE,
            s_hit_height_by_type[m_goomba_type],
            DCC_ENEMY,
            KRB_VULN_FLAGS
    );

    if (m_goomba_type == GOOMBA_LARGE)
        md_cc_ac_c.vuln_flags &= ~HIT_BY_YOSHI_TONGUE;

    m_with_mesh_clsn.init(
            this, m_scale.x * KRB_CLSN_UNITS_PER_SCALE, m_scale.x * KRB_CLSN_UNITS_PER_SCALE, 0, 0
    );
    m_with_mesh_clsn.start_detecting_water();

    m_move_flags = 0;
    m_state = STATE_WALK;
    m_death_state = DEATH_NONE;
    m_closest_player = 0;
    m_dist_to_player = KRB_DIST_NONE;
    m_init_angle_y = m_prev_angle.y;
    m_target_horz_speed = s_walk_speed_by_type[m_goomba_type];
    m_heading_hold_timer = 0;
    m_target_unique_id = 0;
    m_wander_reroll_timer = 0;
    m_stuck_timer = 0;
    m_stuck_check_pos.x = m_pos.x;
    m_stuck_check_pos.y = m_pos.y;
    m_stuck_check_pos.z = m_pos.z;
    m_unstick_timer = 0;
    update_chase_radius();

    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_vert_accel = s_gravity_by_type[m_goomba_type];
    m_terminal_velocity = -FX32_CONST(50);
    m_anm_model.set_anim((BCAFile*)g_kuribo_walk_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);

    m_bounce_count = 0;
    m_saved_param = create_param;
    return 1;
}

int daKrb_c::on_yoshi_try_eat()
{
    if (is_actor_id(this, ACTOR_KURIBO))
        return YOSHI_EAT_HOLD;
    if (is_actor_id(this, ACTOR_KURIBO_S))
        return YOSHI_EAT_SWALLOW;
    return YOSHI_EAT_NONE;
}

daKrb_c* da_krb_c_class_init_kuribo_l()
{
    return new daKrb_c();
}

daKrb_c* da_krb_c_class_init_kuribo_s()
{
    return new daKrb_c();
}

daKrb_c* da_krb_c_class_init_kuribo()
{
    return new daKrb_c();
}

SpawnInfo<daKrb_c> g_profile_kuribo = {
    da_krb_c_class_init_kuribo, 0x00c8, 0x0018, 0x10000006, 0x00032000, 0x00046000, 0x01000000, 0x01000000,
};

SpawnInfo<daKrb_c> g_profile_kuribo_s = {
    da_krb_c_class_init_kuribo_s, 0x00c9, 0x0019, 0x10000006, 0x00032000, 0x00046000, 0x006a4000, 0x00800000,
};

SpawnInfo<daKrb_c> g_profile_kuribo_l = {
    da_krb_c_class_init_kuribo_l, 0x00ca, 0x001a, 0x10000006, 0x00064000, 0x000c8000, 0x01000000, 0x01000000,
};

ModelFileRef g_kuribo_model_model_file(ASSET_KURIBO_MODEL_BMD);
ModelFileRef g_kuribo_low_model_model_file(ASSET_KURIBO__LOW_MODEL_BMD);
AnimationFileRef g_kuribo_walk_animation_file(ASSET_KURIBO_WALK_BCA);
AnimationFileRef g_kuribo_rolling_animation_file(ASSET_KURIBO_ROLLING_BCA);
AnimationFileRef g_kuribo_stretch_animation_file(ASSET_KURIBO_STRETCH_BCA);
AnimationFileRef g_kuribo_unbalance_animation_file(ASSET_KURIBO_UNBALANCE_BCA);
AnimationFileRef g_kuribo_recover_animation_file(ASSET_KURIBO_RECOVER_BCA);
AnimationFileRef g_kuribo_wait_animation_file(ASSET_KURIBO_WAIT_BCA);
AnimationFileRef g_kuribo_run_animation_file(ASSET_KURIBO_RUN_BCA);

state_handler s_krb_states[5] = {
    &daKrb_c::act_walk,   &daKrb_c::act_attacked_mario, &daKrb_c::act_jump,
    &daKrb_c::act_tumble, &daKrb_c::act_pause,
};

SharedFileRef* const s_kuribo_animation_files[7] = {
    &g_kuribo_walk_animation_file,      &g_kuribo_rolling_animation_file, &g_kuribo_stretch_animation_file,
    &g_kuribo_unbalance_animation_file, &g_kuribo_recover_animation_file, &g_kuribo_wait_animation_file,
    &g_kuribo_run_animation_file,
};

char s_kuribo_material_name[12] = "kuribo_all";
extern const u8 s_kuribo_tumble_material_keys[4] = { 0x1f, 0x10, 0x00, 0x00 };
extern const u8 s_kuribo_eaten_material_keys[20] = {
    0x00, 0x03, 0x0c, 0x16, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
    0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x10, 0x00, 0x00,
};
extern const BmaMaterialRecord s_kuribo_eaten_material_record = {
    0xffff,
    0,
    (char*)s_kuribo_material_name,
    {
            { 1, 1, 0 },
            { 1, 0, 4 },
            { 1, 0, 4 },
            { 1, 0, 0x11 },
            { 1, 0, 0x11 },
            { 1, 0, 0x11 },
            { 1, 0, 0 },
            { 1, 0, 0 },
            { 1, 0, 0 },
            { 1, 0, 0 },
            { 1, 0, 0 },
            { 1, 0, 0 },
            { 1, 0, 4 },
    },
};
extern const BmaMaterialRecord s_kuribo_tumble_material_record = {
    0xffff,
    0,
    (char*)s_kuribo_material_name,
    {
            { 1, 0, 0 },
            { 1, 0, 0 },
            { 1, 0, 0 },
            { 1, 0, 1 },
            { 1, 0, 1 },
            { 1, 0, 1 },
            { 1, 0, 2 },
            { 1, 0, 2 },
            { 1, 0, 2 },
            { 1, 0, 2 },
            { 1, 0, 2 },
            { 1, 0, 2 },
            { 1, 0, 0 },
    },
};
BMAFile s_kuribo_eaten_material_animation = {
    0x11, 0, (u8*)s_kuribo_eaten_material_keys, 1, 0, (BmaMaterialRecord*)&s_kuribo_eaten_material_record,
};
BMAFile s_kuribo_tumble_material_animation = {
    0x2, 0, (u8*)s_kuribo_tumble_material_keys, 1, 0, (BmaMaterialRecord*)&s_kuribo_tumble_material_record,
};

extern const u8 s_hurt_damage_by_type[4] = { 0, 1, 2, 1 };
extern const int s_hit_height_by_type[4] = { 0x28000, 0x64000, 0xe0000, 0x64000 };
extern const int s_death_sound_by_type[4] = { 0x110, 0xd6, 0x111, 0xd6 };
extern const int s_walk_speed_by_type[4] = { 0xaaa, 0x2000, 0x4aaa, 0x6000 };
extern const int s_gravity_by_type[4] = { -0xaaa, -0x2000, -0x4aaa, -0x2000 };
extern const int s_jump_speed_by_type[4] = { 0x8000, 0x10000, 0x20000, 0x10000 };
extern const int s_scale_by_type[4] = { 0x555, 0x1000, 0x2555, 0x1000 };
extern const int s_run_speed_by_type[4] = { 0xa800, 0x15000, 0x15000, 0x15000 };
