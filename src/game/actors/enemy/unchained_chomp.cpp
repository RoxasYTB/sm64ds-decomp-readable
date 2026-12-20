#include "engine/math/vector3_s16.h"
#include "game/game_mode.h"
#include "engine/math/approach.h"

#pragma defer_codegen off

#include "game/actors/enemy/unchained_chomp.h"
#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "game/game_common.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "engine/path/path_cursor.h"
#include "engine/collision/terrain_query_ray.h"
#include "game/player/player_actor.h"
#include "game/actors/item/power_star.h"
#include "game/actor/game_actor.h"
#include "engine/collision/hitbox.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"

namespace CoreLib {
s16 atan2(s32, s32);
}

#define WANWAN2_HALT_FRAMES 90
#define WANWAN2_SHADOW_ALPHA 15
#define WANWAN2_NUM_LINKS 6
#define WANWAN2_CHAIN_END (WANWAN2_NUM_LINKS - 1)
#define WANWAN2_HURT_DAMAGE 2
#define WANWAN2_VS_STAR_PARAM 0x30
#define WANWAN2_LINK_DAMPING 0xbb8
#define WANWAN2_COIN_SPAWN_BEHAVIOR 2
#define WANWAN2_COIN_LAUNCH_SPEED_Y 4
#define WANWAN2_COIN_INTERVAL_FRAMES 200
#define WANWAN2_TURN_DIVISOR 0x10
#define WANWAN2_TURN_BAND 0x20
#define WANWAN2_PATH_PARAM_MASK 0xff
#define WANWAN2_SPAWN_PARAM_SHIFT 8
#define WANWAN2_SPAWN_PARAM_MASK 0xf
#define WANWAN2_UNUSED_ALPHA 0x1f
#define WANWAN2_UNUSED_COUNT 3

enum {
    da_wanwan2_actor_yoshi_egg = 9,
    da_wanwan2_actor_star = 0xb2,
    da_wanwan2_actor_silver_star = 0xb3,
    da_wanwan2_actor_starbase = 0xb4,
    da_wanwan2_actor_player = 0xbf,
    da_wanwan2_actor_coin = 0x120
};

enum {
    da_wanwan2_hit_mega = 0x10,
    da_wanwan2_hit_egg = 0x2000,
    da_wanwan2_hit_explosion = 0x4000
};

enum {
    da_wanwan2_snd_floor_hit = 0x39,
    da_wanwan2_snd_coin_spawn = 0x3a
};

struct ChompPmfSelf;
typedef int (ChompPmfSelf::*chomp_pmf)();
struct ChompState {
    chomp_pmf enter;
    chomp_pmf execute;
};
struct ChompPmfSelf {
    char pad[0x668];
    ChompState* state;
};

extern ModelFileRef g_wanwan2_model_file;
extern ModelFileRef g_wanwan2_chain_model_file;
extern AnimationFileRef g_wanwan2_wait_animation_file;
extern AnimationFileRef g_wanwan2_attack_animation_file;

struct Vector316;
struct dCc_c;

void play_bank3_sound_at_position(unsigned int, const FxVec3*);
void load_silver_star_and_number();
void unload_silver_star_and_number();

extern ModelFileRef g_star_box_model_file;
extern ChompState s_wanwan2_walk_state;
int wanwan2_execute_walk(daWanwan2_c*);
int wanwan2_enter_walk(daWanwan2_c*);
int s_walk_execute_pmf[2] = { (int)&wanwan2_execute_walk, 0 };
int s_walk_enter_pmf[2] = { (int)&wanwan2_enter_walk, 0 };
s32 s_contact_body_offset[3] = { 0, -0xa0000, 0 };
extern unsigned char g_game_mode;

daWanwan2_c::~daWanwan2_c()
{ }

int daWanwan2_c::probe_floor_below()
{
    FxVec3 va;
    FxVec3 vb;
    int ya, yb;
    dBgCh_Lin line1;
    dBgCh_Lin line2;
    va.x = 0;
    va.y = 0;
    va.z = 0;
    vb.x = 0;
    vb.y = 0;
    vb.z = 0;
    va.x = m_pos.x;
    ya = m_pos.y;
    va.y = ya;
    va.z = m_pos.z;
    vb.x = m_pos.x;
    yb = m_pos.y;
    vb.y = yb;
    vb.z = m_pos.z;
    va.y = ya + FX32_CONST(10);
    vb.y = yb - FX32_CONST(184);
    line1.set_obj_and_line(va, vb, (dActor_c*)this);
    if (line1.detect_clsn()) {
        return 1;
    }
    return 0;
}

