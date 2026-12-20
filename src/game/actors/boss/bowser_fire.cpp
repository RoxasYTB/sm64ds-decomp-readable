#include "game/actors/boss/bowser_fire.h"
#include "game/actor/spawn_params.h"
#include "base_types.h"
#include "game/game_common.h"
#include "game/game_decls.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/actor/game_actor.h"
#include "game/actors/boss/bowser.h"
#include "game/player/player_actor.h"
#include "engine/save/save_file.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"
#include "audio/sound_player.h"

#define KPA_FIRE_SHADOW_RADIUS_MUL 0x10

#define KPA_FIRE_VARIANT_PARAM_MASK 7
#define KPA_FIRE_SUB_VARIANT_PARAM_SHIFT 4
#define KPA_FIRE_SUB_VARIANT_PARAM_MASK 3

#define KPA_FIRE_SHADOW_ALPHA 15
#define KPA_FIRE_WOBBLE_PERIOD_MASK 0x3f
#define KPA_FIRE_PARTICLE_SCALE 0xc
#define KPA_FIRE_CALLBACK_SCALE 0x7fff
#define KPA_FIRE_BOWSER_STATE_BREATH_ANIM 0xf
#define KPA_FIRE_CAP_DROP_CHANCE 2
#define KPA_FIRE_FLIGHT_MAX_FRAMES 0x1c2
#define KPA_FIRE_BOUNCE_MAX_FRAMES 0x96
#define KPA_FIRE_SPLIT_DELAY_FRAMES 0x14
#define KPA_FIRE_SPRAY_PITCH_FRAMES 60
#define KPA_FIRE_SPRAY_LANDING_ODDS 17
#define KPA_FIRE_TOSS_HORZ_SPEED 30
#define KPA_FIRE_CAP_MASK 0xff
#define KPA_FIRE_SOUND_BANK 3
#define KPA_FIRE_MOUTH_ROW_SHORTS 5
#define KPA_FIRE_MOUTH_FORWARD 0x14
#define KPA_FIRE_MOUTH_UP 0x5a
#define KPA_FIRE_MOUTH_PITCH 0x818
#define KPA_FIRE_MOUTH_YAW 0x4700
#define KPA_FIRE_NUM_CHARACTERS 3
#define KPA_FIRE_CAP_TYPE 0xb
#define KPA_FIRE_CAP_CHARACTER_SHIFT 8
#define KPA_FIRE_RAND_RANGE 10
#define KPA_FIRE_RAND_FRAC_MASK 0xfff
#define KPA_FIRE_FRAMES_PER_SCALE 10
#define KPA_FIRE_MIN_GROW_FRAMES 5
#define KPA_FIRE_SPRAY_GROWTH 0x255
#define KPA_FIRE_SPRAY_DIVISOR 896
#define KPA_FIRE_SPLIT_COUNT 3
#define KPA_FIRE_SUB_SPLIT_A 1
#define KPA_FIRE_SUB_SPLIT_B 2
#define PARTICLE_FLAME_A2 0xa2

typedef void (dActor_c::*PMF)();
struct Entry {
    PMF pmf;
};

enum {
    ACTOR_PLAYER = 191,
    ACTOR_OBJ_MARIO_CAP = 269,
    ACTOR_KOOPA = 279,
    ACTOR_KOOPAFIRE = 280,
    ACTOR_COIN = 288
};

enum {
    VARIANT_MOUTH = 0,
    VARIANT_GROW = 1,
    VARIANT_FLIGHT = 2,
    VARIANT_SCATTER = 3,
    VARIANT_BOUNCING = 4,
    VARIANT_SPRAY = 5,
    VARIANT_FALL = 6,
    VARIANT_TOSS_UP = 7
};

#define FIRE_PARAM(variant, sub) (((sub) << 4) | (variant))

enum {
    PARTICLE_SCALED_9A = 0x9a,
    PARTICLE_BOUNCING_FIRE = 0xa6
};

enum {
    SOUND_ID_MOUTH = 0x180
};

