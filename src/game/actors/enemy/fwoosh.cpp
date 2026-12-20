enum DAHyuhyuAssetId {
    ASSET_HYUHYU_BMD = 0x032f,
    ASSET_HYUHYU_ATTACK_BCA = 0x0330,
    ASSET_HYUHYU_WAIT_BCA = 0x0331
};

#include "game/game_common.h"
#include "game/actors/enemy/fwoosh.h"
#include "game/player/player_actor.h"
#include "engine/save/save_file.h"
#include "engine/file/shared_file_ref.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"
#include "game/actor/enemy_defeat_ids.h"

#define MFLAG_OFF_SCREEN 0x8
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191
#define ACTOR_HYUHYU 231
#define ACTOR_OBJ_MARIO_CAP 269

#define HYUHYU_PARAM_MASK 0xff
#define HYUHYU_FLAGS_BASE 0x10000000
#define HYUHYU_POS_SHIFT 3
#define HYUHYU_APPROACH_RATE 0xa
#define HYUHYU_BREATH_FRAME 31
#define HYUHYU_JITTER_MASK 3
#define HYUHYU_WAIT_TIME 100
#define HYUHYU_GUST_TIME 40
#define HYUHYU_PITCH_STEP 0x80

struct BCAFile;
struct BMDFile;

extern ModelFileRef g_mario_cap_model_file;
extern ModelFileRef g_luigi_cap_model_file;
extern ModelFileRef g_wario_cap_model_file;
extern DaHyuhyuCState s_hyuhyu_blow_state;
extern DaHyuhyuCState s_hyuhyu_gust_fly_state;
extern DaHyuhyuCState s_hyuhyu_wait_state;

void play_bank3_sound_at_position(u32 id, const FxVec3* pos);

extern ModelFileRef g_hyuhyu_model_file;
extern AnimationFileRef g_hyuhyu_attack_animation_file;
extern AnimationFileRef g_hyuhyu_wait_animation_file;

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
}

ModelFileRef g_hyuhyu_model_file(ASSET_HYUHYU_BMD);
AnimationFileRef g_hyuhyu_attack_animation_file(ASSET_HYUHYU_ATTACK_BCA);
AnimationFileRef g_hyuhyu_wait_animation_file(ASSET_HYUHYU_WAIT_BCA);

typedef int (daHyuhyu_c::*hyuhyu_state_fn)();

extern hyuhyu_state_fn s_hyuhyu_wait_init_pmf;
extern hyuhyu_state_fn s_hyuhyu_wait_main_pmf;
extern hyuhyu_state_fn s_hyuhyu_blow_init_pmf;
extern hyuhyu_state_fn s_hyuhyu_blow_main_pmf;
extern hyuhyu_state_fn s_hyuhyu_gust_fly_init_pmf;
extern hyuhyu_state_fn s_hyuhyu_gust_fly_main_pmf;

DaHyuhyuCState s_hyuhyu_wait_state = { s_hyuhyu_wait_init_pmf, s_hyuhyu_wait_main_pmf };
DaHyuhyuCState s_hyuhyu_blow_state = { s_hyuhyu_blow_init_pmf, s_hyuhyu_blow_main_pmf };
DaHyuhyuCState s_hyuhyu_gust_fly_state = { s_hyuhyu_gust_fly_init_pmf, s_hyuhyu_gust_fly_main_pmf };

daHyuhyu_c* da_hyuhyu_c_class_init()
{
    return new daHyuhyu_c();
}

int daHyuhyu_c::on_yoshi_try_eat()
{
    return YOSHI_EAT_SWALLOW;
}

void daHyuhyu_c::on_turn_into_egg(daPly_c& player)
{
    mark_for_destruction();
}

int daHyuhyu_c::on_aimed_at_with_egg()
{
    return FX32_CONST(31);
}

int daHyuhyu_c::init_resources()
{
    m_variant = create_param & HYUHYU_PARAM_MASK;
    m_terminal_velocity = -FX32_CONST(30);
    if (m_variant == HYUHYU_PARAM_MASK)
        m_variant = 0;
    if (m_variant == 1) {
        md_cc_ac_c.init(this, FX32_CONST(60), FX32_CONST(20), DCC_CHAR_MOVEMENT | DCC_ENEMY, 0);
        set_state(&s_hyuhyu_gust_fly_state);
        m_with_mesh_clsn.init(this, FX32_CONST(20), 0, 0, 0);
        m_flags = 0;
        return 1;
    }
    md_cc_ac_c.init(
            this,
            FX32_CONST(100),
            FX32_CONST(100),
            DCC_CHAR_MOVEMENT | DCC_ENEMY,
            DCC_MEGA_CHARACTER | DCC_EGG | DCC_YOSHI_TONGUE | DCC_FIRE
    );
    m_flags = HYUHYU_FLAGS_BASE;
    dExtSimpleModel_c::load_file(g_mario_cap_model_file);
    dExtSimpleModel_c::load_file(g_luigi_cap_model_file);
    dExtSimpleModel_c::load_file(g_wario_cap_model_file);
    m_anm_model.set_file(dExtSimpleModel_c::load_file(g_hyuhyu_model_file), 1, -1);
    dExtFrameCtrl_c::load_file(g_hyuhyu_attack_animation_file);
    dExtFrameCtrl_c::load_file(g_hyuhyu_wait_animation_file);
    m_anm_model.speed = FX32_ONE;
    set_state(&s_hyuhyu_wait_state);
    return 1;
}

