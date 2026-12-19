#include "game/game_decls.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/particle/particle_engine.h"
#include "nitro/fx/fx_types.h"
#include "game/actors/enemy/spiny.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/particle/particle_decls.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "game/actor/spawn_params.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define TGZ_HURT_DAMAGE 2

#define TGZ_ST_KNOCKED_AWAY_INIT_ACTION_TIMER_FRAMES 45
#define TGZ_INIT_RESOURCES_DESPAWN_TIMER_FRAMES 44

#define TGZ_POS_SHIFT 3

#define TGZ_VULN_FLAGS (DCC_MEGA_CHARACTER | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_EGG | DCC_YOSHI_TONGUE | DCC_FIRE)

#define TGZ_SHADOW_ALPHA 15
#define TGZ_GROUND_PROBE_HEIGHT FX32_CONST(200)
#define TGZ_TUMBLE_SPEED 0x4e20
#define TGZ_DROP_BOUNCE_PERCENT 60
#define TGZ_KNOCKBACK_BOUNCE_PERCENT 50
#define TGZ_PERCENT 100
#define TGZ_DROWN_DEPTH FX32_CONST(200)
#define TGZ_TURN_RATE 0x64
#define TGZ_WALK_SPEED 0x1b33
#define TGZ_PROFILE_FLAG_10000000 0x10000000

#pragma defer_codegen off

#define STATE_SPIN 0
#define STATE_WALK 1
#define STATE_KNOCKBACK 2
#define STATE_YOSHI_MOUTH 3
#define STATE_SPIT 4
#define STATE_KNOCKED_AWAY 5

#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191

#define TGZ_BCA (g_tgz_walk_anim_file.file_ptr)

enum DaTgzCAssetId {
    ASSET_TOGEZO_WALK_BCA = 0x042b
};

AnimationFileRef g_tgz_walk_anim_file(ASSET_TOGEZO_WALK_BCA);

typedef daTgz_c::state_func TgzState;
typedef daTgz_c::MachineState TgzStateRecord;

TgzStateRecord g_tgz_states[6] = {
    { &daTgz_c::st_spin_init, &daTgz_c::st_spin_main },
    { (TgzState)&daTgz_c::st_walk_init, &daTgz_c::st_walk_main },
    { &daTgz_c::st_knockback_init, &daTgz_c::st_knockback_main },
    { &daTgz_c::st_yoshi_mouth_init, &daTgz_c::st_yoshi_mouth_main },
    { &daTgz_c::st_spit_init, &daTgz_c::st_spit_main },
    { &daTgz_c::st_knocked_away_init, &daTgz_c::st_knocked_away_main },
};

extern "C" {
extern ModelFileRef g_paipo_model_file;
extern ModelFileRef g_togezo_model_file;

extern int g_water_height;
extern signed char g_current_sublevel;
}
int surface_info_test_flag0_x20(int* p);
void play_bank3_sound_at_position(unsigned int id, const FxVec3* pos);

daTgz_c::~daTgz_c()
{ }

int daTgz_c::on_yoshi_try_eat()
{
    return YOSHI_EAT_HOLD;
}

int daTgz_c::on_aimed_at_with_egg()
{
    return FX32_CONST(30);
}

int daTgz_c::get_height_above_water()
{
    if (this->m_water_y == 0) {
        dBgCh_Gnd rg;
        FxVec3 pos;
        {
            int y = this->m_pos.y;
            int z = this->m_pos.z;
            int y2 = y + FX32_CONST(200);
            int x = this->m_pos.x;
            pos.x = x;
            pos.y = y2;
            pos.z = z;
        }
        rg.set_obj_and_pos(pos, this);
        rg.start_detecting_water();
        if (rg.detect_clsn() != 0 && surface_info_test_flag0_x20((int*)&rg.surface) != 0)
            this->m_water_y = rg.clsn_y;
        else
            return 0;
        rg.stop_detecting_water();
    }
    return this->m_pos.y - this->m_water_y;
}

int daTgz_c::is_underwater()
{
    int water_y = this->m_water_y;
    if (water_y == 0)
        return 0;
    return water_y > this->m_pos.y;
}

