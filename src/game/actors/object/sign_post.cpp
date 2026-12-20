enum DaObjTatefudaCAssetId {
    ASSET_OBJ_TATEFUDA_BMD = 0x0491,
    ASSET_OBJ_TATEFUDA_KCL = 0x0492
};

#include "game/actors/object/sign_post.h"
#include "game/game_common.h"
#include "game/actor/game_actor.h"
#include "audio/sound_player.h"
#include "game/actor/terrain_actor.h"
#include "game/player/player_actor.h"
#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "game/game_decls.h"
#include "engine/collision/terrain_world.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/model/model_simple.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox.h"
#include "engine/math/approach.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define OBJ_TATEFUDA_POUNDS_LEFT 2
#define OBJ_TATEFUDA_MEGA_KILL_ANGLE DEG(45)
#define OBJ_TATEFUDA_BRAKE FX32_CONST(1.0 / 3)
#define OBJ_TATEFUDA_NO_MSG_PARAM 0xffff
#define OBJ_TATEFUDA_TALK_STEP_READ 2
#define OBJ_TATEFUDA_MSG_TOUCH_HINT 0x74a
#define OBJ_TATEFUDA_MSG_STATE_SCROLL 3
#define OBJ_TATEFUDA_MSG_STATE_CLOSED 9
#define OBJ_TATEFUDA_PTCL_POUND 0xe
#define OBJ_TATEFUDA_SINK_PER_POUND 45
#define OBJ_TATEFUDA_LOST_FRAME 0xe
#define OBJ_TATEFUDA_HAND_BONE 14

#define OBJ_TATEFUDA_CHECK_GRAB_OR_BREAK_BREAK_TIMER_FRAMES 60
#define OBJ_TATEFUDA_ON_GROUND_POUNDED_RESPAWN_DELAY_FRAMES 30
#define OBJ_TATEFUDA_ON_GROUND_POUNDED_POUND_COOLDOWN_FRAMES 15
#define OBJ_TATEFUDA_RESET_RESPAWN_DELAY_FRAMES 30

#define OBJ_TATEFUDA_CLSN_SCALE 0x199

#define OBJ_TATEFUDA_POS_SHIFT 3

#define OBJ_TATEFUDA_SHADOW_ALPHA 15

#define MFLAG_OFF_SCREEN 0x8

typedef int s32;

enum Bool {
    FALSE,
    TRUE
};

struct BMDFile;
struct KCLFile;
struct dActor_c;
struct FxVec3;
union Mat4x3;

struct CLPSBlock;
struct Vector316;

extern "C" ModelFileRef sign_post_model_file;
extern "C" CollisionFileRef sign_post_clsn_file;

enum {
    ACTOR_PLAYER = 191,
    ACTOR_BOMBHEI = 206
};

extern "C" {
extern const short s_tatefuda_held_pose_angles_x[];
extern const VecFx32 s_tatefuda_held_pose_offsets[];

extern u8 g_msg_box_open;
extern u8 g_msg_state;
extern u8 g_show_touch_screen_arrows;
extern unsigned int g_next_actor_update_mask;
extern CLPSBlock g_tatefuda_clps;
}
extern void play_bank3_sound_at_position(unsigned int a, const FxVec3* b);

daObjTatefuda_c* da_obj_tatefuda_c_class_init(void)
{
    return new daObjTatefuda_c;
}