extern "C" {
extern Entry s_update_by_variant[];
extern PMF s_init_by_variant[];

extern const int s_terminal_velocity_by_sub_variant[] = { -0x8000, -0x6000, -0x6000 };
extern const int s_flight_particle_by_sub_variant[] = { 0xa2, 0xa4, 0xa4 };
extern const u16 s_mouth_pose_rows[] = {
    0x0000, 0x00e5, 0x008b, 0xffff, 0x0803, 0x0000, 0x00e0, 0x0090, 0xffff, 0x08c0, 0x0000, 0x00de, 0x0093,
    0xffff, 0x0928, 0x0000, 0x00dd, 0x0094, 0xffff, 0x099d, 0x0000, 0x00dd, 0x0095, 0xffff, 0x0a16, 0x0000,
    0x00dd, 0x0096, 0xffff, 0x0a8d, 0x0000, 0x00dd, 0x0096, 0xffff, 0x0af6, 0x0000, 0x00de, 0x0096, 0xffff,
    0x0b4a, 0x0000, 0x00de, 0x0096, 0xffff, 0x0b84, 0x0000, 0x00de, 0x0095, 0x020a, 0x0ba0, 0x0000, 0x00df,
    0x0095, 0x0524, 0x0b9e, 0x0000, 0x00e1, 0x0094, 0x07ec, 0x0b84, 0x0000, 0x00e2, 0x0093, 0x0a3f, 0x0b57,
    0x0000, 0x00e3, 0x0091, 0x0bfb, 0x0b1f, 0x0000, 0x00e4, 0x0090, 0x0d00, 0x0ae5, 0x0000, 0x00e6, 0x008e,
    0x0d6f, 0x0aa0, 0x0000, 0x00e8, 0x008c, 0x0d8b, 0x0a48, 0x0000, 0x00e9, 0x008a, 0x0d5d, 0x09de, 0x0000,
    0x00ec, 0x0088, 0x0ced, 0x096a, 0x0000, 0x00ee, 0x0086, 0x0c49, 0x08ea, 0x0000, 0x00ef, 0x0084, 0x0b76,
    0x0863, 0x0000, 0x00f1, 0x0082, 0x0a80, 0x07d9, 0x0000, 0x00f4, 0x0080, 0x0970, 0x074e, 0x0000, 0x00f6,
    0x007d, 0x084e, 0x06c7, 0x0000, 0x00f8, 0x007a, 0x0723, 0x0649, 0x0000, 0x00fb, 0x0078, 0x05f8, 0x05d7,
    0x0000, 0x00fd, 0x0075, 0x04d6, 0x0579, 0x0000, 0x00fe, 0x0072, 0x03c3, 0x0532, 0x0000, 0x0100, 0x006f,
    0x02c9, 0x0509, 0x0000, 0x0103, 0x006c, 0x01f0, 0x0504, 0x0000, 0x0105, 0x0069, 0x0141, 0x0525, 0x0000,
    0x0106, 0x0067, 0x00c3, 0x0572, 0x0000, 0x0108, 0x0064, 0x006e, 0x0619, 0x0000, 0x010b, 0x0061, 0x0032,
    0x0734, 0x0000, 0x010c, 0x005f, 0x000c, 0x08af, 0x0000, 0x010d, 0x005d, 0xffff, 0x0a74, 0x0000, 0x0110,
    0x005a, 0xffff, 0x0c70, 0x0000, 0x0111, 0x0058, 0xffff, 0x0e8e, 0x0000, 0x0112, 0x0056, 0x0014, 0x10b6,
    0x0000, 0x0113, 0x0054, 0x0032, 0x12da, 0x0000, 0x0114, 0x0052, 0x006e, 0x14b0, 0x0000, 0x0116, 0x0050,
    0x00c3, 0x1694, 0x0000, 0x0118, 0x004e, 0x0111, 0x1870, 0x0000,
};
}

daKpaFire_c* da_kpa_fire_c_class_init(void)
{
    return new daKpaFire_c;
}

extern "C" SpawnInfo<daKpaFire_c> g_profile_koopafire = {
    da_kpa_fire_c_class_init, 0x0118, 0x0090, 0x00000002, 0x00050000, 0x00050000, 0x01000000, 0x00800000
};