void daTgz_c::update_ground_collision(dBgCh_Actr* clsn)
{
    FxVec3 pos;
    FxVec3 normal;
    FxVec3 wallnormal;

    d_bg_ch_actr_update_discrete_no_lava_veneer(clsn);
    if (clsn->is_on_ground()) {
        dBgCh_Gnd rc;
        {
            int actor_y = this->m_pos.y;
            int pz = this->m_pos.z;
            int py = actor_y + TGZ_GROUND_PROBE_HEIGHT;
            pos.x = this->m_pos.x;
            pos.y = py;
            pos.z = pz;
        }
        rc.start_detecting_toxic();
        rc.set_obj_and_pos(pos, this);
        if (rc.detect_clsn()) {
            if (clps_is_toxic((int*)&rc.surface) != 0 && this->m_pos.y < rc.clsn_y) {
                this->poof_dust();
                play_bank3_sound_at_position(NCS_SE_SCT_ENEMYDOWN, &this->m_cam_space_pos);
                this->mark_for_destruction();
                return;
            }
            {
                dBgPi* fr = clsn->get_floor_result();
                fr->surface.copy_normal_to(normal);
            }
            if (normal.y != 0) {
                this->m_speed.y
                        = -(FX_Div(FX_MUL(normal.x, this->m_speed.x) + FX_MUL(normal.z, this->m_speed.z),
                                   normal.y)
                            + FX32_CONST(8));
            }
            this->m_angle.x = this->get_pitch_along_heading(&normal, this->m_angle.y);
            this->m_angle.z = this->get_pitch_along_heading(&normal, (this->m_angle.y - DEG(90)));
        }
    }
    if (clsn->is_on_wall()) {
        dBgPi* wr = clsn->get_wall_result();
        wr->surface.copy_normal_to(wallnormal);
    }
}

void daTgz_c::handle_player_collision()
{
    daPly_c* player;
    int b;

    if (this->find_egg(this->md_cc_ac_c) != 0) {
        FxVec3 v;
        v.x = this->m_pos.x;
        v.y = this->m_pos.y;
        v.z = this->m_pos.z;
        this->spawn_coins(v, 1, FX32_CONST(2), 0);
        this->poof_dust();
        play_bank3_sound_at_position(NCS_SE_SCT_ENEMYDOWN, &this->m_cam_space_pos);
        this->mark_for_destruction();
        return;
    }

    {
        unsigned int id = this->md_cc_ac_c.other_owner;
        if (id == 0)
            return;
        player = (daPly_c*)dActor_c::find_with_id(id);
    }
    if (player == 0)
        return;

    b = (player->actor_id_value == ACTOR_PLAYER);
    if (b == 0)
        return;

    b = ((this->m_flags & MFLAG_YOSHI_MOUTH_A) != 0);
    if (b != 0) {
        this->set_state(STATE_YOSHI_MOUTH);
        return;
    }

    if ((this->md_cc_ac_c.hit_flags & (DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_FIRE))
        || player->is_on_shell() != 0 || player->m_is_metal != 0) {
        if (this->m_state != STATE_WALK)
            return;
        Audio::play_bank0(NCS_SE_PT_ENEMY_HIT, this->m_cam_space_pos);
        this->m_chase_player = player;
        this->set_state(STATE_KNOCKBACK);
        return;
    }

    if (this->md_cc_ac_c.hit_flags & DCC_MEGA_CHARACTER) {
        this->m_prev_angle.y = vec3_horz_angle(&player->m_pos, &this->m_pos);
        player->inc_mega_kill_count();
        this->set_state(STATE_KNOCKED_AWAY);
        return;
    }

    if (this->m_state == STATE_SPIT)
        return;

    {
        FxVec3 v;
        v.x = this->m_pos.x;
        v.y = this->m_pos.y;
        v.z = this->m_pos.z;
        player->hurt(v, TGZ_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
    }
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

static inline int is_being_eaten(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_A) != 0;
}

void daTgz_c::handle_player_collision_spinning()
{
    unsigned int id = this->md_cc_ac_c.other_owner;
    if (id == 0)
        return;
    daPly_c* player = (daPly_c*)dActor_c::find_with_id(id);
    if (player == 0)
        return;
    if (!is_player_actor(player))
        return;
    if (is_being_eaten(this)) {
        this->set_state(STATE_YOSHI_MOUTH);
        return;
    }
    int flags = this->md_cc_ac_c.hit_flags;
    if ((flags & DCC_MEGA_CHARACTER) != 0) {
        this->m_prev_angle.y = vec3_horz_angle(&player->m_pos, &this->m_pos);
        this->m_angle.y = this->m_prev_angle.y + DEG(180);
        player->inc_mega_kill_count();
        this->set_state(STATE_KNOCKED_AWAY);
        return;
    }
    if ((flags & DCC_FIRE) != 0)
        return;
    FxVec3 v;
    v.x = this->m_pos.x;
    v.y = this->m_pos.y;
    v.z = this->m_pos.z;
    player->hurt(v, TGZ_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
}

void daTgz_c::update_tumble_matrix()
{
    int v[3];
    vec3_asr(reinterpret_cast<FxVec3*>(v), &this->m_pos, TGZ_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, v[0], v[1], v[2]);
    int aim_height = this->on_aimed_at_with_egg();
    matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, aim_height >> 3, 0);
    matrix4_x3_apply_in_place_to_rotation_zxy_ext(
            &g_scratch_mtx, this->m_angle.x, this->m_angle.y, this->m_angle.z
    );
    int aim_height_again = this->on_aimed_at_with_egg();
    matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, (-aim_height_again) >> 3, 0);
    this->m_anm_model.mat4x3 = g_scratch_mtx;
}