int daObjTatefuda_c::init_resources()
{
    BMDFile* mf = dExtSimpleModel_c::load_file(sign_post_model_file);
    m_model.set_file(mf, 1, -1);
    m_shadow_model.init_cuboid();

    int py = m_pos.y;
    int pz = m_pos.z;
    int px = m_pos.x;
    int py2 = py + FX32_CONST(100);
    FxVec3 v(px, py2, pz);
    dBgCh_Gnd rg;
    rg.set_obj_and_pos(v, 0);
    if (rg.detect_clsn() != 0)
        m_pos.y = rg.clsn_y;

    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    update_shadow_matrix();

    KCLFile* kf = dBgW_Kc::load_file(sign_post_clsn_file);
    m_mesh_collider.set_file(kf, m_clsn_mat, OBJ_TATEFUDA_CLSN_SCALE, m_angle.y, g_tatefuda_clps);

    md_cc_ac_c.init(
            this,
            FX32_CONST(100),
            FX32_CONST(100),
            DCC_TOUCH | DCC_PLAYER_INTERACT | DCC_CHAR_MOVEMENT,
            DCC_GRAB | DCC_FIRE
    );

    m_pounds_left = OBJ_TATEFUDA_POUNDS_LEFT;
    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_home_angle_x = m_angle.x;
    m_home_angle_y = m_angle.y;
    m_home_angle_z = m_angle.z;
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);

    m_with_mesh_clsn.init(this, FX32_CONST(40), FX32_CONST(40), 0, 0);
    m_with_mesh_clsn.start_detecting_water();

    return 1;
}

int daObjTatefuda_c::behavior()
{
    struct FxVec3 v;
    struct FxVec3 vec, vec2;

    {
        enum Bool b = (enum Bool)((m_flags & ACTOR_UPDATE_MASK_STAR_CUTSCENE) != 0);

        if (b != FALSE && (g_next_actor_update_mask & ACTOR_UPDATE_MASK_STAR_CUTSCENE)
            && m_holding_player != 0)
            m_holding_player->drop_actor();
    }

    {
        void* p = m_holding_player;
        if (p != 0 && (enum Bool)((m_flags & ACTOR_FLAG_CARRIED) != 0) != FALSE
            && ((dActor_c*)p)->m_carry_matrix != 0) {
            u32* fp;
            attach_to_holder();
            m_clip_radius = FX32_CONST(32);
            fp = &m_flags;
            *fp = *fp | ACTOR_UPDATE_MASK_STAR_CUTSCENE;
        } else {
            u32* fp;
            m_clip_radius = FX32_CONST(16);
            fp = &m_flags;
            *fp = *fp & ~ACTOR_UPDATE_MASK_STAR_CUTSCENE;
        }
    }

    if (m_hidden != 0) {
        enum Bool b = (enum Bool)((m_flags & MFLAG_OFF_SCREEN) != 0);
        if (b != FALSE && dec_if_above0_byte(&m_respawn_delay) == 0 && dist_to_c_player() > FX32_CONST(2000))
            m_hidden = 0;
        return 1;
    }

    if (m_pounds_left == 0) {
        enum Bool b = (enum Bool)((m_flags & MFLAG_OFF_SCREEN) != 0);
        if (b != FALSE && dec_if_above0_byte(&m_respawn_delay) == 0
            && dist_to_c_player() > FX32_CONST(2000)) {
            m_pounds_left = OBJ_TATEFUDA_POUNDS_LEFT;
            m_pos.y = m_home_pos.y;
            update_model_pos_and_rot_y();
            update_clsn_pos_and_rot();
            update_shadow_matrix();
        }
    }

    if (update_kill_by_mega_char(-OBJ_TATEFUDA_MEGA_KILL_ANGLE, 0, 0, FX32_CONST(70)))
        return 1;

    if (m_break_timer != 0) {
        int x, y, z;
        if (m_mesh_collider.is_enabled())
            m_mesh_collider.disable();
        x = m_pos.x;
        z = m_pos.z;
        y = m_pos.y + FX32_CONST(80);
        v.x = x;
        v.y = y;
        v.z = z;
        if (dec_if_above0_byte(&m_break_timer) != 0) {
            m_particle_handle1 = ParticleFx::EffectSystem::New(m_particle_handle1, PTCL_DEATH_A, v.x, v.y, v.z, 0, 0);
            m_particle_handle2 = ParticleFx::EffectSystem::new_clean_particle(
                    m_particle_handle2, PTCL_DEATH_B, v.x, v.y, v.z, 0
            );
        } else {
            int x2, y2, z2;
            x2 = m_pos.x;
            z2 = m_pos.z;
            y2 = m_pos.y + FX32_CONST(40);
            vec.x = x2;
            vec.y = y2;
            vec.z = z2;
            vec2 = vec;
            disappear_poof_dust_at(vec2);
            reset();
            return 1;
        }
        drop_shadow_scale_xyz(
                m_shadow_model,
                m_shadow_mat,
                FX32_CONST(80),
                FX32_CONST(40),
                FX32_CONST(40),
                OBJ_TATEFUDA_SHADOW_ALPHA
        );
        return 1;
    }

    dec_if_above0_byte(&m_pound_cooldown);
    if (m_hidden == 0)
        is_clsn_in_range(0, 0);
    update_state();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    {
        int s = m_state;
        if (s == STATE_THROWN) {
            rebuild_model_matrix();
        } else if (m_pounds_left == 2 && (u32)s <= 1) {
            drop_shadow_scale_xyz(
                    m_shadow_model,
                    m_shadow_mat,
                    FX32_CONST(80),
                    FX32_CONST(40),
                    FX32_CONST(40),
                    OBJ_TATEFUDA_SHADOW_ALPHA
            );
        }
    }
    return 1;
}