int daKpaFire_c::init_resources()
{
    FxVec3 pos;

    if (this->m_shadow_model.init_cylinder() == 0)
        return 0;

    this->md_cc_ac_c.init(this, FX32_CONST(40), FX32_CONST(80), DCC_CHAR_MOVEMENT | DCC_ENEMY, 0);
    this->m_with_mesh_clsn.init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);

    this->m_vert_accel = -FX32_CONST(4);
    this->m_terminal_velocity = -FX32_CONST(30);
    this->m_variant = this->create_param & KPA_FIRE_VARIANT_PARAM_MASK;
    this->m_frame_count = 0;
    if (this->m_variant == VARIANT_MOUTH)
        this->m_drops_shadow = 0;
    else
        this->m_drops_shadow = 1;
    this->m_landed = 0;
    this->m_sub_variant
            = (this->create_param >> KPA_FIRE_SUB_VARIANT_PARAM_SHIFT) & KPA_FIRE_SUB_VARIANT_PARAM_MASK;
    if (this->m_variant == VARIANT_MOUTH)
        this->md_cc_ac_c.flags |= DCC_DISABLED;
    this->m_fire_scale = FX32_CONST(2.0);
    this->m_particle_handle2 = 0;
    this->m_particle_handle = this->m_particle_handle2;
    this->m_kpa_unique_id = 0;

    dBgCh_Gnd gnd;
    {
        int y;
        pos.x = this->m_pos.x;
        y = this->m_pos.y;
        pos.y = y;
        pos.z = this->m_pos.z;
        pos.y = y + FX32_CONST(50);
    }
    gnd.set_obj_and_pos(pos, 0);
    if (gnd.detect_clsn())
        this->m_ground_y = gnd.clsn_y;
    else
        this->m_ground_y = this->m_pos.y;

    (this->*s_init_by_variant[this->m_variant])();

    this->m_sound_handle = 0;
    this->m_sound_id = 0;
    return 1;
}

int daKpaFire_c::behavior()
{
    m_tick_count += 1;
    (this->*s_update_by_variant[m_variant].pmf)();
    m_frame_count += 1;
    if (m_vert_accel != 0) {
        d_bg_ch_actr_update_discrete_no_lava_veneer(&m_with_mesh_clsn);
        if (m_variant != VARIANT_BOUNCING) {
            if (m_with_mesh_clsn.is_on_ground() != 0) {
                m_speed.y = 0;
                m_vert_accel = 0;
            }
        }
    }
    burn_player();
    update_shadow();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daKpaFire_c::render()
{
    return 1;
}

int daKpaFire_c::cleanup_resources()
{
    return 1;
}

void daKpaFire_c::update_shadow()
{
    if (m_drops_shadow == 0)
        return;
    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x >> 3, m_ground_y >> 3, m_pos.z >> 3);
    m_shadow_mat = g_scratch_mtx;
    drop_shadow_rad_height(
            m_shadow_model,
            m_shadow_mat,
            m_shadow_radius_mul * m_fire_scale,
            FX32_CONST(30),
            KPA_FIRE_SHADOW_ALPHA
    );
}

void daKpaFire_c::update_ride_mouth()
{
    daKpa_c* koopa;
    int n;
    int yaw;
    const u16* t;
    int s1;
    int s0;
    FxVec3 kpa_pos;
    int side;
    int fwd;

    koopa = (daKpa_c*)dActor_c::find_with_id(this->m_kpa_unique_id);
    if (koopa == 0) {
        this->mark_for_destruction();
        return;
    }

    if (koopa->m_state != KPA_FIRE_BOWSER_STATE_BREATH_ANIM)
        return;

    n = koopa->get_mouth_fire_row();
    if (n < 0)
        return;

    yaw = (u16)koopa->m_angle.y;
    s1 = FX_CosIdx(yaw >> 4);
    s0 = FX_SinIdx(yaw >> 4);
    {
        const FxVec3& p = koopa->m_pos;
        kpa_pos = p;
    }
    t = s_mouth_pose_rows;

    if (n == koopa->m_anm_model.get_frame_count())
        n = 0;

    t += n * KPA_FIRE_MOUTH_ROW_SHORTS;

    if (this->m_sound_id != SOUND_ID_MOUTH)
        this->m_sound_handle = 0;
    this->m_sound_id = SOUND_ID_MOUTH;
    this->m_sound_handle = Audio::play_long(
            this->m_sound_handle, KPA_FIRE_SOUND_BANK, this->m_sound_id, this->m_cam_space_pos, 0
    );

    side = t[0];
    fwd = t[2] + KPA_FIRE_MOUTH_FORWARD;
    this->m_pos.x = kpa_pos.x + (fwd * s0 + side * s1);
    this->m_pos.y = kpa_pos.y + ((t[1] - KPA_FIRE_MOUTH_UP) << 12);
    this->m_pos.z = kpa_pos.z + (fwd * s1 - side * s0);
    this->m_prev_angle.x = (short)(t[4] + KPA_FIRE_MOUTH_PITCH);
    this->m_prev_angle.y = (short)(t[3] + yaw - KPA_FIRE_MOUTH_YAW);

    if (n & 1)
        return;

    dActor_c::spawn(
            ACTOR_KOOPAFIRE,
            FIRE_PARAM(VARIANT_SPRAY, 0),
            this->m_pos,
            &this->m_prev_angle,
            this->m_area_id,
            -1
    );
}