void daTgz_c::update_model_matrix()
{
    int v = this->m_state;
    int b = 1;
    Mat4x3* m;
    if (v != 0)
        b = (v == STATE_SPIT);
    if (b)
        m = &this->m_model.mat4x3;
    else
        m = &this->m_anm_model.mat4x3;
    matrix4_x3_from_rotation_zxy_ext(m, this->m_angle.x, this->m_angle.y, this->m_angle.z);
    m->t.x = this->m_pos.x >> 3;
    m->t.y = this->m_pos.y >> 3;
    m->t.z = this->m_pos.z >> 3;
}

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
}

void daTgz_c::update_matrix_and_shadow()
{
    if (is_in_yoshi_mouth(this))
        return;
    if (this->m_state == STATE_KNOCKED_AWAY)
        this->update_tumble_matrix();
    else
        this->update_model_matrix();
    this->m_shadow_matrix.t.x = this->m_pos.x >> 3;
    this->m_shadow_matrix.t.y = this->m_pos.y >> 3;
    this->m_shadow_matrix.t.z = this->m_pos.z >> 3;
    this->drop_shadow_rad_height(
            this->m_shadow_model, this->m_shadow_matrix, FX32_CONST(80), FX32_CONST(800), TGZ_SHADOW_ALPHA
    );
}

int daTgz_c::st_knocked_away_main()
{
    m_angle.x = m_angle.x - DEG(22.5);
    m_anm_model.dExtFrameCtrl_c::advance();
    update_pos(&md_cc_ac_c);

    if (m_horz_speed >= m_with_mesh_clsn.m_radius || m_speed.y >= m_with_mesh_clsn.m_radius)
        d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
    else
        d_bg_ch_actr_update_discrete_no_lava_veneer(&m_with_mesh_clsn);

    if (m_with_mesh_clsn.just_hit_ground() || dec_if_above0_byte(&m_action_timer) == 0) {
        FxVec3 v;
        v.x = m_pos.x;
        v.y = m_pos.y;
        v.z = m_pos.z;
        spawn_coins(v, 1, FX32_CONST(2), 0);
        poof_dust();
        play_bank3_sound_at_position(NCS_SE_SCT_ENEMYDOWN, &m_cam_space_pos);
        mark_for_destruction();
    }
    return 1;
}