int daObjTatefuda_c::render()
{
    if (m_hidden != 0)
        return 1;
    void* r = m_holding_player;
    if (r != 0) {
        int b = (m_flags & ACTOR_FLAG_CARRIED) != 0;
        if (b && ((dActor_c*)r)->m_carry_matrix != 0) {
            attach_to_holder();
        }
    }
    m_model.render(0);
    return 1;
}

int daObjTatefuda_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    sign_post_model_file.release();
    sign_post_clsn_file.release();
    return 1;
}

typedef void (daObjTatefuda_c::*PMF)();
struct Entry {
    PMF pmf[2];
};
extern Entry s_tatefuda_states[];
void daObjTatefuda_c::update_state()
{
    int j = m_state;
    (this->*s_tatefuda_states[j].pmf[1])();
}

void daObjTatefuda_c::set_state(int state)
{
    m_state = state;
    int j = m_state;
    (this->*s_tatefuda_states[j].pmf[0])();
}

void daObjTatefuda_c::init_carried()
{
    m_horz_speed = 0;
}

void daObjTatefuda_c::carried()
{
    int flags = m_flags;
    bool t;

    t = flags & ACTOR_FLAG_THROWN;
    if (t != false) {
        set_state(STATE_THROWN);
    } else {
        t = flags & ACTOR_FLAG_DROPPED;
        if (t != false) {
            set_state(STATE_DROPPED);
        } else {
            t = flags & ACTOR_FLAG_HELD;
            if (t == false) {
                set_state(STATE_DROPPED);
            }
        }
    }

    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
}

void daObjTatefuda_c::init_thrown()
{
    m_horz_speed = FX32_CONST(80);
    m_speed.y = FX32_CONST(10);
    m_last_holder = m_holding_player;
    m_holding_player = 0;
    {
        u32* p = &md_cc_ac_c.flags;
        *p |= DCC_EGG;
        *p &= ~ACTOR_UPDATE_MASK_STAR_CUTSCENE;
    }
}

