#pragma defer_codegen off

#include "game/actors/item/yoshi_egg.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "game/game_common.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/actor/game_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox.h"
#include "audio/sound_player.h"
#include "game/actors/item/power_star.h"
#include "game/actors/enemy/whomp.h"
#include "game/actors/enemy/thwomp.h"
#include "engine/math/approach.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_matrix43.h"
#include "audio/sound_ids.h"

#define YEGG_NUM_TARGETS 5
#define YEGG_COIN_COUNT_SHIFT 2
#define YEGG_COIN_COUNT_MASK 0xf
#define YEGG_VARIANT_MASK 3
#define YEGG_TARGET_FLAG 0x10000000
#define YEGG_SHADOW_ALPHA 15
#define YEGG_ALPHA_FULL 0x1f
#define YEGG_FAINT_PLAYER_OPACITY 0xa
#define YEGG_STALL_FRAMES 15
#define YEGG_ROLL_PER_SPEED 0xe39
#define YEGG_MAX_ROLL_SPEED FX32_CONST(32)
#define YEGG_NO_PREV_ANGLE 0xff
#define YEGG_COIN_SPAWN_BEHAVIOR 2
#define YEGG_COIN_SPEED_BASE_PERCENT 100
#define YEGG_COIN_SPEED_SPREAD_PERCENT 50
#define YEGG_HOLD_MIN_STEP FX32_CONST(1000)
#define YEGG_HOLD_STEP 4
#define YEGG_ANGLE_EASE_DIVISOR 8
#define YEGG_TILT_DIVISOR 4
#define YEGG_ANIM_SPEED_MASK 0x3f
#define YEGG_CARRY_OFFSET_X 0x3f
#define YEGG_CARRY_OFFSET_Y 9
#define YEGG_CARRY_OFFSET_Z 0xb
#define YEGG_CARRY_ROT_Z 0xffffb60b
#define YEGG_CARRY_ROT_X 0xfffff3e9
#define YEGG_CARRY_ROT_Y 0xffffd6c1
#define YEGG_SILVER_STAR_PARAM 0x10
#define YEGG_PLAYER_ATTACK_MASK (DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | 0x800 | DCC_EGG | DCC_EXPLOSION | 0x20000)
#define YEGG_LARGE_VARIANT 2
#define MFLAG_OFF_SCREEN 0x8
#define MFLAG_YOSHI_MOUTH_B 0x40000

struct dBgPi;

enum {
    ACTOR_DOSUN = 0xa1,
    ACTOR_BATAN = 0xa4,
    ACTOR_BATANKING = 0xa5,
    ACTOR_SILVER_STAR = 0xb3,
    ACTOR_BOMBKING = 0xbd,
    ACTOR_HOLHEI = 0xbe,
    ACTOR_PLAYER = 0xbf,
    ACTOR_KURIKING = 0xc6,
    ACTOR_KURIBO_L = 0xca,
    ACTOR_WANWAN = 0xdb,
    ACTOR_BLUE_COIN = 0x122,
    ACTOR_WANWAN2 = 0x151
};

typedef void (daYegg_c::*PMF)();
struct Entry {
    PMF pmf[2];
};
extern Entry s_yegg_states[];

extern "C" {
extern AnimationFileRef g_y_egg_run_animation_file;
extern AnimationFileRef g_y_egg_wait_animation_file;
extern const s16 s_egg_wobble_directions[];

extern int d_bg_ch_actr_is_on_ceiling(dBgCh_Actr* clsn);
extern ModelFileRef g_yoshi_egg_model_file;
extern ModelFileRef g_yoshi_cube_egg_model_file;
extern SharedFileRef* const s_egg_model_files[2];
}

daYegg_c::~daYegg_c()
{ }

static inline int is_flag_set(dActor_c* actor, u32 bit)
{
    return (actor->m_flags & bit) != 0;
}

static inline int is_off_screen(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_OFF_SCREEN) != 0;
}

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
}

int daYegg_c::has_star_payout()
{
    return ((m_param_high >> 7) & 1) != 0;
}

int daYegg_c::has_blue_coin_payout()
{
    return ((m_param_high >> 6) & 1) != 0;
}

unsigned char daYegg_c::get_coin_payout_count()
{
    return (m_param_high >> YEGG_COIN_COUNT_SHIFT) & YEGG_COIN_COUNT_MASK;
}

int daYegg_c::is_even_param_variant()
{
    return (((m_param_high & YEGG_VARIANT_MASK) - 1) & 1) != 0;
}

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