void daKpaFire_c::end_burn_out()
{
    ParticleFx::EffectSystem::new_simple(PTCL_FLAME_OUT_PUFF, m_pos.x, m_pos.y, m_pos.z);
    this->mark_for_destruction();

    if ((((u32)random_int_internal(&g_actor_rng.value) >> 0x10) % 10) >= KPA_FIRE_CAP_DROP_CHANCE) {
        return;
    }

    {
        daPly_c* player = this->closest_player();
        daKpa_c* koopa;
        if (player != 0 && player->create_param == PLAYER_CHAR_YOSHI
            && (koopa = (daKpa_c*)dActor_c::find_with_actor_id(ACTOR_KOOPA, 0)) != 0
            && koopa->m_cap_actor_alive == 0) {
            int chr;
            int idx;
            int mask = 0;
            for (chr = 0; chr < KPA_FIRE_NUM_CHARACTERS; chr++) {
                if (SaveImage::is_character_unlocked(chr) != 0) {
                    mask = (mask | (1 << chr)) & KPA_FIRE_CAP_MASK;
                }
            }
            do {
                idx = ((u32)random_int_internal(&g_actor_rng.value) >> 0x10) % KPA_FIRE_NUM_CHARACTERS;
            } while ((mask & (1 << idx)) == 0);
            {
                dActor_c* spawned = dActor_c::spawn(
                        ACTOR_OBJ_MARIO_CAP,
                        (idx << KPA_FIRE_CAP_CHARACTER_SHIFT) | KPA_FIRE_CAP_TYPE,
                        this->m_pos,
                        &this->m_angle,
                        this->m_area_id,
                        -1
                );
                if (spawned != 0) {
                    koopa->m_cap_actor_alive = 1;
                }
            }
            return;
        }
    }

    {
        dActor_c* spawned = dActor_c::spawn(ACTOR_COIN, 0, this->m_pos, 0, this->m_area_id, -1);
        if (spawned != 0) {
            spawned->m_speed.x = 0;
            spawned->m_speed.y = 0;
            spawned->m_speed.z = 0;
        }
    }
}

int daKpaFire_c::frame_count_exceeds(unsigned int n)
{
    return m_frame_count > n;
}

void daKpaFire_c::init_fall()
{
    unsigned int r;
    this->m_prev_angle.y = (short)((unsigned int)random_int_internal(&g_actor_rng.value) >> 0x10);
    r = (unsigned int)random_int_internal(&g_actor_rng.value) >> 0x10;
    if (r % KPA_FIRE_RAND_RANGE < KPA_FIRE_CAP_DROP_CHANCE)
        this->m_speed.y = FX32_CONST(30);
    else
        this->m_speed.y = FX32_CONST(10);
    this->m_horz_speed = FX32_CONST(5);
    this->m_vert_accel = -FX32_CONST(1.0);
    this->m_fire_scale
            = (int)(((unsigned int)random_int_internal(&g_actor_rng.value) >> 16) & KPA_FIRE_RAND_FRAC_MASK)
            + FX32_CONST(1);
    this->m_shadow_radius_mul = KPA_FIRE_SHADOW_RADIUS_MUL;
}