void daObjTatefuda_c::on_thrown()
{
    int b;
    struct FxVec3 vec;
    daPly_c* found;
    unsigned id;

    m_angle.x += DEG(45);
    update_pos(0);
    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);

    if (m_with_mesh_clsn.is_on_ground() != 0 || m_with_mesh_clsn.is_on_wall() != 0
        || m_with_mesh_clsn.touches_water() != 0) {
        kill();
        return;
    }

    id = md_cc_ac_c.other_owner;
    if (id != 0) {
        found = static_cast<daPly_c*>(dActor_c::find_with_id(id));
        if (found != 0) {
            if (found != m_last_holder) {
                b = (found)->actor_id_value;
                b = b == ACTOR_PLAYER;
                if (b) {
                    vec.x = m_pos.x;
                    vec.y = m_pos.y;
                    vec.z = m_pos.z;
                    found->hurt(vec, 1, FX32_CONST(12), 1, 0, 1);
                }
            }
        }
    }

    approach_linear(m_horz_speed, 0, OBJ_TATEFUDA_BRAKE);

    if (m_mesh_collider.is_enabled() != 0) {
        m_mesh_collider.disable();
    }

    b = m_flags & MFLAG_OFF_SCREEN;
    b = b != 0;
    if (b) {
        if (dist_to_c_player() > FX32_CONST(2000)) {
            reset();
        }
    }
}

void daObjTatefuda_c::init_dropped()
{
    daPly_c* other;
    int* py;
    FxVec3* src;
    m_horz_speed = 0;
    m_speed.y = 0;
    other = m_holding_player;
    py = &m_pos.y;
    src = &other->m_pos;
    m_pos.x = src->x;
    m_pos.y = src->y;
    m_pos.z = src->z;
    *py += FX32_CONST(100);
    m_last_holder = m_holding_player;
    m_holding_player = 0;
}

void daObjTatefuda_c::on_dropped()
{
    approach_linear(m_angle.x, DEG(90), DEG(22.5));
    update_pos(0);
    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
    if (m_with_mesh_clsn.is_on_ground() || m_with_mesh_clsn.is_on_wall()
        || m_with_mesh_clsn.touches_water()) {
        kill();
    } else {
        rebuild_model_matrix();
        if (m_mesh_collider.is_enabled())
            m_mesh_collider.disable();
    }
}

void daObjTatefuda_c::init_idle()
{ }

void daObjTatefuda_c::idle()
{
    if (try_start_talk() != 0)
        return;
    check_grab_or_break();
}

void daObjTatefuda_c::init_talk()
{
    m_talk_step = 0;
}

