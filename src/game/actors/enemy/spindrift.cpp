enum DaHuwaCAssetId {
    ASSET_HUWAHUWA_MODEL_BMD = 0x032d,
    ASSET_HUWAHUWA_MOVE_BCA = 0x032e
};

#pragma defer_codegen off

#define HUWA_COIN_COUNT 3
#define HUWA_POS_SHIFT 3
#define HUWA_SHADOW_ALPHA 15
#define HUWA_KILL_MODE 3
#define HUWA_KILL_WITH_COINS 2
#define HUWA_TURN_STEP 0x200
#define HUWA_CLIFF_ARG 0x2888
#define HUWA_HIT_FLAGS 0xa6efe0

#include "game/game_common.h"
#include "game/actor/enemy_decls.h"
#include "game/actors/enemy/spindrift.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/matrix_stack.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

extern ModelFileRef g_huwahuwa_model_model_file;
extern AnimationFileRef g_huwahuwa_move_animation_file;

enum {
    kHitMega = 0x10,
    HIT_EGG_OR_BLAST = 0x26000,
    kHitFire = 0x40000,
    HIT_ATTACK = 0x26fe0,
    kHitPlayer = 0x400000,
    FLAG_YOSHI_MOUTH = 0x40000,
    kPlayerActorId = 0xbf,
    kStateChase = 0,
    kStateRecoil = 1,
    RECOIL_FRAMES = 20
};

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == kPlayerActorId;
}

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & FLAG_YOSHI_MOUTH) != 0;
}

daHuwa_c::~daHuwa_c()
{ }

s32 daHuwa_c::on_aimed_at_with_egg()
{
    return FX32_CONST(60);
}

void daHuwa_c::kill_with_coins()
{
    FxVec3 dust;
    FxVec3 dust_copy;
    FxVec3 coins;

    dust.x = m_pos.x;
    dust.y = m_pos.y;
    dust.z = m_pos.z;
    dust.y += md_cc_ac_c.height - FX32_CONST(80);
    dust_copy = dust;
    poof_dust_at(dust_copy);

    coins.x = m_pos.x;
    coins.y = m_pos.y;
    coins.z = m_pos.z;
    spawn_coins(coins, HUWA_COIN_COUNT, FX32_CONST(10), 0);

    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x, m_pos.y, m_pos.z);
    MTX_Concat43(&m_anm_model.data.transforms[1], &g_scratch_mtx, &g_scratch_mtx);

    dust.x = g_scratch_mtx.t.x;
    dust.y = g_scratch_mtx.t.y;
    dust.z = g_scratch_mtx.t.z;
    VEC_Subtract(&dust, &m_pos, &dust);
    vec3_lsl_in_place(&dust, HUWA_POS_SHIFT);
    VEC_Add(&dust, &m_pos, &dust);

    ParticleFx::EffectSystem::new_simple(PTCL_HUWAHUWA_DEFEAT, dust.x, dust.y, dust.z);
    play_bank3_sound_at(NCS_SE_SCT_CHO_DOWN, &m_cam_space_pos);
    kill_and_track_in_death_table();
}

void daHuwa_c::handle_cylinder_hit()
{
    dActor_c* other;
    unsigned int id;
    int flags;
    daPly_c* player;
    Vector316 knock;
    FxVec3 pos;

    id = md_cc_ac_c.other_owner;
    if (id == 0)
        return;
    other = dActor_c::find_with_id(id);
    if (other == 0)
        return;

    flags = md_cc_ac_c.hit_flags;
    if ((flags & kHitMega) != 0) {
        int height;
        knock.x = DEG(-45);
        knock.y = 0;
        knock.z = 0;
        height = on_aimed_at_with_egg();
        kill_by_invincible_char(knock, *(daPly_c*)other, height);
        return;
    }

    if ((flags & HIT_EGG_OR_BLAST) != 0) {
        kill_with_coins();
        return;
    }

    if (!is_player_actor(other))
        return;

    player = (daPly_c*)other;
    if (player->m_is_metal != 0 || player->is_on_shell() != 0 || (md_cc_ac_c.hit_flags & kHitFire) != 0) {
        kill_with_coins();
        return;
    }

    if ((md_cc_ac_c.hit_flags & HIT_ATTACK) != 0) {
        if ((player)->is_spinning() == 0) {
            kill_with_coins();
            return;
        }
    }

    if (jumped_on_by_player(md_cc_ac_c, *player) != 0) {
        player->spin_bounce(FX32_CONST(40));
        kill_with_coins();
        return;
    }

    if (player->m_is_vanish != 0)
        return;
    if ((md_cc_ac_c.hit_flags & kHitPlayer) == 0)
        return;

    {
        unsigned char recoil = 1;
        int speed;
        m_state = recoil;
        speed = FX32_CONST(10);
        m_state_timer = 0;
        m_horz_speed = -speed;
    }
    m_prev_angle.y = vec3_horz_angle(&m_pos, &player->m_pos);

    pos.x = m_pos.x;
    pos.y = m_pos.y;
    pos.z = m_pos.z;
    player->hurt(pos, 2, FX32_CONST(12), 1, 0, 1);
}