void daKpaFire_c::init_toss_up()
{
    unsigned int r = random_int_internal(&g_actor_rng.value);
    this->m_prev_angle.y = r >> 0x10;
    this->m_speed.y = FX32_CONST(10);
    this->m_horz_speed = 0;
    this->m_fire_scale = FX32_CONST(6.0);
    this->m_shadow_radius_mul = KPA_FIRE_SHADOW_RADIUS_MUL;
}

void daKpaFire_c::apply_side_wobble()
{
    s16 phase = ((m_tick_count + m_phase_offset) & KPA_FIRE_WOBBLE_PERIOD_MASK) << 10;
    m_pos.x += ((FX_SinIdx((u16)m_prev_angle.y >> 4) * FX_SinIdx((u16)phase >> 4)) << 2) / 0x1000;
    m_pos.z += ((FX_CosIdx((u16)m_prev_angle.y >> 4) * FX_CosIdx((u16)phase >> 4)) << 2) / 0x1000;
}

void daKpaFire_c::update_fall_and_burn()
{
    this->update_pos(0);
    if (this->m_speed.y < -FX32_CONST(4))
        this->m_speed.y = -FX32_CONST(4);

    if (this->m_landed == 0) {
        this->m_particle_handle = ParticleFx::EffectSystem::new_clean_particle(
                this->m_particle_handle,
                PTCL_FLAME_SMALL,
                this->m_pos.x,
                this->m_pos.y + FX32_CONST(55),
                this->m_pos.z,
                0
        );
        this->md_cc_ac_c.flags |= DCC_DISABLED;
        apply_side_wobble();
        if (this->m_with_mesh_clsn.is_on_ground()) {
            this->m_landed++;
            if (this->m_variant == VARIANT_TOSS_UP) {
                this->m_fire_scale = FX32_CONST(6.0);
            } else {
                this->m_fire_scale
                        = ((u32)random_int_internal(&g_actor_rng.value) >> 16 & KPA_FIRE_RAND_FRAC_MASK) * 2
                        + FX32_CONST(6);
            }
            this->m_horz_speed = 0;
            this->m_speed.y = 0;
            this->m_vert_accel = 0;
            this->m_particle_handle2 = 0;
            this->m_particle_handle = this->m_particle_handle2;
        }
    } else {
        keep_particle_pair(PTCL_FLAME, 1, this->m_fire_scale * KPA_FIRE_PARTICLE_SCALE);
        this->md_cc_ac_c.flags &= ~DCC_DISABLED;
        if (this->m_frame_count
            > this->m_fire_scale * KPA_FIRE_FRAMES_PER_SCALE / FX32_CONST(1) + KPA_FIRE_MIN_GROW_FRAMES) {
            this->m_fire_scale -= FX32_CONST(0.15);
            if (this->m_fire_scale <= 0)
                end_burn_out();
        }
    }
    if (this->m_pos.y < 0)
        this->mark_for_destruction();
}

void daKpaFire_c::init_spray()
{
    this->m_horz_speed = KPA_FIRE_TOSS_HORZ_SPEED;
    this->m_fire_scale = FX32_CONST(2.0);
    this->m_shadow_radius_mul = KPA_FIRE_SHADOW_RADIUS_MUL;
}

void daKpaFire_c::update_spray()
{
    if (m_fire_scale < FX32_CONST(5.0))
        m_fire_scale += KPA_FIRE_SPRAY_GROWTH;
    if (m_prev_angle.x > DEG(11.25))
        m_prev_angle.x -= DEG(2.8125);

    m_speed.x = FX_CosIdx((u16)m_prev_angle.y >> 4) * (m_horz_speed * FX_SinIdx((u16)m_prev_angle.x >> 4))
            / KPA_FIRE_SPRAY_DIVISOR;
    m_speed.y = -m_horz_speed * FX_SinIdx((u16)m_prev_angle.x >> 4);
    m_speed.z = FX_SinIdx((u16)m_prev_angle.y >> 4) * (-m_horz_speed * FX_SinIdx((u16)m_prev_angle.x >> 4))
            / KPA_FIRE_SPRAY_DIVISOR;
    m_pos.x += m_speed.x;
    m_pos.y += m_speed.y;
    m_pos.z += m_speed.z;

    keep_particle_pair(PARTICLE_SCALED_9A, 1, m_fire_scale * KPA_FIRE_PARTICLE_SCALE);
    if (m_with_mesh_clsn.is_on_ground() != 0) {
        u32 rnd = random_int_internal(&g_actor_rng.value);
        unsigned int roll = rnd >> 16;
        if (roll % KPA_FIRE_SPRAY_LANDING_ODDS != 0)
            dActor_c::spawn(ACTOR_KOOPAFIRE, FIRE_PARAM(VARIANT_FALL, 0), m_pos, 0, m_area_id, -1);
        mark_for_destruction();
    }
    if (m_frame_count < KPA_FIRE_SPRAY_PITCH_FRAMES)
        return;
    mark_for_destruction();
}