void daObjTatefuda_c::on_talk()
{
    struct FxVec3 msg_pos;
    struct FxVec3 tgt;
    struct FxVec3 pl_pos;
    daPly_c* player;
    u16 msg_id;
    u8* talk_step;
    s32 scale;
    s32 talk;
    u8 st;
    s32 tx, ty, tz;
    s32 my, mz, mx;
    s32 ang;
    s16 sin_v, cos_v;
    s32 param;

    msg_id = 0;
    param = create_param;
    player = m_talking_player;
    if (param != OBJ_TATEFUDA_NO_MSG_PARAM) {
        msg_id = param;
    }

    mx = m_pos.x;
    mz = m_pos.z;
    my = m_pos.y + FX32_CONST(80);
    msg_pos.x = mx;
    msg_pos.y = my;
    msg_pos.z = mz;

    scale = FX32_CONST(90.0);
    if (m_pounds_left == 1) {
        scale = FX32_CONST(120.0);
    }
    tx = m_pos.x;
    tgt.x = tx;
    ty = m_pos.y;
    tgt.y = ty;
    tz = m_pos.z;
    tgt.z = tz;

    ang = (unsigned short)m_angle.y;
    sin_v = FX_SinIdx(ang >> 4);
    tx = tx + FX_MUL(scale, sin_v);
    tgt.x = tx;

    ang = (unsigned short)m_angle.y;
    cos_v = FX_CosIdx(ang >> 4);
    tz = tz + FX_MUL(scale, cos_v);
    tgt.z = tz;

    {
        s32* p_pos = &player->m_pos.x;
        pl_pos.x = p_pos[0];
        pl_pos.y = p_pos[1];
        pl_pos.z = p_pos[2];
    }

    talk = player->get_talk_state();
    switch (talk) {
        case 0:
            st = m_talk_step;
            switch (st) {
                case 0:
                    if (vec3_horz_dist(&pl_pos, &tgt) < FX32_CONST(50)) {
                        talk_step = &m_talk_step;
                        *talk_step = (*talk_step + 1);
                    } else if (approach_linear(player->m_angle.y, vec3_horz_angle(&pl_pos, &tgt), DEG(11.25))
                               != 0) {
                        talk_step = &m_talk_step;
                        *talk_step = (*talk_step + 1);
                        player->set_sign_anim(SIGN_ANIM_WALK, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                    }
                    break;
                case 1:
                    if (vec3_approach_horz(&player->m_pos, &tgt, FX32_CONST(10)) != 0) {
                        talk_step = &m_talk_step;
                        *talk_step = (*talk_step + 1);
                    }
                    break;
                case OBJ_TATEFUDA_TALK_STEP_READ:
                    if (approach_linear(player->m_angle.y, (m_angle.y + DEG(180)), DEG(11.25)) != 0) {
                        if (m_pounds_left == 1) {
                            if ((player)->is_sign_anim(SIGN_ANIM_WALK) != 0
                                || (player)->is_sign_anim(SIGN_ANIM_WAIT) != 0) {
                                player->set_sign_anim(
                                        SIGN_ANIM_SQUAT_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0
                                );
                            } else if ((player)->is_sign_anim(SIGN_ANIM_SQUAT_START) != 0
                                       && player->finished_anim() != 0) {
                                player->set_sign_anim(
                                        SIGN_ANIM_CRAWL_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0
                                );
                            } else if ((player)->is_sign_anim(SIGN_ANIM_CRAWL_START) != 0
                                       && player->finished_anim() != 0) {
                                player->show_message2(*this, (s16)msg_id, &msg_pos, 0, 1);
                            }
                        } else {
                            player->set_sign_anim(SIGN_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                            player->show_message2(*this, (s16)msg_id, &msg_pos, 0, 1);
                        }
                    }
                    break;
            }
            break;
        case 1:
            break;
        default:
            set_state(STATE_IDLE);
            break;
    }

    if (g_msg_box_open != 0 && msg_id == OBJ_TATEFUDA_MSG_TOUCH_HINT) {
        switch (g_msg_state) {
            case OBJ_TATEFUDA_MSG_STATE_SCROLL:
                g_show_touch_screen_arrows = 1;
                break;
            case OBJ_TATEFUDA_MSG_STATE_CLOSED:
                g_show_touch_screen_arrows = 0;
                break;
        }
    }

    if (m_flag_seen != g_show_touch_screen_arrows && g_show_touch_screen_arrows != 0) {
        sound_play_bank2_2_d(NCS_SE_SYS_WATCH_LOWER);
    }
    m_flag_seen = g_show_touch_screen_arrows;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

int daObjTatefuda_c::try_start_talk()
{
    unsigned int id = md_cc_ac_c.other_owner;
    if (id == 0)
        return 0;
    if ((md_cc_ac_c.hit_flags & DCC_TOUCHED) == 0)
        return 0;
    if (m_pounds_left == 0)
        return 0;
    daPly_c* other = static_cast<daPly_c*>(dActor_c::find_with_id(id));
    if (other == 0 || !is_player_actor(other))
        return 0;
    int ang = vec3_horz_angle(&m_pos, &other->m_pos);
    if (angle_delta(ang, m_angle.y) > DEG(90))
        return 0;
    m_talking_player = other;
    if (other->start_talk(*this, false) == 0)
        return 0;
    set_state(STATE_TALK);
    return 1;
}

void daObjTatefuda_c::check_grab_or_break()
{
    daPly_c* other;
    unsigned int id = md_cc_ac_c.other_owner;
    if (id == 0)
        return;
    other = static_cast<daPly_c*>(dActor_c::find_with_id(id));
    if (other == 0)
        return;
    {
        if (!is_player_actor(other))
            return;
    }
    if ((md_cc_ac_c.hit_flags & DCC_FIRE) != 0) {
        m_break_timer = OBJ_TATEFUDA_CHECK_GRAB_OR_BREAK_BREAK_TIMER_FRAMES;
        return;
    }
    {
        int ang = vec3_horz_angle(&m_pos, &other->m_pos);
        if (other->create_param != PLAYER_CHAR_WARIO)
            return;
        if (angle_delta(ang, m_angle.y) <= DEG(90))
            return;
    }
    if ((md_cc_ac_c.hit_flags & DCC_GRAB) == 0)
        return;
    if (other->try_grab(*this) == 0)
        return;
    m_holding_player = other;
    set_state(STATE_CARRIED);
}

void daObjTatefuda_c::kill()
{
    FxVec3 pos;
    FxVec3 dust_pos;
    fx32 x = m_pos.x;
    fx32 y = m_pos.y + FX32_CONST(40);
    fx32 z = m_pos.z;
    pos.x = x;
    pos.y = y;
    pos.z = z;
    ParticleFx::EffectSystem::new_simple(OBJ_TATEFUDA_PTCL_POUND, pos.x, pos.y, pos.z);
    dust_pos.x = pos.x;
    dust_pos.y = pos.y;
    dust_pos.z = pos.z;
    disappear_poof_dust_at(dust_pos);
    Audio::play_bank3(NCS_SE_SCT_BLOCK_BURST, m_cam_space_pos);
    reset();
}

void daObjTatefuda_c::on_hit_by_mega_char(daPly_c& player)
{
    player.inc_mega_kill_count();
    play_bank3_sound_at_position(NCS_SE_SCT_HIT_SMALL, &m_cam_space_pos);
    kill_by_mega_char(player);
    m_angle.y = m_prev_angle.y;
}

void daObjTatefuda_c::on_ground_pounded(dActor_c& other)
{
    if (m_pounds_left == 0)
        return;
    if (m_pound_cooldown != 0)
        return;
    Audio::play_bank3(NCS_SE_SCT_PILE_HIT, m_cam_space_pos);
    if (other.create_param == PLAYER_CHAR_WARIO || ((daPly_c&)other).m_is_mega != 0) {
        m_pos.y -= (m_pounds_left * OBJ_TATEFUDA_SINK_PER_POUND) << 12;
        m_pounds_left = 0;
        update_model_pos_and_rot_y();
        update_clsn_pos_and_rot();
        m_respawn_delay = OBJ_TATEFUDA_ON_GROUND_POUNDED_RESPAWN_DELAY_FRAMES;
    } else {
        m_pos.y -= FX32_CONST(45);
        m_pounds_left -= 1;
        update_model_pos_and_rot_y();
        update_clsn_pos_and_rot();
        m_pound_cooldown = OBJ_TATEFUDA_ON_GROUND_POUNDED_POUND_COOLDOWN_FRAMES;
        m_respawn_delay = OBJ_TATEFUDA_ON_GROUND_POUNDED_RESPAWN_DELAY_FRAMES;
    }
}

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

void daObjTatefuda_c::on_attacked1(dActor_c& other)
{
    if (is_actor_id(&other, ACTOR_BOMBHEI)) {
        kill();
    }
}

void daObjTatefuda_c::attach_to_holder()
{
    FxVec3 v;
    FxVec3 lo;
    dExtAnmModel_c* body = (dExtAnmModel_c*)m_holding_player->get_body_model();
    Mat4x3* bones = body->data.transforms;
    int pose = 0;

    if (m_holding_player->is_front_sliding())
        pose = 1;
    if (m_holding_player->lost_grabbed_object()) {
        if ((unsigned int)(body->curr_frame << 4) >> 0x10 < OBJ_TATEFUDA_LOST_FRAME)
            pose = 1;
    }

    approach_linear(m_angle.x, s_tatefuda_held_pose_angles_x[pose], DEG(22.5));

    v.x = 0;
    v.y = 0;
    v.z = 0;
    g_scratch_mtx = body->mat4x3;
    MTX_Concat43(&bones[OBJ_TATEFUDA_HAND_BONE], &g_scratch_mtx, &g_scratch_mtx);
    v.x = g_scratch_mtx.t.x;
    v.y = g_scratch_mtx.t.y;
    v.z = g_scratch_mtx.t.z;

    m_prev_angle.y = m_holding_player->m_angle.y;
    m_angle.y = m_prev_angle.y;

    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, FX32_CONST(8.75), 0);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, -FX32_CONST(8.75), 0);
    matrix4_x3_apply_in_place_to_translation(
            &g_scratch_mtx,
            s_tatefuda_held_pose_offsets[pose].x,
            s_tatefuda_held_pose_offsets[pose].y,
            s_tatefuda_held_pose_offsets[pose].z
    );

    m_pos.x = g_scratch_mtx.t.x;
    m_pos.y = g_scratch_mtx.t.y;
    m_pos.z = g_scratch_mtx.t.z;
    vec3_lsl(&lo, &m_pos, OBJ_TATEFUDA_POS_SHIFT);
    m_pos.x = lo.x;
    m_pos.y = lo.y;
    m_pos.z = lo.z;
    m_model.mat4x3 = g_scratch_mtx;
}

void daObjTatefuda_c::rebuild_model_matrix()
{
    struct FxVec3 v;
    vec3_asr(&v, &m_pos, OBJ_TATEFUDA_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, FX32_CONST(8.75), 0);
    matrix4_x3_apply_in_place_to_rotation_zxy_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, -FX32_CONST(8.75), 0);
    m_model.mat4x3 = g_scratch_mtx;
}