enum Bool {
    FALSE,
    TRUE
};

void daWanwan2_c::check_chomp_contact()
{
    FxVec3 v;
    daPly_c* other;

    int flags;
    u32 id;

    v.x = s_contact_body_offset[0];
    v.y = s_contact_body_offset[1];
    v.z = s_contact_body_offset[2];
    this->md_cc_ac_pos_c.set_pos_relative_to_actor(v);
    id = this->md_cc_ac_pos_c.other_owner;
    if (id == 0)
        return;
    other = static_cast<daPly_c*>(dActor_c::find_with_id(id));
    if (other == 0)
        return;
    flags = this->md_cc_ac_pos_c.hit_flags;
    if (flags & da_wanwan2_hit_explosion) {
        this->m_halt_timer = WANWAN2_HALT_FRAMES;
        this->m_scale.x = FX32_CONST(2);
        this->m_scale.y = this->m_scale.x;
        this->m_scale.z = this->m_scale.y;
        return;
    }
    if (flags & da_wanwan2_hit_mega) {
        this->m_halt_timer = WANWAN2_HALT_FRAMES;
        this->m_scale.x = FX32_CONST(2);
        this->m_scale.y = this->m_scale.x;
        this->m_scale.z = this->m_scale.y;
        return;
    }

    {
        enum Bool b = (enum Bool)(other->actor_id_value == da_wanwan2_actor_yoshi_egg);
        if (b != FALSE && (flags & da_wanwan2_hit_egg)) {
            this->m_halt_timer = WANWAN2_HALT_FRAMES;
            this->m_scale.x = FX32_CONST(2);
            this->m_scale.y = this->m_scale.x;
            this->m_scale.z = this->m_scale.y;
            return;
        }
    }
    {
        enum Bool b = (enum Bool)(other->actor_id_value == da_wanwan2_actor_player);
        if (b == FALSE)
            return;
    }
    if (other->m_is_vanish != 0)
        return;
    {
        FxVec3 pos;
        pos.x = this->m_pos.x;
        pos.y = this->m_pos.y;
        pos.z = this->m_pos.z;
        other->hurt(pos, WANWAN2_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
    }
}

static inline int IsVsMode(void)
{
    return g_game_mode == GAME_MODE_VS;
}

void daWanwan2_c::update_chain_end_actor()
{
    if (this->m_chain_end_done != 0)
        return;

    if (!IsVsMode()) {
        if (this->m_chain_end_actor_id == 0) {
            dActor_c* a = dActor_c::spawn(
                    da_wanwan2_actor_silver_star,
                    0,
                    this->m_link_pos[WANWAN2_CHAIN_END],
                    0,
                    this->m_area_id,
                    -1
            );
            if (a != 0)
                this->m_chain_end_actor_id = a->unique_id;
        } else {
            dActor_c* a = dActor_c::find_with_id(this->m_chain_end_actor_id);
            if (a != 0) {
                if (((daStar_c*)a)->m_state == daStar_c::STATE_COLLECT_BEGIN) {
                    this->m_chain_end_done = 1;
                    this->m_chain_end_actor_id = 0;
                    return;
                }
                a->m_pos.x = this->m_link_pos[WANWAN2_CHAIN_END].x;
                a->m_pos.y = this->m_link_pos[WANWAN2_CHAIN_END].y;
                a->m_pos.z = this->m_link_pos[WANWAN2_CHAIN_END].z;
                return;
            }
            this->m_chain_end_done = 1;
            this->m_chain_end_actor_id = 0;
        }
    } else {
        if (this->m_chain_end_actor_id == 0) {
            dActor_c* a = dActor_c::spawn(
                    da_wanwan2_actor_star,
                    this->m_spawn_param | WANWAN2_VS_STAR_PARAM,
                    this->m_link_pos[WANWAN2_CHAIN_END],
                    0,
                    this->m_area_id,
                    -1
            );
            if (a != 0)
                this->m_chain_end_actor_id = a->unique_id;
            dActor_c::spawn(
                    da_wanwan2_actor_starbase,
                    this->m_spawn_param | WANWAN2_VS_STAR_PARAM,
                    this->m_link_pos[WANWAN2_CHAIN_END],
                    0,
                    this->m_area_id,
                    -1
            );
        } else {
            dActor_c* a = dActor_c::find_with_id(this->m_chain_end_actor_id);
            if (a != 0) {
                if (((daStar_c*)a)->m_state == daStar_c::STATE_COLLECT_BEGIN) {
                    this->m_chain_end_done = 1;
                    this->m_chain_end_actor_id = 0;
                    return;
                }
                a->m_pos.x = this->m_link_pos[WANWAN2_CHAIN_END].x;
                a->m_pos.y = this->m_link_pos[WANWAN2_CHAIN_END].y;
                a->m_pos.z = this->m_link_pos[WANWAN2_CHAIN_END].z;
                return;
            }
            this->m_chain_end_done = 1;
            this->m_chain_end_actor_id = 0;
        }
    }
}

void daWanwan2_c::update_chain()
{
    FxVec3 in, out, cur, delta, added, next_pos, step, damped_step;
    FxVec3 *pos, *vel, *src;
    int* heights;
    int loop;
    int ang_off;
    int idx, val, ang, hlen;
    s16 angz;

    pos = this->m_link_pos;
    vel = this->m_link_vel;
    heights = this->m_link_min_y;

    in.z = -FX32_CONST(250);
    in.x = 0;
    in.y = 0;
    out.x = 0;
    out.y = 0;
    out.z = 0;

    matrix4_x3_from_rotation_xyz_ext(&g_scratch_mtx, this->m_angle.x, this->m_angle.y, this->m_angle.z);
    MTX_MultVec43(&in, &g_scratch_mtx, &out);
    vec3_add(&added, &this->m_pos, &out);

    {
        int ax = added.x, ay = added.y, az = added.z;
        int* chain_timer;
        int zin;
        loop = 0;
        cur.x = ax;
        cur.y = ay;
        cur.z = az;
        this->m_link_pos[0].x = ax;
        ay = cur.y;
        chain_timer = &this->m_chain_timer;
        this->m_link_pos[0].y = ay;
        {
            int cz = cur.z;
            zin = 0x32000;
            this->m_link_pos[0].z = cz;
            {
                int c = *chain_timer;
                *chain_timer = c + 1;
            }
        }
        in.z = zin;
        ang_off = loop;
        in.x = 0;
        in.y = 0;
    }

    for (; loop < WANWAN2_NUM_LINKS;) {
        if (loop != 0)
            src = pos - 1;
        else
            src = &cur;
        delta.x = vel->x + (pos->x - src->x);
        delta.z = vel->z + (pos->z - src->z);
        val = (pos->y + vel->y) - FX32_CONST(2)
                + FX_MUL(FX_SinIdx((u16)(s16)(ang_off + (this->m_chain_timer << 12)) >> 4), -FX32_CONST(10));
        if (val <= *heights)
            val = *heights;
        delta.y = val - src->y;
        ang = CoreLib::atan2(delta.x, delta.z);
        hlen = vec3_horz_len(&delta);
        angz = -CoreLib::atan2(delta.y, hlen);
        matrix4_x3_from_rotation_y(&g_scratch_mtx, ang);
        matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, angz);
        MTX_MultVec43(&in, &g_scratch_mtx, &out);
        vel->x = pos->x;
        vel->y = pos->y;
        vel->z = pos->z;
        vec3_add(&next_pos, src, &out);
        pos->x = next_pos.x;
        pos->y = next_pos.y;
        pos->z = next_pos.z;
        vec3_sub(&step, pos, vel);
        vec3_mul_scalar(&damped_step, &step, WANWAN2_LINK_DAMPING);
        vel->x = damped_step.x;
        vel->y = damped_step.y;
        vel->z = damped_step.z;
        *heights = this->m_pos.y - FX32_CONST(200);
        if (*heights - pos->y > FX32_CONST(200))
            *heights = pos->y;
        ang_off += DEG(45);
        vel++;
        pos++;
        loop++;
        heights = heights + 1;
    }
}