void daHuwa_c::update_model_transform()
{
    matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = m_pos.y >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;
    if (is_in_yoshi_mouth(this))
        return;
    if (m_with_mesh_clsn.is_on_ground() != 0) {
        drop_shadow_rad_height(
                m_shadow_model, m_anm_model.mat4x3, FX32_CONST(80), FX32_CONST(30), HUWA_SHADOW_ALPHA
        );
    } else {
        drop_shadow_rad_height(
                m_shadow_model, m_anm_model.mat4x3, FX32_CONST(80), FX32_CONST(150), HUWA_SHADOW_ALPHA
        );
    }
}

int daHuwa_c::cleanup_resources()
{
    g_huwahuwa_model_model_file.release();
    g_huwahuwa_move_animation_file.release();
    return 1;
}

int daHuwa_c::render()
{
    if (is_in_yoshi_mouth(this))
        return 1;
    m_anm_model.render(0);
    return 1;
}

int daHuwa_c::behavior()
{
    int killed = update_kill_by_invincible_char(m_with_mesh_clsn, m_anm_model, HUWA_KILL_MODE);
    if (killed != 0) {
        if (killed == HUWA_KILL_WITH_COINS)
            kill_with_coins();
        return 1;
    }

    if (update_yoshi_eat(m_with_mesh_clsn) != 0) {
        if (spawn_particles_if_hit_other_obj(md_cc_ac_c) != 0)
            kill_with_coins();
        update_model_transform();
        md_cc_ac_c.clear();
        if (m_eaten_by_yoshi != 0 && m_spit_out_timer == 0)
            md_cc_ac_c.refresh_frame();
        return 1;
    }

    make_vanish_luigi_work(md_cc_ac_c);
    handle_cylinder_hit();

    switch (m_state) {
        case kStateChase: {
            daPly_c* player;
            approach_linear(m_horz_speed, FX32_CONST(4), FX32_ONE);
            player = closest_player();
            if (player != 0) {
                FxVec3* src = &player->m_pos;
                FxVec3 player_pos;
                player_pos.x = src->x;
                player_pos.y = src->y;
                player_pos.z = src->z;
                if (vec3_horz_dist(&m_home_pos, &player_pos) > FX32_CONST(1000))
                    m_target_ang_y = vec3_horz_angle(&m_pos, &m_home_pos);
                else if (vec3_horz_dist(&m_pos, &player_pos) > FX32_CONST(300))
                    m_target_ang_y = vec3_horz_angle(&m_pos, &player_pos);
            } else {
                m_target_ang_y = vec3_horz_angle(&m_pos, &m_home_pos);
            }
            approach_linear(m_angle.y, m_target_ang_y, HUWA_TURN_STEP);
            m_prev_angle.y = m_angle.y;
            break;
        }
        case kStateRecoil:
            m_state_timer += 1;
            if (m_state_timer >= RECOIL_FRAMES)
                m_state = kStateChase;
            break;
    }

    m_anm_model.advance();
    update_pos(0);
    update_wm_clsn(m_with_mesh_clsn, 0);

    if (is_going_off_cliff(m_with_mesh_clsn, FX32_CONST(60), HUWA_CLIFF_ARG, 1, 1, FX32_CONST(50)) != 0) {
        m_pos.x = m_prev_pos.x;
        m_pos.y = m_prev_pos.y;
        m_pos.z = m_prev_pos.z;
    }
    update_model_transform();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daHuwa_c::init_resources()
{
    BMDFile* model_file = dExtSimpleModel_c::load_file(g_huwahuwa_model_model_file);
    m_anm_model.dExtModel_c::set_file(model_file, 1, -1);
    dExtFrameCtrl_c::load_file(g_huwahuwa_move_animation_file);
    m_anm_model.set_anim((BCAFile*)g_huwahuwa_move_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    if (m_shadow_model.init_cylinder() == 0)
        return 0;
    md_cc_ac_c.init(this, FX32_CONST(60), FX32_CONST(120), DCC_ENEMY, HUWA_HIT_FLAGS);
    m_with_mesh_clsn.init(this, FX32_CONST(60), FX32_CONST(60), 0, 0);
    m_with_mesh_clsn.start_detecting_water();
    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_state = 0;
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    return 1;
}

void daHuwa_c::on_turn_into_egg(daPly_c& player)
{
    if (!player.is_collecting_cap())
        player.register_egg_coin_count(HUWA_COIN_COUNT, 0, 0);
    else
        give_player_coins(player, HUWA_COIN_COUNT, 0);
    kill_and_track_in_death_table();
}

s32 daHuwa_c::on_yoshi_try_eat()
{
    return YOSHI_EAT_HOLD;
}

daHuwa_c* da_huwa_c_class_init()
{
    return new daHuwa_c();
}

ModelFileRef g_huwahuwa_model_model_file(ASSET_HUWAHUWA_MODEL_BMD);
AnimationFileRef g_huwahuwa_move_animation_file(ASSET_HUWAHUWA_MOVE_BCA);