int daTgz_c::st_knocked_away_init()
{
    Audio::play_bank0(NCS_SE_PT_HIT_S, m_cam_space_pos);
    m_horz_speed = FX32_CONST(10);
    m_speed.y = FX32_CONST(40);
    m_angle.x = 0;
    m_angle.z = 0;
    m_action_timer = TGZ_ST_KNOCKED_AWAY_INIT_ACTION_TIMER_FRAMES;
    m_anm_model.set_anim((BCAFile*)TGZ_BCA, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_CONST(4);
    int aim_height = on_aimed_at_with_egg();
    ParticleFx::EffectSystem::new_simple(PTCL_KNOCK_AWAY_A, m_pos.x, m_pos.y + aim_height, m_pos.z);
    int aim_height_again = on_aimed_at_with_egg();
    ParticleFx::EffectSystem::new_simple(PTCL_KNOCK_AWAY_B, m_pos.x, m_pos.y + aim_height_again, m_pos.z);
    m_state = STATE_KNOCKED_AWAY;
    return 1;
}

int daTgz_c::st_spit_main()
{
    FxVec3 vec;
    int x, y, z;
    int d;

    m_angle.x = m_angle.x + TGZ_TUMBLE_SPEED;

    if (m_horz_speed >= m_with_mesh_clsn.m_radius || m_speed.y >= m_with_mesh_clsn.m_radius)
        d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
    else
        d_bg_ch_actr_update_discrete_no_lava_veneer(&m_with_mesh_clsn);

    if (m_with_mesh_clsn.just_hit_ground()) {
        m_speed.y = m_speed.y * -TGZ_DROP_BOUNCE_PERCENT / TGZ_PERCENT;
        if (m_speed.y > FX32_CONST(8)) {
            x = m_pos.x;
            y = m_pos.y + FX32_CONST(40);
            z = m_pos.z;
            vec.x = x;
            vec.y = y;
            vec.z = z;
            ParticleFx::EffectSystem::new_simple(PTCL_LANDING_DUST, vec.x, vec.y, vec.z);
            play_bank3_sound_at(NCS_SE_SCT_TGZ_BOUND, &m_cam_space_pos);
        } else {
            m_speed.y = 0;
            m_angle.x = 0;
            m_with_mesh_clsn.clear_lim_mov_flag();
            this->set_state(STATE_WALK);
        }
    }

    d = m_water_y ? m_pos.y - m_water_y : 0;
    if (d < -FX32_CONST(200)) {
        poof_dust();
        play_bank3_sound_at_position(NCS_SE_SCT_DISAPPEAR, &m_cam_space_pos);
        mark_for_destruction();
    }

    update_pos(&md_cc_ac_c);
    this->handle_player_collision();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daTgz_c::st_spit_init()
{
    dActor_c* carrier;
    s16 sinv;
    s16 cosv;
    s16 carrier_yaw;
    FxVec3 v;
    int one;

    m_flags &= ~ACTOR_FLAG_SPAT_OUT;
    m_horz_speed = FX32_CONST(10);
    m_speed.y = 0;

    carrier = m_eating_player;
    carrier_yaw = carrier->m_angle.y;
    m_angle.x = 0;
    m_angle.y = carrier_yaw;
    m_angle.z = 0;

    m_prev_angle.y = m_angle.y;

    carrier = m_eating_player;
    one = 1;
    int* src = &carrier->m_pos.x;
    m_pos.x = src[0];
    m_pos.y = src[1];
    m_pos.z = src[2];

    sinv = FX_SinIdx((u16)m_angle.y >> 4);
    m_pos.x = m_pos.x + FX_MUL(sinv, FX32_CONST(60));
    m_pos.y = m_pos.y + FX32_CONST(133);
    cosv = FX_CosIdx((u16)m_angle.y >> 4);
    m_pos.z = m_pos.z + FX_MUL(cosv, FX32_CONST(60));

    carrier = m_eating_player;
    {
        int ty = carrier->m_pos.y;
        int tz = carrier->m_pos.z;
        int ty2 = ty + FX32_CONST(80);
        int tx = carrier->m_pos.x;
        v.x = tx;
        v.y = ty2;
        v.z = tz;
    }

    detect_raycast_clsn(v, m_pos, one);

    m_eating_player = 0;
    m_with_mesh_clsn.set_lim_mov_flag();

    m_state = STATE_SPIT;
    return 1;
}

static inline int is_flag_set(dActor_c* actor, u32 bit)
{
    return (actor->m_flags & bit) != 0;
}

int daTgz_c::st_yoshi_mouth_main()
{
    if (is_in_yoshi_mouth(this)) {
        dActor_c* carrier = m_eating_player;

        int* src = &carrier->m_pos.x;
        m_pos.x = src[0];
        m_pos.y = src[1];
        m_pos.z = src[2];
    }
    if (is_flag_set(this, ACTOR_FLAG_SPAT_OUT))
        this->set_state(STATE_SPIT);
    else if (!is_being_eaten(this) && !is_in_yoshi_mouth(this)) {
        m_eating_player = 0;
        this->set_state(STATE_WALK);
    }
    return 1;
}

int daTgz_c::st_yoshi_mouth_init()
{
    m_horz_speed = 0;
    md_cc_ac_c.clear();
    m_state = STATE_YOSHI_MOUTH;
    return 1;
}

int daTgz_c::st_knockback_main()
{
    int v;

    d_bg_ch_actr_update_discrete_no_lava_veneer(&m_with_mesh_clsn);
    if (m_with_mesh_clsn.just_hit_ground() != 0)
        m_speed.y = m_speed.y * -TGZ_KNOCKBACK_BOUNCE_PERCENT / TGZ_PERCENT;
    else if (m_with_mesh_clsn.is_on_ground() != 0) {
        m_speed.y = 0;
        m_with_mesh_clsn.clear_lim_mov_flag();
        m_chase_player = 0;
        m_prev_angle.y = m_angle.y;
        this->set_state(STATE_WALK);
    }

    if (m_water_y != 0)
        v = m_pos.y - m_water_y;
    else
        v = 0;

    if (v < -TGZ_DROWN_DEPTH) {
        poof_dust();
        play_bank3_sound_at_position(NCS_SE_SCT_DISAPPEAR, &m_cam_space_pos);
        mark_for_destruction();
    }

    m_anm_model.dExtFrameCtrl_c::advance();
    update_pos(&md_cc_ac_c);
    this->handle_player_collision();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daTgz_c::st_knockback_init()
{
    m_horz_speed = FX32_CONST(5);
    m_speed.y = FX32_CONST(13);
    short ang = vec3_horz_angle(&m_chase_player->m_pos, &m_pos);
    m_prev_angle.y = ang;
    m_with_mesh_clsn.set_lim_mov_flag();
    m_state = STATE_KNOCKBACK;
    return 1;
}

int daTgz_c::st_walk_main()
{
    int d;
    approach_linear(m_angle.y, m_turn_target, TGZ_TURN_RATE);
    m_prev_angle.y = m_angle.y;
    m_anm_model.dExtFrameCtrl_c::advance();
    this->handle_player_collision();
    if (m_water_y)
        d = m_pos.y - m_water_y;
    else
        d = 0;
    if (d < -FX32_CONST(200)) {
        poof_dust();
        play_bank3_sound_at_position(NCS_SE_SCT_DISAPPEAR, &m_cam_space_pos);
        mark_for_destruction();
    }
    update_pos(&md_cc_ac_c);
    this->update_ground_collision(&m_with_mesh_clsn);
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    if (dec_if_above0_byte(&m_action_timer) == 0)
        this->set_state(STATE_WALK);
    return 1;
}

void daTgz_c::st_walk_init()
{
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_anm_model.set_anim((BCAFile*)TGZ_BCA, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_ONE;
    m_with_mesh_clsn.set_height(FX32_CONST(40));
    m_horz_speed = TGZ_WALK_SPEED;
    m_turn_target = random_int_internal(&g_actor_rng.value);
    m_action_timer = random_int_internal(&g_actor_rng.value);
    m_state = STATE_WALK;
}

int daTgz_c::st_spin_main()
{
    int underwater;
    int d;
    int x, y, z;
    FxVec3 vec;

    m_angle.x = m_angle.x + TGZ_TUMBLE_SPEED;
    update_pos(&md_cc_ac_c);
    this->handle_player_collision_spinning();
    m_with_mesh_clsn.set_lim_mov_flag();
    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);

    underwater = this->is_underwater();
    if (underwater) {
        if (m_in_water == 0) {
            play_bank3_sound_at_position(NCS_SE_SCT_DIVE, &m_cam_space_pos);
            ParticleFx::EffectSystem::new_big_splash(m_pos.x, g_water_height, m_pos.z);
            m_ripple_id
                    = ParticleFx::EffectSystem::New(m_ripple_id, PTCL_RIPPLE, m_pos.x, g_water_height, m_pos.z, 0, 0);
        }
        m_vert_accel = -FX32_CONST(0.25);
        m_terminal_velocity = -FX32_CONST(5);
        m_horz_speed = FX32_CONST(2);
    } else {
        m_vert_accel = -FX32_CONST(2);
        m_terminal_velocity = -FX32_CONST(60);
        m_horz_speed = FX32_CONST(4);
    }
    m_in_water = underwater;

    if (m_with_mesh_clsn.just_hit_ground()) {
        m_speed.y = (m_speed.y * -TGZ_DROP_BOUNCE_PERCENT) / TGZ_PERCENT;
        d = m_water_y ? m_pos.y - m_water_y : 0;
        if (d < -FX32_CONST(200)) {
            poof_dust();
            play_bank3_sound_at_position(NCS_SE_SCT_DISAPPEAR, &m_cam_space_pos);
            mark_for_destruction();
        } else if (m_speed.y < FX32_CONST(10)) {
            m_speed.y = 0;
            m_angle.x = m_prev_angle.x;
            m_angle.y = m_prev_angle.y;
            m_angle.z = m_prev_angle.z;
            m_with_mesh_clsn.clear_lim_mov_flag();
            m_flags |= TGZ_PROFILE_FLAG_10000000;
            this->set_state(STATE_WALK);
        } else {
            x = m_pos.x;
            y = m_pos.y + FX32_CONST(40);
            z = m_pos.z;
            vec.x = x;
            vec.y = y;
            vec.z = z;
            ParticleFx::EffectSystem::new_simple(PTCL_LANDING_DUST, vec.x, vec.y, vec.z);
            play_bank3_sound_at(NCS_SE_SCT_TGZ_BOUND, &m_cam_space_pos);
        }
    }

    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daTgz_c::st_spin_init()
{
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_horz_speed = FX32_CONST(4);
    m_speed.y = FX32_CONST(25);
    m_with_mesh_clsn.set_lim_mov_flag();
    m_state = STATE_SPIN;
    return 1;
}

void daTgz_c::call_state_update()
{
    TgzState* p = &this->m_state_desc->update;
    (this->**p)();
}

void daTgz_c::call_state_enter()
{
    TgzState* p = &this->m_state_desc->enter;
    (this->**p)();
}

void daTgz_c::set_state(int i)
{
    this->m_state_desc = &g_tgz_states[i];
    this->call_state_enter();
}

int daTgz_c::cleanup_resources()
{
    g_paipo_model_file.release();
    g_togezo_model_file.release();
    g_tgz_walk_anim_file.release();
    return 1;
}

void daTgz_c::on_pending_destroy()
{ }

int daTgz_c::render()
{
    if (is_in_yoshi_mouth(this))
        return 1;
    int s = m_state;
    if (s == STATE_SPIN || s == STATE_SPIT)
        m_model.render(0);
    else
        m_anm_model.render(0);
    return 1;
}

int daTgz_c::behavior()
{
    if ((m_state != STATE_WALK || m_with_mesh_clsn.is_on_ground()) && m_state != STATE_SPIT
        && m_state != STATE_KNOCKED_AWAY && is_too_far_away_from_player(FX32_CONST(1500))) {
        if (dec_if_above0_byte(&m_despawn_timer) == 0) {
            mark_for_destruction();
            return 1;
        }
    } else {
        this->get_height_above_water();
        this->call_state_update();
        make_vanish_luigi_work(md_cc_ac_c);
        this->update_matrix_and_shadow();
        if (g_current_sublevel == SUBLEVEL_RAINBOW_CRUISE && m_pos.y <= -FX32_CONST(5632)) {
            poof_dust();
            play_bank3_sound_at_position(NCS_SE_SCT_ENEMYDOWN, &m_cam_space_pos);
            mark_for_destruction();
        }
    }
    return 1;
}

int daTgz_c::init_resources()
{
    BMDFile* bmd;
    bmd = dExtSimpleModel_c::load_file(g_paipo_model_file);
    m_model.set_file(bmd, 1, -1);
    bmd = dExtSimpleModel_c::load_file(g_togezo_model_file);
    m_anm_model.set_file(bmd, 1, -1);
    dExtFrameCtrl_c::load_file(g_tgz_walk_anim_file);
    m_anm_model.set_anim((BCAFile*)TGZ_BCA, ANIM_LOOP, FX32_ONE, 0);
    if (!m_shadow_model.init_cylinder())
        return 0;
    md_cc_ac_c.init(this, FX32_CONST(45), FX32_CONST(60), DCC_ENEMY, TGZ_VULN_FLAGS);
    m_with_mesh_clsn.init(this, FX32_CONST(45.0), 0, &m_prev_angle, &m_angle);
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    m_despawn_timer = TGZ_INIT_RESOURCES_DESPAWN_TIMER_FRAMES;
    this->set_state(STATE_SPIN);
    m_shadow_matrix = g_identity_matrix4x3;
    this->update_matrix_and_shadow();
    return 1;
}

void daTgz_c::on_turn_into_egg(daPly_c& player)
{
    if (player.is_collecting_cap())
        give_player_coins(player, 1, 0);
    else
        player.register_egg_coin_count(1, 0, 0);
    mark_for_destruction();
}

daTgz_c* da_tgz_c_class_init()
{
    return new daTgz_c;
}

SpawnInfo<daTgz_c> g_profile_togezo
        = { da_tgz_c_class_init, 0x0104, 0x0076, 0x10000002, 0, 0x3c000, 0x01000000, 0x007d0000 };