int wanwan2_execute_walk(daWanwan2_c* c)
{
    c->m_anm_model.speed = FX32_ONE;
    c->m_anm_model.advance();
    c->update_chain();
    c->check_chomp_contact();
    c->update_chain_end_actor();
    return 1;
}

int wanwan2_enter_walk(daWanwan2_c* c)
{
    c->m_anm_model.set_anim((BCAFile*)g_wanwan2_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daWanwan2_c::set_state(ChompState* p)
{
    ChompPmfSelf* c = (ChompPmfSelf*)this;
    c->state = p;
    ChompState* q = c->state;
    if (q->enter == 0)
        return 1;
    return (c->*(q->enter))();
}

void daWanwan2_c::update_body_and_link_matrices()
{
    Mat4x3 identity;
    int i;
    dExtSimpleModel_c* mdst;
    matrix4_x3_from_rotation_xyz_ext(&m_anm_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = m_pos.y >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;
    drop_shadow_rad_height(
            m_shadow_model, m_anm_model.mat4x3, FX32_CONST(350), FX32_CONST(500), WANWAN2_SHADOW_ALPHA
    );
    identity = g_identity_matrix4x3;
    i = 0;
    mdst = m_models;
    for (; i < da_wanwan2_num_links; i++) {
        mdst->mat4x3 = identity;
        m_models[i].mat4x3.t.x = m_link_pos[i].x >> 3;
        m_models[i].mat4x3.t.y = m_link_pos[i].y >> 3;
        m_models[i].mat4x3.t.z = m_link_pos[i].z >> 3;
        drop_shadow_rad_height(
                m_shadow_models[i], mdst->mat4x3, FX32_CONST(120), FX32_CONST(500), WANWAN2_SHADOW_ALPHA
        );
        mdst++;
    }
}

int daWanwan2_c::cleanup_resources()
{
    g_star_box_model_file.release();
    g_wanwan2_model_file.release();
    g_wanwan2_chain_model_file.release();
    g_wanwan2_wait_animation_file.release();
    g_wanwan2_attack_animation_file.release();
    unload_silver_star_and_number();
    return 1;
}

void daWanwan2_c::on_pending_destroy()
{ }

int daWanwan2_c::render()
{
    m_anm_model.render(&m_scale);
    for (int i = 0; i < WANWAN2_NUM_LINKS - 1; i++)
        m_models[i].render(0);
    return 1;
}

int daWanwan2_c::behavior()
{
    dec_if_above0_short(&m_coin_timer);
    dec_if_above0_short(&m_mute_sound_timer);
    if (dec_if_above0_short(&m_halt_timer) != 0) {
        approach_linear(m_scale.x, FX32_ONE, FX32_CONST(0.3125));
        m_scale.z = m_scale.x;
        m_scale.y = m_scale.z;
        update_body_and_link_matrices();
        m_horz_speed = 0;
        update_pos(&md_cc_ac_pos_c);
        if (probe_floor_below() != 0) {
            m_terminal_velocity = 0;
        }
        md_cc_ac_pos_c.clear();
        md_cc_ac_pos_c.refresh_frame();
        return 1;
    }

    m_terminal_velocity = -FX32_CONST(60);

    {
        ChompState* q = (ChompState*)m_state_pair;
        if (q->execute != 0) {
            (((ChompPmfSelf*)this)->*(q->execute))();
        }
    }

    m_horz_speed = FX32_CONST(23);
    update_pos(&md_cc_ac_pos_c);

    if (probe_floor_below() != 0) {
        if (m_mute_sound_timer == 0) {
            play_bank3_sound_at_position(da_wanwan2_snd_floor_hit, &m_cam_space_pos);
        }
        m_speed.y = FX32_CONST(20);
        huge_landing_dust(true);
    }

    if (IsVsMode() && m_coin_timer == 0) {
        int q16 = DEG(360) / m_path_node_index;
        short spd = (short)q16;
        closest_player();

        FxVec3 v(0, WANWAN2_COIN_LAUNCH_SPEED_Y, 0);

        dActor_c* sp = dActor_c::spawn(
                da_wanwan2_actor_coin, WANWAN2_COIN_SPAWN_BEHAVIOR, m_pos, (const Vector316*)0, m_area_id, -1
        );
        if (m_mute_sound_timer == 0) {
            play_bank3_sound_at_position(da_wanwan2_snd_coin_spawn, &m_cam_space_pos);
        }
        if (sp != 0) {
            sp->m_prev_angle.x = 0;
            sp->m_prev_angle.y = spd;
            sp->m_prev_angle.z = 0;
            int vx = v.x;
            int vy = v.y;
            sp->m_speed.x = vx << 12;
            sp->m_speed.y = vy << 12;
            sp->m_speed.z = vx << 12;
        }
        m_coin_timer = WANWAN2_COIN_INTERVAL_FRAMES;
    }

    {
        FxVec3 node;
        FxVec3 diff;
        PathRef path;
        path.from_id(mPathID);
        path.get_node(node, m_path_node_index);

        vec3_sub(&diff, &m_pos, &node);

        if (VEC_Mag(&diff) < FX32_CONST(400)) {
            m_path_node_index += 1;
            if (m_path_node_index >= m_num_path_nodes) {
                m_path_node_index = 0;
            }
            path.get_node(node, m_path_node_index);
        }

        short ang = vec3_horz_angle(&m_pos, &node);
        m_target_angle = ang;

        approach_angle(
                &m_prev_angle.y, m_target_angle, WANWAN2_TURN_DIVISOR, WANWAN2_TURN_BAND, DEG(7.03125)
        );

        m_angle.y = m_prev_angle.y;

        update_body_and_link_matrices();
        md_cc_ac_pos_c.clear();

        daPly_c* p = closest_player();
        if (p != 0 && p->m_is_vanish == 0) {
            md_cc_ac_pos_c.refresh_frame();
        }
        return 1;
    }
}

int daWanwan2_c::init_resources()
{
    dExtSimpleModel_c::load_file(g_star_box_model_file);
    m_anm_model.set_file(dExtSimpleModel_c::load_file(g_wanwan2_model_file), 1, -1);
    dExtSimpleModel_c::load_file(g_wanwan2_chain_model_file);
    dExtFrameCtrl_c::load_file(g_wanwan2_wait_animation_file);
    dExtFrameCtrl_c::load_file(g_wanwan2_attack_animation_file);
    load_silver_star_and_number();

    for (int i = 0; i < da_wanwan2_num_links; i++)
        m_models[i].set_file((BMDFile*)g_wanwan2_chain_model_file.file_ptr, 1, -1);

    m_shadow_model.init_cylinder();
    for (int i = 0; i < da_wanwan2_num_links; i++)
        m_shadow_models[i].init_cylinder();

    mPathID = create_param & WANWAN2_PATH_PARAM_MASK;
    m_spawn_param = (create_param >> WANWAN2_SPAWN_PARAM_SHIFT) & WANWAN2_SPAWN_PARAM_MASK;
    if (mPathID == WANWAN2_PATH_PARAM_MASK)
        mPathID = 0;

    {
        PathRef path;
        path.from_id(mPathID);
        m_num_path_nodes = path.count_points();
    }

    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);

    {
        FxVec3 offset;
        offset.x = s_contact_body_offset[0];
        offset.y = s_contact_body_offset[1];
        offset.z = s_contact_body_offset[2];
        md_cc_ac_pos_c.init(
                this,
                offset,
                FX32_CONST(170),
                FX32_CONST(320),
                DCC_CHAR_PROJECTILE | DCC_ENEMY,
                DCC_MEGA_CHARACTER | DCC_EGG | DCC_EXPLOSION
        );
    }

    m_unused_alpha = WANWAN2_UNUSED_ALPHA;
    m_unused_count = WANWAN2_UNUSED_COUNT;

    m_angle.y = m_prev_angle.y;
    m_target_angle = m_angle.y;

    m_chain_end_actor_id = 0;
    m_unused_word = 0;

    {
        int i = 0;
        do {
            m_link_pos[i].x = m_pos.x;
            m_link_pos[i].y = m_pos.y;
            m_link_pos[i].z = m_pos.z;
            i++;
        } while (i < da_wanwan2_num_links);
    }

    m_coin_timer = WANWAN2_COIN_INTERVAL_FRAMES;

    {
        PathRef path;
        path.from_id(mPathID);
        m_path_node_index = 1;
        path.get_node(m_pos, m_path_node_index);
    }

    m_pos.y += FX32_CONST(100);
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;

    this->set_state(&s_wanwan2_walk_state);
    return 1;
}

s32 daWanwan2_c::on_aimed_at_with_egg()
{
    return 0;
}

daWanwan2_c* da_wanwan2_c_class_init()
{
    return new daWanwan2_c();
}

extern "C" SpawnInfo<daWanwan2_c> g_profile_wanwan2 = {
    da_wanwan2_c_class_init, 0x0151, 0x0151, 0x10000002, 0x00190000, 0x00190000, 0x01f40000, 0x01f40000,
};

enum DaWanwan2CAssetId {
    ASSET_CHAIN_BMD = 0x9c01,
    ASSET_WANWAN_BMD = 0x9c02,
    ASSET_WANWAN_ATTACK_BCA = 0x9c03,
    ASSET_WANWAN_WAIT_BCA = 0x9c04
};

ModelFileRef g_wanwan2_model_file(ASSET_WANWAN_BMD);
ModelFileRef g_wanwan2_chain_model_file(ASSET_CHAIN_BMD);
AnimationFileRef g_wanwan2_wait_animation_file(ASSET_WANWAN_WAIT_BCA);
AnimationFileRef g_wanwan2_attack_animation_file(ASSET_WANWAN_ATTACK_BCA);
ChompState s_wanwan2_walk_state = {
    *(chomp_pmf*)&s_walk_enter_pmf,
    *(chomp_pmf*)&s_walk_execute_pmf,
};