void daKpaFire_c::init_flight()
{
    unsigned int r;
    this->m_prev_angle.y = (short)(((unsigned int)random_int_internal(&g_actor_rng.value)) >> 0x10);
    if (this->m_sub_variant != 0) {
        r = ((unsigned int)random_int_internal(&g_actor_rng.value)) >> 0x10;
        this->m_horz_speed = (int)((r % KPA_FIRE_RAND_RANGE) << 0xc) >> 1;
    } else {
        r = ((unsigned int)random_int_internal(&g_actor_rng.value)) >> 0x10;
        this->m_horz_speed = (int)((r % KPA_FIRE_RAND_RANGE) * FX32_CONST(7)) >> 1;
    }

    r = ((unsigned int)random_int_internal(&g_actor_rng.value)) >> 0x10;
    this->m_speed.y = (r % KPA_FIRE_RAND_RANGE) << 0xc;
    this->m_vert_accel = -FX32_CONST(1.0);

    this->m_phase_offset = (short)(((unsigned int)random_int_internal(&g_actor_rng.value)) >> 0x10);
    this->m_terminal_velocity = s_terminal_velocity_by_sub_variant[this->m_sub_variant];
    this->m_fire_scale = FX32_CONST(2.0);
    this->m_shadow_radius_mul = KPA_FIRE_SHADOW_RADIUS_MUL;
}

void daKpaFire_c::update_flight()
{
    keep_particle_pair(s_flight_particle_by_sub_variant[this->m_sub_variant], 0, FX32_CONST(70));
    apply_side_wobble();
    if (this->frame_count_exceeds(KPA_FIRE_FLIGHT_MAX_FRAMES))
        this->mark_for_destruction();
    this->update_pos(0);
    if (this->m_with_mesh_clsn.is_on_ground()) {
        if (this->m_sub_variant == 0)
            dActor_c::spawn(
                    ACTOR_KOOPAFIRE, FIRE_PARAM(VARIANT_TOSS_UP, 0), this->m_pos, 0, this->m_area_id, -1
            );
        else
            dActor_c::spawn(
                    ACTOR_KOOPAFIRE, FIRE_PARAM(VARIANT_SCATTER, 0), this->m_pos, 0, this->m_area_id, -1
            );
        this->mark_for_destruction();
    } else {
        if (this->m_pos.y >= 0)
            return;
        this->mark_for_destruction();
    }
}

void daKpaFire_c::init_grow()
{
    this->m_speed.y = FX32_CONST(7);
    this->m_horz_speed = FX32_CONST(17.5);
    this->m_fire_scale = FX32_CONST(2.0);
    this->m_vert_accel = FX32_CONST(1.0);
    this->m_phase_offset = (unsigned int)random_int_internal(&g_actor_rng.value) >> 0x10;
    this->m_shadow_radius_mul = KPA_FIRE_SHADOW_RADIUS_MUL;
}