void daYegg_c::handle_wall_hit(int arg)
{
    struct dBgPi* cr;
    struct dActor_c* actor;

    cr = ((dBgCh_Actr*)arg)->get_sphere_result();
    if (cr->get_clsn_id() == -1)
        return;

    actor = dActor_c::find_with_id(cr->get_clsn_id());
    if (actor == 0)
        return;

    if (is_actor_id(actor, ACTOR_DOSUN)) {
        ((daDsn_c*)actor)->m_triggered = 1;
        return;
    }
    if (!is_actor_id(actor, ACTOR_BATAN) && !is_actor_id(actor, ACTOR_BATANKING))
        return;
    ((daBtn_c*)actor)->on_hit_by_egg(this);
}

void daYegg_c::pay_out()
{
    unsigned int idx = m_payout_idx;
    unsigned int n;
    struct FxVec3 vec;
    if (idx >= YEGG_NUM_TARGETS)
        return;
    if (m_payout_done[idx] != 0)
        return;
    n = get_coin_payout_count();
    {
        int tx = m_pos.x;
        int tz = m_pos.z;
        int ty = m_pos.y + FX32_CONST(40);
        vec.x = tx;
        vec.y = ty;
        vec.z = tz;
    }
    if (n != 0) {
        struct FxVec3 v2;
        v2.x = vec.x;
        v2.y = vec.y;
        v2.z = vec.z;
        spawn_coins(v2, n, FX32_CONST(2), 0);
    }
    if (has_blue_coin_payout()) {
        struct FxVec3 v3;
        v3.x = vec.x;
        v3.y = vec.y;
        v3.z = vec.z;
        spawn_blue_coins(&v3, 1, FX32_CONST(2), 0);
    }
    m_payout_done[m_payout_idx] = 1;
}

void daYegg_c::spawn_blue_coins(const FxVec3* b, int count, int sl, short heading)
{
    unsigned int r;
    int zero;
    dActor_c* coin;
    int rv;
    int prev;
    int i;
    prev = YEGG_NO_PREV_ANGLE;
    if (count > 1) {
        if (sl < FX32_CONST(4.0))
            sl = FX32_CONST(4.0);
    }
    i = 0;
    if (count <= 0)
        return;
    zero = i;
    do {
        coin = dActor_c::spawn(ACTOR_BLUE_COIN, YEGG_COIN_SPAWN_BEHAVIOR, *b, 0, m_area_id, -1);
        if (coin != 0) {
            do {
                rv = (int)(((unsigned int)random_int_internal(&g_actor_rng.value) >> 16) << 27) >> 16;
            } while (rv == prev);
            r = random_int_internal(&g_actor_rng.value);
            r = r >> 16;
            coin->m_prev_angle.x = zero;
            sl = sl * ((r % YEGG_COIN_SPEED_SPREAD_PERCENT) + YEGG_COIN_SPEED_BASE_PERCENT)
                    / YEGG_COIN_SPEED_BASE_PERCENT;
            prev = rv;
            coin->m_prev_angle.y = heading + rv;
            coin->m_prev_angle.z = zero;
            coin->m_horz_speed = sl;
        }
        i++;
    } while (i < count);
}

void daYegg_c::execute_drop()
{
    update_pos(&md_cc_ac_c);
    if (m_with_mesh_clsn.is_on_ground())
        this->burst_and_pay_out();
    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
    md_cc_ac_c.clear();
}