int daHyuhyu_c::behavior()
{
    if (update_yoshi_eat(m_with_mesh_clsn) != 0) {
        md_cc_ac_c.clear();
        if (m_eaten_by_yoshi != 0 && m_spit_out_timer == 0)
            md_cc_ac_c.refresh_frame();
        update_model_transform();
        return 1;
    }

    dec_if_above0_short(&m_state_timer);
    {
        DaHyuhyuCState* state = m_state;
        if (state->execute != 0)
            (this->*state->execute)();
    }
    m_angle.x = m_prev_angle.x;
    m_angle.y = m_prev_angle.y;
    m_angle.z = m_prev_angle.z;

    {
        int speed = m_speed.y + m_vert_accel;
        int limit = m_terminal_velocity;
        if (speed >= limit)
            limit = speed;
        int speed_z = m_speed.z;
        m_speed.y = limit;
        m_speed.z = speed_z;
    }
    update_pos_with_only_speed(&md_cc_ac_c);
    handle_cylinder_hit();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();

    if (m_variant == 1) {
        update_wm_clsn(m_with_mesh_clsn, 0);
        return 1;
    }

    m_anm_model.advance();
    update_model_transform();
    return 1;
}

int daHyuhyu_c::render()
{
    if (m_variant == 1)
        return 1;
    if (is_in_yoshi_mouth(this))
        return 1;
    m_anm_model.render(0);
    return 1;
}

void daHyuhyu_c::on_pending_destroy()
{ }

int daHyuhyu_c::cleanup_resources()
{
    if (m_variant == 1)
        return 1;
    g_mario_cap_model_file.release();
    g_luigi_cap_model_file.release();
    g_wario_cap_model_file.release();
    g_hyuhyu_model_file.release();
    g_hyuhyu_attack_animation_file.release();
    g_hyuhyu_wait_animation_file.release();
    return 1;
}

void daHyuhyu_c::update_model_transform()
{
    FxVec3 pos;
    vec3_asr(&pos, &m_pos, HYUHYU_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, pos.x, pos.y, pos.z);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    m_anm_model.mat4x3 = g_scratch_mtx;
}

int daHyuhyu_c::set_state(DaHyuhyuCState* state)
{
    m_state = state;
    DaHyuhyuCState* cur = m_state;
    if (cur->enter == 0)
        return 1;
    return (this->*cur->enter)();
}