void daKpaFire_c::update_grow_and_split()
{
    int i;
    daKpaFire_c* child;
    if (this->m_fire_scale < FX32_CONST(5.0)) {
        this->m_fire_scale += FX32_CONST(0.125);
    }
    this->update_pos(0);
    keep_particle_pair(PARTICLE_SCALED_9A, 1, FX32_CONST(120));
    if (this->m_frame_count <= KPA_FIRE_SPLIT_DELAY_FRAMES)
        return;
    if (this->m_sub_variant == 0) {
        for (i = 0; i < KPA_FIRE_SPLIT_COUNT; i++) {
            child = (daKpaFire_c*)dActor_c::spawn(
                    ACTOR_KOOPAFIRE,
                    FIRE_PARAM(VARIANT_FLIGHT, 0),
                    this->m_pos,
                    &this->m_prev_angle,
                    this->m_area_id,
                    -1
            );
            child->m_fire_scale = FX32_CONST(5.0);
        }
    } else {
        child = (daKpaFire_c*)dActor_c::spawn(
                ACTOR_KOOPAFIRE,
                FIRE_PARAM(VARIANT_FLIGHT, KPA_FIRE_SUB_SPLIT_A),
                this->m_pos,
                &this->m_prev_angle,
                this->m_area_id,
                -1
        );
        child->m_fire_scale = FX32_CONST(8.0);
        child = (daKpaFire_c*)dActor_c::spawn(
                ACTOR_KOOPAFIRE,
                FIRE_PARAM(VARIANT_FLIGHT, KPA_FIRE_SUB_SPLIT_B),
                this->m_pos,
                &this->m_prev_angle,
                this->m_area_id,
                -1
        );
        child->m_fire_scale = FX32_CONST(8.0);
    }
    this->mark_for_destruction();
}

void daKpaFire_c::init_bounce()
{
    this->m_speed.y = FX32_CONST(30);
    this->m_horz_speed = FX32_CONST(15);
    this->m_phase_offset = (unsigned int)random_int_internal(&g_actor_rng.value) >> 16;
    this->m_with_mesh_clsn.set_lim_mov_flag();
    this->m_shadow_radius_mul = KPA_FIRE_SHADOW_RADIUS_MUL;
}

void daKpaFire_c::update_bounce()
{
    daKpa_c* koopa;
    if (this->m_frame_count == 0) {
        dActor_c* found = dActor_c::find_with_actor_id(ACTOR_KOOPA, 0);
        koopa = (daKpa_c*)found;
        this->m_kpa_unique_id = koopa->unique_id;
    } else {
        koopa = (daKpa_c*)dActor_c::find_with_id(this->m_kpa_unique_id);
    }
    if (this->m_with_mesh_clsn.just_hit_ground() != 0) {
        this->m_speed.y = FX32_CONST(30);
    }
    this->update_pos(0);
    keep_particle_pair(PARTICLE_BOUNCING_FIRE, 0, FX32_CONST(50));
    if (this->frame_count_exceeds(KPA_FIRE_BOUNCE_MAX_FRAMES) != 0) {
        this->mark_for_destruction();
    }
    if (koopa == 0)
        return;
    if (koopa->m_hold_state != 0)
        return;
    if (vec3_horz_dist(&this->m_pos, &koopa->m_pos) >= FX32_CONST(150))
        return;
    this->mark_for_destruction();
}

void daKpaFire_c::update_scatter()
{
    dActor_c* player;
    if (this->m_frame_count != 0)
        return;
    player = this->closest_player();
    if (player == 0)
        return;
    this->m_prev_angle.y = vec3_horz_angle(&this->m_pos, &player->m_pos);
    this->m_fire_scale = FX32_CONST(5.0);
    {
        int i = 0;
        int ang = 0;
        do {
            daKpaFire_c* child = (daKpaFire_c*)dActor_c::spawn(
                    ACTOR_KOOPAFIRE, FIRE_PARAM(VARIANT_BOUNCING, 0), this->m_pos, 0, this->m_area_id, -1
            );
            short heading = this->m_prev_angle.y + ang;
            child->m_prev_angle.x = 0;
            child->m_prev_angle.y = heading;
            child->m_prev_angle.z = 0;
            child->m_fire_scale = this->m_fire_scale;
            i++;
            ang += DEG(120);
        } while (i < KPA_FIRE_SPLIT_COUNT);
    }
    this->mark_for_destruction();
}