void daYegg_c::enter_drop()
{
    m_anm_model.set_anim((BCAFile*)g_y_egg_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_horz_speed = 0;
    m_vert_accel = -FX32_CONST(2);
}

void daYegg_c::execute_wobble()
{
    if (m_wobbling != 0) {
        approach_linear2(m_angle.x, 0, DEG(5.625));
        approach_linear2(m_angle.z, 0, DEG(5.625));
        if (m_angle.x == 0) {
            if (m_angle.y == 0)
                m_wobbling = 0;
        }
    } else {
        unsigned char a, b;
        if (m_player->get_egg_wobble(&a, &b)) {
            unsigned char ip;
            a = a * 2;
            ip = a;
            m_angle.x = b * s_egg_wobble_directions[ip];
            m_angle.z = b * s_egg_wobble_directions[ip + 1];
            m_wobbling = 1;
        }
    }
    if (!m_player->is_inside_egg())
        mark_for_destruction();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    if (!m_with_mesh_clsn.is_on_ground())
        update_pos(&md_cc_ac_c);
    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
}

void daYegg_c::enter_wobble()
{
    m_horz_speed = 0;
    m_anm_model.set_anim((BCAFile*)g_y_egg_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
}

void daYegg_c::seek_straight()
{
    dActor_c* o;
    u32 id;
    s32 flag;
    s32 b;
    u32 flags;
    s32 onwall;
    Vector316f rot;

    id = mTargetId;
    o = 0;
    if (id != 0)
        o = dActor_c::find_with_id(id);
    if (o != 0) {
        b = ((o->m_flags & YEGG_TARGET_FLAG) != 0);
        if (b == 0) {
            pay_out();
            this->change_yegg_state(da_yegg_state_seek);
            return;
        }
    }
    flags = m_flags;
    flag = 0;
    b = ((flags & da_yegg_flag_attached) != 0);
    if (b == 0) {
        b = ((flags & da_yegg_flag_dropped) != 0);
        if (b != 0) {
            this->change_yegg_state(da_yegg_state_drop);
        } else {
            b = ((flags & da_yegg_flag_flying) != 0);
            if (b != 0) {
                FxVec3 pos(m_pos.x, m_pos.y + FX32_CONST(40), m_pos.z);
                rot.x = FX_SinIdx((u16)m_angle.y >> 4);
                rot.y = 0;
                rot.z = FX_CosIdx((u16)m_angle.y >> 4);
                m_particle_handle = ParticleFx::EffectSystem::New(
                        m_particle_handle, PTCL_YOSHI_EGG_TRAIL, pos.x, pos.y, pos.z, &rot, 0
                );
                m_sound_handle = Audio::play_long(
                        m_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_BOXSLIDE_S, m_cam_space_pos, 0
                );
                flag = 1;
                update_tilt();
                if (handle_cylinder_hit() != 0)
                    return;
                onwall = m_with_mesh_clsn.is_on_wall();
                if ((onwall | d_bg_ch_actr_is_on_ceiling(&m_with_mesh_clsn)) != 0) {
                    this->burst_and_pay_out();
                    return;
                }
            }
        }
    }
    if (is_stalled() != 0) {
        this->burst_and_pay_out();
        return;
    }
    md_cc_ac_c.clear();
    if (flag == 1)
        md_cc_ac_c.refresh_frame();
    update_pos(&md_cc_ac_c);
    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
}

void daYegg_c::seek_homing()
{
    dActor_c* o;
    s32 flag;
    s32 b;
    u32 flags;

    o = 0;
    if (mTargetId != 0)
        o = dActor_c::find_with_id(mTargetId);
    if (o != 0) {
        b = ((o->m_flags & YEGG_TARGET_FLAG) != 0);
        if (b == 0) {
            this->change_yegg_state(da_yegg_state_seek);
            return;
        }
    }
    if (mTargetId != 0 && o == 0) {
        this->change_yegg_state(da_yegg_state_seek);
        return;
    }
    flags = m_flags;
    flag = 0;
    b = ((flags & da_yegg_flag_attached) != 0);
    if (b == 0) {
        b = ((flags & da_yegg_flag_dropped) != 0);
        if (b != 0) {
            this->change_yegg_state(da_yegg_state_drop);
        } else {
            b = ((flags & da_yegg_flag_flying) != 0);
            if (b != 0) {
                if (m_with_mesh_clsn.hit_anything() != 0) {
                    handle_wall_hit((int)&m_with_mesh_clsn);
                    this->burst_and_pay_out();
                    return;
                }
                if (o != 0) {
                    FxVec3 aim_pos = o->on_aimed_at_with_egg_return_vec();
                    if (approach_linear(m_pos, aim_pos, m_horz_speed) != 0) {
                        switch (o->actor_id_value) {
                            case ACTOR_BOMBKING:
                            case ACTOR_HOLHEI:
                            case ACTOR_KURIKING:
                            case ACTOR_KURIBO_L:
                            case ACTOR_WANWAN:
                            case ACTOR_WANWAN2:
                                this->burst_and_pay_out();
                                return;
                            default:
                                pay_out();
                                this->change_yegg_state(da_yegg_state_seek);
                                return;
                        }
                    }
                    m_angle.y = vec3_horz_angle(&m_pos, &aim_pos);
                }
                ParticleFx::running_sliding_dust_at(m_pos.x, m_pos.y, m_pos.z);
                flag = 1;
                if (handle_cylinder_hit() != 0)
                    return;
            }
        }
    }
    if (is_stalled() != 0) {
        this->burst_and_pay_out();
        return;
    }
    md_cc_ac_c.clear();
    if (flag == 1)
        md_cc_ac_c.refresh_frame();
    if (o == 0)
        update_pos(&md_cc_ac_c);
    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
}

void daYegg_c::execute_seek()
{
    if (is_even_param_variant())
        seek_straight();
    else
        seek_homing();
}

void daYegg_c::enter_seek()
{
    dActor_c* target;
    mTargetId = 0;
    m_anm_model.set_anim((BCAFile*)g_y_egg_run_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_horz_speed = FX32_CONST(100);
    if (!is_even_param_variant()) {
        m_vert_accel = 0;
        target = (dActor_c*)find_target(0, 0x7d0000);
        m_with_mesh_clsn.set_radius(FX32_CONST(42));
    } else {
        m_vert_accel = -FX32_CONST(10);
        target = (dActor_c*)find_target(0, 0xfa0000);
    }
    if (target) {
        m_angle.y = vec3_horz_angle(&m_pos, &target->m_pos);
    } else {
        if (m_targeted_count) {
            if (!is_even_param_variant())
                this->burst_and_pay_out();
        }
    }
    md_cc_ac_c.init(this, FX32_CONST(100), FX32_CONST(200), DCC_EGG | DCC_ENEMY, 0);
    m_prev_angle.y = m_angle.y;
}

void daYegg_c::execute_follow_player()
{
    FxVec3 input, output;
    daPly_c* com;
    const FxVec3* p;
    FxVec3 t1, t2;
    FxVec3 v1, v2;
    FxVec3 sum_a, sum_b, sum_c;

    com = m_player;
    m_hold_offset_z = -FX32_CONST(104);
    p = &com->m_speed;
    m_speed.x = p->x;
    m_speed.y = p->y;
    m_speed.z = p->z;
    m_horz_speed = com->m_horz_speed;

    if (dec_if_above0_byte(&m_hold_freeze_timer) == 0) {
        input.x = 0;
        input.y = 0;
        input.z = 0;
        output.x = 0;
        output.y = 0;
        output.z = 0;
        input.z = m_hold_offset_z;

        matrix4_x3_from_rotation_zxy_ext(&g_scratch_mtx, m_eased_angle_x, m_eased_angle_y, m_eased_angle_z);
        MTX_MultVec43(&input, &g_scratch_mtx, &output);

        if (m_player->m_climb_clsn != 0 || (m_player)->is_hanging_from_ceiling() != 0
            || m_player->is_hanging_from_ledge() != 0) {
            if (m_with_mesh_clsn.is_on_ground() != 0) {
                m_goal_angle_x = m_player->m_angle.x;
                m_goal_angle_z = m_player->m_angle.z;
                {
                    const FxVec3& a = com->m_prev_pos;
                    const FxVec3& b = com->m_pos;
                    t1 = a;
                    t2 = b;
                }
                vec3_add(&sum_a, &com->m_pos, &output);
                m_hold_target.x = sum_a.x;
                m_hold_target.y = sum_a.y;
                m_hold_target.z = sum_a.z;
            } else {
                m_goal_angle_x = -DEG(90);
                m_goal_angle_z = 0;
                vec3_add(&sum_b, &com->m_pos, &output);
                m_hold_target.x = sum_b.x;
                m_hold_target.y = sum_b.y;
                m_hold_target.z = sum_b.z;
            }
        } else {
            m_goal_angle_x = com->m_angle.x;
            m_goal_angle_z = com->m_angle.z;
            {
                const FxVec3& a = com->m_prev_pos;
                const FxVec3& b = com->m_pos;
                v1 = a;
                v2 = b;
            }
            if (vec3_horz_dist(&v1, &v2) >= FX32_CONST(5)) {
                m_goal_angle_y = vec3_horz_angle(&v1, &v2);
            }
            vec3_add(&sum_c, &com->m_pos, &output);
            m_hold_target.x = sum_c.x;
            m_hold_target.y = sum_c.y;
            m_hold_target.z = sum_c.z;
        }
        m_hold_freeze_timer = 0;
    }

    {
        int fd = FX_Div(FX32_ONE, FX32_CONST(3));
        approach_asymptotic_min_step(&m_pos.x, m_hold_target.x, fd, YEGG_HOLD_MIN_STEP, YEGG_HOLD_STEP);
        approach_asymptotic_min_step(&m_pos.y, m_hold_target.y, fd, YEGG_HOLD_MIN_STEP, YEGG_HOLD_STEP);
        approach_asymptotic_min_step(&m_pos.z, m_hold_target.z, fd, YEGG_HOLD_MIN_STEP, YEGG_HOLD_STEP);
    }

    approach_angle(&m_eased_angle_x, m_goal_angle_x, YEGG_ANGLE_EASE_DIVISOR, DEG(90), DEG(1.40625));
    approach_angle(&m_eased_angle_y, m_goal_angle_y, YEGG_ANGLE_EASE_DIVISOR, DEG(90), DEG(1.40625));
    approach_angle(&m_eased_angle_z, m_goal_angle_z, YEGG_ANGLE_EASE_DIVISOR, DEG(90), DEG(1.40625));

    m_angle.y = m_eased_angle_y;

    {
        int horz_speed = m_horz_speed;
        int t = horz_speed >> 5;
        if (t > FX32_ONE)
            t = FX32_ONE;
        if (t < 0)
            t = 0;
        t = (t + FX32_ONE) >> 8;
        unsigned char byte_val = t;
        int idx = byte_val & YEGG_ANIM_SPEED_MASK;
        int speed = idx << 8;
        if (m_player->m_is_airborne != 0)
            speed = 0;
        if (horz_speed != 0) {
            m_anm_model.set_anim((BCAFile*)g_y_egg_run_animation_file.file_ptr, ANIM_LOOP, speed, 0);
        } else {
            m_anm_model.set_anim((BCAFile*)g_y_egg_wait_animation_file.file_ptr, ANIM_LOOP, speed, 0);
        }
    }

    if (is_even_param_variant() == 0) {
        int speed_x = m_speed.x;
        if (speed_x < 0)
            speed_x = -speed_x;
        m_speed.x = speed_x;
        int speed_z = m_speed.z;
        if (speed_z < 0)
            speed_z = -speed_z;
        m_speed.z = speed_z;
        speed_x = m_speed.x;
        if (speed_x > YEGG_MAX_ROLL_SPEED) {
            speed_x = YEGG_MAX_ROLL_SPEED;
            m_speed.x = speed_x;
        }
        speed_x = m_speed.x;
        {
            int roll_x_units = FX_Div(speed_x, FX32_CONST(32));
            int roll_x = FX_MUL(roll_x_units, YEGG_ROLL_PER_SPEED);
            short roll_x_angle = (-roll_x);
            speed_z = m_speed.z;
            if (speed_z > YEGG_MAX_ROLL_SPEED) {
                speed_z = YEGG_MAX_ROLL_SPEED;
                m_speed.z = speed_z;
            }
            speed_z = m_speed.z;
            {
                int roll_z_units = FX_Div(speed_z, FX32_CONST(32));
                int roll_z = FX_MUL(roll_z_units, YEGG_ROLL_PER_SPEED);
                m_angle.x = roll_x_angle;
                m_angle.z = roll_z;
            }
        }
    } else {
        update_tilt();
    }

    md_cc_ac_c.clear();
    {
        int dist = vec3_dist(&m_pos, &com->m_pos);
        if (m_player->m_is_no_control != 0)
            return;
        if (dist >= FX32_CONST(400))
            return;
        d_bg_ch_actr_update_discrete_no_lava_veneer(&m_with_mesh_clsn);
    }
}

void daYegg_c::enter_follow_player()
{
    daPly_c* src;
    int* sp;
    short* m;
    src = m_player;
    sp = &src->m_pos.x;
    m_pos.x = sp[0];
    m_pos.y = sp[1];
    m_pos.z = sp[2];
    src = m_player;
    m_angle.y = src->m_angle.y;
    m_hold_target.x = m_pos.x;
    m_hold_target.y = m_pos.y;
    m_hold_target.z = m_pos.z;
    src = m_player;
    m = &src->m_angle.x;
    m_goal_angle_x = m[0];
    m_goal_angle_y = m[1];
    m_goal_angle_z = m[2];
    src = m_player;
    m = &src->m_angle.x;
    m_eased_angle_x = m[0];
    m_eased_angle_y = m[1];
    m_eased_angle_z = m[2];
}

void daYegg_c::change_yegg_state(int i)
{
    m_state = i;
    int j = m_state;
    (this->*s_yegg_states[j].pmf[0])();
}

void daYegg_c::run_state()
{
    int j = m_state;
    (this->*s_yegg_states[j].pmf[1])();
}

int daYegg_c::is_stalled()
{
    fx32 d = vec3_horz_dist(&m_last_pos, &m_pos);
    m_last_pos.x = m_pos.x;
    m_last_pos.y = m_pos.y;
    m_last_pos.z = m_pos.z;
    if (d < FX32_CONST(50)) {
        if (dec_if_above0_byte(&m_stall_timer) == 0)
            return 1;
    } else {
        m_stall_timer = YEGG_STALL_FRAMES;
    }
    return 0;
}

void daYegg_c::update_tilt()
{
    short e4 = 0;
    short e6 = 0;
    if (m_with_mesh_clsn.is_on_ground()) {
        struct FxVec3 n;
        dBgPi* fr = m_with_mesh_clsn.get_floor_result();
        fr->surface.copy_normal_to(n);
        e4 = get_pitch_along_heading(&n, m_angle.y);
        e6 = get_pitch_along_heading(&n, (m_angle.y - DEG(90)));
    } else {
        if (m_state == 0) {
            daPly_c* p = m_player;
            if (p != 0) {
                e4 = p->m_angle.x;
                e6 = p->m_angle.z;
            }
        }
    }
    update_angle(m_angle.x, e4, YEGG_TILT_DIVISOR, DEG(22.5));
    update_angle(m_angle.z, e6, YEGG_TILT_DIVISOR, DEG(22.5));
}

void daYegg_c::update_shadow()
{
    FxVec3 v;
    int height_above_ground;
    int shadow_radius;

    if (m_player->m_opacity < 1)
        return;

    v.x = m_pos.x;
    v.y = m_pos.y;
    v.z = m_pos.z;
    v.y += FX32_CONST(40);
    dBgCh_Gnd rg;
    rg.set_obj_and_pos(v, 0);
    shadow_radius = v.y;
    if (rg.detect_clsn())
        shadow_radius = rg.clsn_y;
    height_above_ground = m_pos.y - shadow_radius;
    if (height_above_ground <= FX32_CONST(1))
        height_above_ground = FX32_CONST(1);
    shadow_radius = FX32_CONST(80) - FX_MUL(height_above_ground, FX32_CONST(0.09375));
    if (shadow_radius < FX32_CONST(10))
        shadow_radius = FX32_CONST(10);
    matrix4_x3_from_rotation_y(&m_shadow_mtx, m_angle.y);
    m_shadow_mtx.t.x = m_pos.x >> 3;
    m_shadow_mtx.t.y = m_pos.y >> 3;
    m_shadow_mtx.t.z = m_pos.z >> 3;
    if (!is_in_yoshi_mouth(this) && m_player->m_climb_clsn == 0 && !(m_player)->is_hanging_from_ceiling()
        && !m_player->is_hanging_from_ledge()) {
        if (is_even_param_variant() == 0) {
            drop_shadow_rad_height(
                    m_shadow_model,
                    m_shadow_mtx,
                    shadow_radius,
                    height_above_ground + FX32_CONST(40),
                    YEGG_SHADOW_ALPHA
            );
        } else {
            drop_shadow_scale_xyz(
                    m_shadow_model,
                    m_shadow_mtx,
                    shadow_radius,
                    height_above_ground + FX32_CONST(40),
                    shadow_radius,
                    YEGG_SHADOW_ALPHA
            );
        }
    }
}

void daYegg_c::update_model_matrix()
{
    int on = (m_flags & da_yegg_flag_attached) != 0;
    if (on && m_player) {
        FxVec3 v(0, 0, 0);
        g_scratch_mtx = *m_player->m_carry_matrix;
        matrix4_x3_apply_in_place_to_translation(
                &g_scratch_mtx, YEGG_CARRY_OFFSET_X, YEGG_CARRY_OFFSET_Y, YEGG_CARRY_OFFSET_Z
        );
        matrix4_x3_apply_in_place_to_rotation_zxy_ext(
                &g_scratch_mtx, YEGG_CARRY_ROT_Z, YEGG_CARRY_ROT_X, YEGG_CARRY_ROT_Y
        );
        v.x = g_scratch_mtx.t.x;
        v.y = g_scratch_mtx.t.y;
        v.z = g_scratch_mtx.t.z;
        m_pos.x = v.x << 3;
        m_pos.y = v.y << 3;
        m_pos.z = v.z << 3;
        return;
    }
    matrix4_x3_from_translation(
            &g_scratch_mtx,
            FX_MUL(m_pos.x, FX32_CONST(0.125)),
            FX_MUL(m_pos.y + FX32_CONST(20), FX32_CONST(0.125)),
            FX_MUL(m_pos.z, FX32_CONST(0.125))
    );
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    m_anm_model.mat4x3 = g_scratch_mtx;
}

int daYegg_c::find_target(int unused_arg, int best)
{
    dActor_c* found;
    dActor_c* actor;
    int matched;

    struct StackPad {
        int a, b, c, d;
    };

    volatile struct StackPad stack_pad;
    struct StackPad* stack_pad_ptr = const_cast<struct StackPad*>(&stack_pad);

    if (m_targeted_count >= YEGG_NUM_TARGETS) {
        if (is_even_param_variant() == 0) {
            this->burst_and_pay_out();
        }
        return 0;
    }

    found = 0;
    for (actor = dActor_c::next_after(0); actor != 0; actor = dActor_c::next_after(actor)) {
        if (actor == this)
            continue;
        if (actor == (dActor_c*)m_player)
            continue;
        if (!is_flag_set(actor, YEGG_TARGET_FLAG))
            continue;
        if (is_off_screen(actor))
            continue;
        matched = 0;
        for (int i = 0; i < YEGG_NUM_TARGETS; i++) {
            int bv = m_targeted_ids[i];
            if (bv == actor->unique_id)
                matched = 1;
        }
        if (matched != 0)
            continue;
        if (is_even_param_variant() != 0) {
            if (actor->is_egg_homing_target() == 0)
                continue;
        }
        {
            int d = vec3_dist(&m_pos, &actor->m_pos);
            if (d < best) {
                best = d;
                found = actor;
            }
        }
    }
    if (found != 0) {
        int idx = m_targeted_count;
        m_targeted_ids[idx] = found->unique_id;
        mTargetId = found->unique_id;
        m_targeted_count += 1;
    }
    return (int)found;
}

void daYegg_c::burst_and_pay_out()
{
    struct FxVec3 pos;
    char* spawned;
    int xv, zv, yv, sy;

    if (m_burst_done != 0)
        return;

    pay_out();

    yv = m_pos.y;
    zv = m_pos.z;
    sy = yv + FX32_CONST(40);
    xv = m_pos.x;
    pos.x = xv;
    pos.y = sy;
    pos.z = zv;
    if (has_star_payout() != 0) {
        untrack_star(m_star_slot);

        spawned = (char*)dActor_c::spawn(
                ACTOR_SILVER_STAR, YEGG_SILVER_STAR_PARAM, pos, 0, m_player->m_area_id, -1
        );
        if (spawned != 0) {
            ((daStar_c*)spawned)->seek_new_marker(m_player, 1);
        }
    }

    ParticleFx::EffectSystem::new_simple(PTCL_YOSHI_EGG_BREAK_A, m_pos.x, m_pos.y, m_pos.z);
    ParticleFx::EffectSystem::new_simple(PTCL_YOSHI_EGG_BREAK_B, m_pos.x, m_pos.y, m_pos.z);
    ParticleFx::EffectSystem::new_simple(PTCL_YOSHI_EGG_BREAK_C, m_pos.x, m_pos.y, m_pos.z);
    ParticleFx::EffectSystem::new_simple(PTCL_YOSHI_EGG_BREAK_D, m_pos.x, m_pos.y, m_pos.z);
    mark_for_destruction();
    Audio::play_char_voice(0, NCS_SE_PT_YOSSY_EGG_BURST, m_cam_space_pos);

    m_burst_done = 1;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

int daYegg_c::handle_cylinder_hit()
{
    daPly_c* actor;
    struct dActor_c* other;
    u32 id;
    u32 flags;
    u16 type;

    id = md_cc_ac_c.other_owner;
    if (id != 0) {
        actor = static_cast<daPly_c*>(dActor_c::find_with_id(id));
        if (actor != 0 && actor != (struct dActor_c*)m_player) {
            {
                if (is_player_actor(actor)) {
                    flags = md_cc_ac_c.hit_flags;
                    if (flags & DCC_YOSHI_TONGUE) {
                        this->change_yegg_state(da_yegg_state_drop);
                        return 1;
                    }
                    if (!(flags & YEGG_PLAYER_ATTACK_MASK)) {
                        struct FxVec3 pos;
                        pos.x = m_pos.x;
                        pos.y = m_pos.y;
                        pos.z = m_pos.z;
                        actor->hurt(pos, 1, FX32_CONST(12), 1, 0, 1);
                    }
                }
            }

            type = actor->actor_id_value;
            switch (type) {
                case ACTOR_BOMBKING:
                case ACTOR_HOLHEI:
                case ACTOR_KURIKING:
                case ACTOR_KURIBO_L:
                case ACTOR_WANWAN:
                case ACTOR_WANWAN2:
                    this->burst_and_pay_out();
                    return 1;
            }

            other = 0;
            id = mTargetId;
            if (id != 0) {
                other = dActor_c::find_with_id(id);
            }
            if (other == actor) {
                pay_out();
                this->change_yegg_state(da_yegg_state_seek);
                return 1;
            }
        }
    }
    return 0;
}

int daYegg_c::cleanup_resources()
{
    g_y_egg_run_animation_file.release();
    g_y_egg_wait_animation_file.release();
    if (has_blue_coin_payout() != 0)
        unload_blue_coin_model();
    return 1;
}

int daYegg_c::render()
{
    if (is_in_yoshi_mouth(this))
        return 1;

    if (m_player->is_inside_of_cannon())
        return 1;
    if (m_player->m_opacity < 1)
        return 1;
    m_anm_model.render(0);
    return 1;
}

int daYegg_c::behavior()
{
    FxVec3 vin;
    FxVec3 vmid;
    FxVec3 vout;
    run_state();
    m_anm_model.advance();
    if (m_state != da_yegg_state_seek) {
        if (m_player->m_opacity < YEGG_FAINT_PLAYER_OPACITY) {
            s16* ang;
            vin.z = 0;
            vin.z = -FX32_CONST(104);
            vin.x = 0;
            vin.y = 0;
            vmid.x = 0;
            vmid.y = 0;
            vmid.z = 0;
            ang = &m_player->m_angle.x;
            matrix4_x3_from_rotation_zxy_ext(&g_scratch_mtx, ang[0], ang[1], ang[2]);
            MTX_MultVec43(&vin, &g_scratch_mtx, &vmid);
            vec3_add(&vout, &m_player->m_pos, &vmid);
            m_pos.x = vout.x;
            m_pos.y = vout.y;
            m_pos.z = vout.z;
        }
        m_anm_model.apply_opacity(m_player->m_opacity, 0);
    } else {
        m_anm_model.apply_opacity(YEGG_ALPHA_FULL, 0);
    }
    update_model_matrix();
    update_shadow();
    if (m_payout_done[m_payout_idx] != 0)
        m_payout_idx++;
    if (m_payout_idx >= YEGG_NUM_TARGETS) {
        this->burst_and_pay_out();
    }
    return 1;
}

int daYegg_c::init_resources()
{
    int idx;
    int i;

    m_param_high = (create_param >> 4);

    idx = 0;
    if (is_even_param_variant() != 0)
        idx = 1;

    dExtFrameCtrl_c::load_file(g_y_egg_run_animation_file);
    dExtFrameCtrl_c::load_file(g_y_egg_wait_animation_file);
    if (m_anm_model.set_file((BMDFile*)s_egg_model_files[idx]->file_ptr, 1, -1) == 0)
        return 0;

    if (is_even_param_variant() == 0) {
        if (m_shadow_model.init_cylinder() == 0)
            return 0;
    } else {
        if (m_shadow_model.init_cuboid() == 0)
            return 0;
    }

    m_anm_model.set_anim((BCAFile*)g_y_egg_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);

    m_area_id = -1;
    m_spawn_pos.x = m_pos.x;
    m_spawn_pos.y = m_pos.y;
    m_spawn_pos.z = m_pos.z;
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_state = create_param & YEGG_VARIANT_MASK;

    switch (m_state) {
        case 0:
        case 1:
            m_scale.x = FX32_ONE;
            m_scale.y = FX32_ONE;
            m_scale.z = FX32_ONE;
            md_cc_ac_c.init(
                    this,
                    FX32_CONST(70),
                    FX32_CONST(140),
                    DCC_CHAR_MOVEMENT | DCC_ENEMY,
                    DCC_YOSHI_TONGUE | DCC_ENEMY | DCC_PLAYER_INTERACT
            );
            m_with_mesh_clsn.init(this, FX32_CONST(40), FX32_CONST(40), 0, 0);
            break;
        case YEGG_LARGE_VARIANT:
            m_scale.x = FX32_CONST(2);
            m_scale.y = FX32_CONST(2);
            m_scale.z = FX32_CONST(2);
            md_cc_ac_c.init(
                    this,
                    FX32_CONST(120),
                    FX32_CONST(160),
                    DCC_CHAR_MOVEMENT | DCC_ENEMY,
                    DCC_YOSHI_TONGUE | DCC_ENEMY | DCC_PLAYER_INTERACT
            );
            m_with_mesh_clsn.init(this, FX32_CONST(100), FX32_CONST(100), 0, 0);
            break;
        default:
            break;
    }

    for (i = 0; i < YEGG_NUM_TARGETS; i++)
        m_targeted_ids[i] = 0;

    m_eased_angle_x = m_angle.x;
    m_eased_angle_y = m_angle.y;
    m_eased_angle_z = m_angle.z;
    m_goal_angle_x = m_angle.x;
    m_goal_angle_y = m_angle.y;
    m_goal_angle_z = m_angle.z;
    m_stall_timer = YEGG_STALL_FRAMES;

    if (has_blue_coin_payout() != 0)
        load_blue_coin_model();
    if (has_star_payout() != 0)
        m_star_slot = track_star(0, 1);
    return 1;
}

daYegg_c* da_yegg_c_class_init(void)
{
    return new daYegg_c;
}

Entry s_yegg_states[4] = {
    { &daYegg_c::enter_follow_player, &daYegg_c::execute_follow_player },
    { &daYegg_c::enter_seek, &daYegg_c::execute_seek },
    { &daYegg_c::enter_wobble, &daYegg_c::execute_wobble },
    { &daYegg_c::enter_drop, &daYegg_c::execute_drop },
};

SharedFileRef* const s_egg_model_files[2] = {
    &g_yoshi_egg_model_file,
    &g_yoshi_cube_egg_model_file,
};

const short s_egg_wobble_directions[8] = { 0x800, 0x0, -0x800, 0x0, 0x0, 0x800, 0x0, -0x800 };