int daHyuhyu_c::state_wait_init()
{
    m_anm_model.set_anim((BCAFile*)g_hyuhyu_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daHyuhyu_c::state_wait_main()
{
    daPly_c* player = closest_player();

    if (player != 0) {
        FxVec3 target;
        s16 angle;
        {
            FxVec3* pos = &player->m_pos;
            target.x = pos->x;
            target.y = pos->y;
            target.z = pos->z;
        }
        angle = vec3_horz_angle(&m_pos, &target);
        approach_angle(&m_prev_angle.y, angle, HYUHYU_APPROACH_RATE, DEG(2.8125), DEG(1.40625));
        if (m_state_timer == 0 && vec3_dist(&m_pos, &target) < FX32_CONST(1000.0) && angle < DEG(22.5))
            set_state(&s_hyuhyu_blow_state);
    }
    return 1;
}

int daHyuhyu_c::state_blow_init()
{
    m_anm_model.set_anim((BCAFile*)g_hyuhyu_attack_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    return 1;
}

int daHyuhyu_c::state_blow_main()
{
    Vector316 rot;
    FxVec3 pos;
    FxVec3 target;
    dActor_c* gust;
    daPly_c* player;
    s16 heading;

    pos.x = m_pos.x;
    pos.y = m_pos.y;
    pos.z = m_pos.z;

    u16 frame = (u16)(m_anm_model.curr_frame >> 12);
    if (frame == HYUHYU_BREATH_FRAME)
        play_bank3_sound_at_position(NCS_SE_SCT_HYU_BREATH, &m_cam_space_pos);

    if ((u16)(m_anm_model.curr_frame >> 12) > HYUHYU_BREATH_FRAME - 1) {
        rot.x = FX_SinIdx((u16)m_angle.y >> 4);
        rot.y = 0;
        rot.z = FX_CosIdx((u16)m_angle.y >> 4);

        pos.y = pos.y + FX32_CONST(40);

        m_gust_particle = ParticleFx::EffectSystem::New(
                m_gust_particle, PTCL_FWOOSH_GUST_A, pos.x, pos.y, pos.z, (const Vector316f*)(&rot), 0
        );
        m_gust_particle2 = ParticleFx::EffectSystem::New(
                m_gust_particle2, PTCL_FWOOSH_GUST_B, pos.x, pos.y, pos.z, (const Vector316f*)(&rot), 0
        );

        if (!((u16)(m_anm_model.curr_frame >> 12) & 1)) {
            gust = dActor_c::spawn(ACTOR_HYUHYU, 1, m_pos, 0, m_area_id, -1);
            if (gust != 0) {
                player = closest_player();
                if (player != 0) {
                    FxVec3* ppos = &player->m_pos;
                    target.x = ppos->x;
                    target.y = ppos->y;
                    target.z = ppos->z;
                    target.y = player->m_ground_y;

                    {
                        s16 base = m_prev_angle.y;
                        heading = base
                                + (s16)(DEG(45)
                                        - ((((u32)random_int_internal(&g_actor_rng.value) >> 8)
                                            & HYUHYU_JITTER_MASK)
                                           << 12));
                    }

                    gust->m_prev_angle.x = vec3_vert_angle(&m_pos, &target);
                    gust->m_prev_angle.y = heading;
                    gust->m_prev_angle.z = 0;
                }
            }
        }
    }

    if (m_anm_model.finished() != 0) {
        m_state_timer = HYUHYU_WAIT_TIME;
        set_state(&s_hyuhyu_wait_state);
    }

    return 1;
}

int daHyuhyu_c::state_gust_fly_init()
{
    m_state_timer = HYUHYU_GUST_TIME;
    return 1;
}

int daHyuhyu_c::state_gust_fly_main()
{
    FxVec3 fwd;
    fwd.x = 0;
    fwd.y = 0;
    fwd.z = FX32_CONST(30);
    m_prev_angle.x -= HYUHYU_PITCH_STEP;
    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_prev_angle.y);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_prev_angle.x);
    MTX_MultVec43(&fwd, &g_scratch_mtx, &m_speed);
    if (m_state_timer == 0 || m_with_mesh_clsn.is_on_ground() != 0 || m_with_mesh_clsn.is_on_wall() != 0
        || (m_flags & MFLAG_OFF_SCREEN))
        mark_for_destruction();
    return 1;
}

void daHyuhyu_c::handle_cylinder_hit()
{
    u32 hit_flags;
    u32 id = md_cc_ac_c.other_owner;
    daPly_c* player;

    if (id == 0)
        return;
    player = (daPly_c*)dActor_c::find_with_id(id);
    if (m_variant == 0) {
        hit_flags = md_cc_ac_c.hit_flags;
        if ((hit_flags & DCC_FIRE) != 0) {
            m_death_state = ENEMY_DEATH_FIRE;
            kill_by_attack(player, 0);
            return;
        }
        if ((hit_flags & DCC_EGG) != 0) {
            poof_dust();
            mark_for_destruction();
            return;
        }
        if (!is_player_actor(player))
            return;
        if (player->m_is_metal == 1) {
            poof_dust();
            mark_for_destruction();
            return;
        }
        if ((hit_flags & DCC_MEGA_CHARACTER) == 0)
            return;
        poof_dust();
        spawn_mega_char_particles(*player, 0);
        player->inc_mega_kill_count();
        play_bank3_sound_at_position(NCS_SE_SCT_HIT_SMALL, &m_cam_space_pos);
        mark_for_destruction();
        return;
    }

    if (!is_player_actor(player))
        return;
    if (player->m_is_metal != 0)
        return;
    if (player->m_is_mega != 0)
        return;
    if (player->is_collecting_cap() != 0)
        return;
    player->blow_away(m_prev_angle.y);
    {
        u8 has_wings = player->m_has_wings;
        u8 character = player->m_character;
        if (has_wings != 0)
            return;
        if (player->m_is_balloon != 0)
            return;
        {
            u32 cur = player->create_param;
            u32 cap_param = 1;
            if (character != cur) {
                player->set_new_hat_character(character, 0, 0);
            } else {
                if (SaveImage::has_player_lost_cap() != 0)
                    return;
                SaveImage::player_lose_cap();
            }
            {
                u32 cap_char = player->create_param;
                Vector316 rot;
                dActor_c* cap;
                rot.x = 0;
                rot.y = 0;
                rot.z = 0;
                rot.y = m_prev_angle.y;
                cap_param = cap_param | (cap_char << 8);
                cap = dActor_c::spawn(ACTOR_OBJ_MARIO_CAP, cap_param, m_pos, &rot, m_area_id, -1);
                if (cap == 0)
                    return;
                cap->m_horz_speed = FX32_CONST(50);
                cap->m_speed.x = 0;
                cap->m_speed.y = FX32_CONST(20);
                cap->m_speed.z = 0;
            }
        }
    }
}