void daKpaFire_c::init_no_cylinder()
{
    this->md_cc_ac_c.flags |= DCC_DISABLED;
    this->m_fire_scale = FX32_CONST(2.0);
    this->m_shadow_radius_mul = KPA_FIRE_SHADOW_RADIUS_MUL;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

void daKpaFire_c::burn_player()
{
    unsigned int id = md_cc_ac_c.other_owner;
    if (id == 0)
        return;
    daPly_c* player = (daPly_c*)dActor_c::find_with_id(id);
    if (player == 0)
        return;

    if (!is_player_actor(player))
        return;
    if (player->m_is_metal != 0)
        return;
    if (player->m_is_vanish != 0)
        return;
    player->burn();
}

void daKpaFire_c::keep_particle_pair(u32 kind, int resize, int y_offset)
{
    ParticleFx::EffectSystem* sys;

    if (kind == PARTICLE_FLAME_A2 || kind == PTCL_FLAME_BLUE) {
        this->m_particle_handle = ParticleFx::EffectSystem::new_clean_particle(
                this->m_particle_handle, kind, this->m_pos.x, this->m_pos.y + y_offset, this->m_pos.z, 0
        );
    } else {
        this->m_particle_handle = ParticleFx::EffectSystem::New(
                this->m_particle_handle, kind, this->m_pos.x, this->m_pos.y + y_offset, this->m_pos.z, 0, 0
        );
    }

    if (this->m_particle_handle != 0 && resize != 0) {
        sys = ParticleFx::EffectSystem::from_unique_id(this->m_particle_handle);
        if (this->m_fire_scale >= FX32_CONST(8.0)) {
            sys->callback_scale = KPA_FIRE_CALLBACK_SCALE;
        } else {
            sys->callback_scale = (short)this->m_fire_scale;
        }

        if (kind == PARTICLE_SCALED_9A) {
            sys->emit_radius = FX_MUL((this->m_fire_scale), FX32_CONST(2.5));
            sys->callback_velocity = (short)FX_MUL((this->m_fire_scale), FX32_CONST(0.65));
        }
    }

    this->m_particle_handle2 = ParticleFx::EffectSystem::New(
            this->m_particle_handle2, kind + 1, this->m_pos.x, this->m_pos.y + y_offset, this->m_pos.z, 0, 0
    );
    if (this->m_particle_handle2 == 0)
        return;
    if (resize == 0)
        return;

    sys = ParticleFx::EffectSystem::from_unique_id(this->m_particle_handle2);
    if (this->m_fire_scale >= FX32_CONST(8.0)) {
        sys->callback_scale = KPA_FIRE_CALLBACK_SCALE;
    } else {
        sys->callback_scale = (short)this->m_fire_scale;
    }

    if (kind != PARTICLE_SCALED_9A)
        return;

    sys->emit_radius = FX_MUL((this->m_fire_scale), FX32_CONST(2.5));
    sys->callback_velocity = (short)FX_MUL((this->m_fire_scale), FX32_CONST(0.65));
}

extern PMF s_init_bounce_pmf;
extern PMF s_init_flight_pmf;
extern PMF s_update_fall_and_burn_pmf;
extern PMF s_init_no_cylinder_pmf;
extern PMF s_init_grow_pmf;
extern PMF s_init_no_cylinder_pmf2;
extern PMF s_update_bounce_pmf;
extern PMF s_update_flight_pmf;
extern PMF s_update_spray_pmf;
extern PMF s_update_scatter_pmf;
extern PMF s_update_fall_and_burn_pmf2;
extern PMF s_update_grow_and_split_pmf;
extern PMF s_update_ride_mouth_pmf;
extern PMF s_init_toss_up_pmf;
extern PMF s_init_fall_pmf;
extern PMF s_init_spray_pmf;

#pragma defer_codegen off
daKpaFire_c::~daKpaFire_c()
{ }
#pragma defer_codegen on

extern "C" Entry s_update_by_variant[8]
        = { { s_update_ride_mouth_pmf },    { s_update_grow_and_split_pmf }, { s_update_flight_pmf },
            { s_update_scatter_pmf },       { s_update_bounce_pmf },         { s_update_spray_pmf },
            { s_update_fall_and_burn_pmf }, { s_update_fall_and_burn_pmf2 } };
extern "C" PMF s_init_by_variant[8]
        = { s_init_no_cylinder_pmf2, s_init_grow_pmf,  s_init_flight_pmf, s_init_no_cylinder_pmf,
            s_init_bounce_pmf,       s_init_spray_pmf, s_init_fall_pmf,   s_init_toss_up_pmf };