void daObjTatefuda_c::update_shadow_matrix()
{
    matrix4_x3_from_rotation_y(&m_shadow_mat, m_angle.y);
    m_shadow_mat.t.x = m_pos.x >> 3;
    m_shadow_mat.t.y = m_pos.y >> 3;
    m_shadow_mat.t.z = m_pos.z >> 3;
}

void daObjTatefuda_c::reset()
{
    m_hidden = 1;
    m_respawn_delay = OBJ_TATEFUDA_RESET_RESPAWN_DELAY_FRAMES;
    m_break_timer = 0;
    m_particle_handle1 = 0;
    m_particle_handle2 = 0;
    m_pos.x = m_home_pos.x;
    m_pos.y = m_home_pos.y;
    m_pos.z = m_home_pos.z;
    m_angle.x = m_home_angle_x;
    m_angle.y = m_home_angle_y;
    m_angle.z = m_home_angle_z;
    m_pounds_left = OBJ_TATEFUDA_POUNDS_LEFT;
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    update_shadow_matrix();
    set_state(STATE_IDLE);
    m_mega_knockback = 0;
    md_cc_ac_c.init(
            this,
            FX32_CONST(100),
            FX32_CONST(100),
            DCC_TOUCH | DCC_PLAYER_INTERACT | DCC_CHAR_MOVEMENT,
            DCC_GRAB | DCC_FIRE
    );
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    md_cc_ac_c.clear();
}

ModelFileRef sign_post_model_file(ASSET_OBJ_TATEFUDA_BMD);
CollisionFileRef sign_post_clsn_file(ASSET_OBJ_TATEFUDA_KCL);
Entry s_tatefuda_states[5] = {
    { &daObjTatefuda_c::init_idle, &daObjTatefuda_c::idle },
    { &daObjTatefuda_c::init_talk, &daObjTatefuda_c::on_talk },
    { &daObjTatefuda_c::init_carried, &daObjTatefuda_c::carried },
    { &daObjTatefuda_c::init_thrown, &daObjTatefuda_c::on_thrown },
    { &daObjTatefuda_c::init_dropped, &daObjTatefuda_c::on_dropped },
};

const short s_tatefuda_held_pose_angles_x[2] = { (short)0x8000, (short)0xc000 };

const VecFx32 s_tatefuda_held_pose_offsets[2] = {
    { 0x6000, 0xa00, 0x0 },
    { 0x6000, -0xa000, -0xa000 },
};
