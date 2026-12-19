#include "game/game_common.h"
#include "game/actors/enemy/chain_chomp.h"
#include "game/actors/enemy/bob_omb.h"
#include "game/actors/object/stump.h"
#include "game/actors/object/chain_chomp_fence.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "game/camera/camera.h"
#include "audio/sound_player.h"
#include "engine/collision/hitbox.h"
#include "engine/animation/frame_control.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define ESCAPE_STEP_FACE_PLAYER 0
#define ESCAPE_STEP_HOP_1 1
#define ESCAPE_STEP_HOP_2 2
#define ESCAPE_STEP_HOP_3 3
#define ESCAPE_STEP_HOP_4 4
#define ESCAPE_STEP_HOP_TO_ANCHOR 5
#define ESCAPE_STEP_LUNGE_AT_FENCE 6
#define ESCAPE_STEP_LAND 7
#define ESCAPE_STEP_WAIT_EVENT_END 8
#define ESCAPE_STEP_WAIT_DESPAWN 9

#define WANWAN_NUM_LINKS 7
#define WANWAN_VULN_FLAGS 0x26ff0
#define WANWAN_SHADOW_ALPHA 15
#define WANWAN_SHADOW_DEPTH_SCALE FX32_CONST(0.09375)
#define WANWAN_LINK_SCALE 0xb68
#define WANWAN_BROKEN_CHAIN_SCALE_BONUS 0x190
#define WANWAN_TURN_STEP 0x190
#define WANWAN_AIM_STEP 0x320
#define WANWAN_STUMP_SPAWN_PARAM 0x11
#define WANWAN_SHADOW_MIN_HEIGHT FX32_ONE
#define WANWAN_HURT_DAMAGE 3
#define WANWAN_WAIT_FRAMES 120
#define WANWAN_ATTACK_HOLD_FRAMES 60
#define WANWAN_PITCH_DIVISOR 4
#define WANWAN_CHAIN_STRETCH_RATE FX32_CONST(0.5)
#define WANWAN_ESCAPE_STEP_FRAMES 60
#define WANWAN_DAMAGE_FRAMES 60
#define STATE_WAIT 0
#define STATE_WALK 1
#define STATE_ATTACK 2
#define STATE_ESCAPE_DEMO 3
#define STATE_BOMB_DAMAGE 4
#define STATE_GIANT_DAMAGE 5

#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_CLIP_RENDER 0x2

enum {
    YOSHI_EGG_ID = 9,
    STUMP_ACTOR_ID = 0x1b,
    FENCE_ACTOR_ID = 0x29,
    kPlayerActorId = 0xbf,
    kBobOmbActorId = 0xce,
    REST_LIFT = 0xc8000,
    CHAIN_SLACK = 0x50000,
    CHAIN_MAX = 0x64000
};

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

extern "C" {
extern ModelFileRef g_wanwan_model_file;
extern ModelFileRef g_wanwan_chain_model_file;
extern AnimationFileRef g_wanwan_wait_animation_file;
extern AnimationFileRef g_wanwan_attack_animation_file;
extern int s_wanwan_contact_offset[];
extern dCamera_c* g_camera;

int angle_delta(int a, int b);
}

namespace CoreLib {
s16 atan2(s32, s32);
}

#define set_chomp_anim(self, bca) \
    (self)->m_anm_model.set_anim((BCAFile *)(bca).file_ptr, ANIM_LOOP, FX32_ONE, 0)

daWanwan_c* da_wanwan_c_class_init()
{
    return new daWanwan_c();
}

int daWanwan_c::init_resources()
{
    BMDFile* f = dExtSimpleModel_c::load_file(g_wanwan_model_file);
    m_anm_model.set_file(f, 1, 1);
    dExtSimpleModel_c::load_file(g_wanwan_chain_model_file);
    dExtFrameCtrl_c::load_file(g_wanwan_wait_animation_file);
    dExtFrameCtrl_c::load_file(g_wanwan_attack_animation_file);

    for (int index = 0; index < WANWAN_NUM_LINKS; index++)
        m_link_models[index].set_file((BMDFile*)g_wanwan_chain_model_file.file_ptr, 1, 1);

    m_shadow_model.init_cylinder();
    for (int index = 0; index < WANWAN_NUM_LINKS; index++)
        m_link_shadows[index].init_cylinder();

    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);

    {
        FxVec3 v;
        v.x = s_wanwan_contact_offset[0];
        v.y = s_wanwan_contact_offset[1];
        v.z = s_wanwan_contact_offset[2];
        md_cc_ac_pos_c.init(
                this, v, FX32_CONST(150), FX32_CONST(300), DCC_CHAR_PROJECTILE | DCC_ENEMY, WANWAN_VULN_FLAGS
        );
    }

    set_state(STATE_WALK);

    {
        int cnt = 0;
        daWanwan_c* dest = this;
        do {
            dest->m_link_pos[0].x = m_pos.x;
            cnt = cnt + 1;
            dest->m_link_pos[0].y = m_pos.y;
            dest->m_link_pos[0].z = m_pos.z;
            dest = (daWanwan_c*)((char*)dest + sizeof(FxVec3));
        } while (cnt < WANWAN_NUM_LINKS);
    }

    m_spawn_pos.x = m_pos.x;
    m_spawn_pos.y = m_pos.y;
    m_spawn_pos.z = m_pos.z;

    dActor_c* spawned = dActor_c::spawn(STUMP_ACTOR_ID, WANWAN_STUMP_SPAWN_PARAM, m_pos, 0, m_area_id, -1);
    m_stump_unique_id = spawned->unique_id;
    ((daObjPile_c*)spawned)->m_busy = 1;
    m_fence_unique_id = 0;

    m_pos.x += REST_LIFT;
    m_pos.y += REST_LIFT;
    m_pos.z += REST_LIFT;

    m_chain_extension = CHAIN_SLACK;
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    return 1;
}

int daWanwan_c::behavior()
{
    m_is_on_ground = 0;
    {
        int rest = m_spawn_pos.y + REST_LIFT;
        if (m_pos.y <= rest) {
            m_pos.y = rest;
            if (m_was_on_ground == 0)
                play_landing_effects();
            m_is_on_ground = 1;
        }
    }
    m_was_on_ground = m_is_on_ground;
    if (m_fence_unique_id == 0) {
        dActor_c* fence = dActor_c::find_with_actor_id(FENCE_ACTOR_ID, 0);
        m_fence_unique_id = fence->unique_id;
    }
    update_state();
    update_pos(&md_cc_ac_pos_c);
    handle_cylinder_hit();
    if (m_chain_broken == 0)
        restrict_to_chain();
    update_chain_segments();
    if (m_chain_broken == 0) {
        cap_chain_to_pivot();
        pin_chain_to_head();
    }
    update_model_transform();
    {
        FxVec3 v;
        v.x = s_wanwan_contact_offset[0];
        v.y = s_wanwan_contact_offset[1];
        v.z = s_wanwan_contact_offset[2];
        md_cc_ac_pos_c.set_pos_relative_to_actor(v);
    }
    md_cc_ac_pos_c.clear();
    if (closest_player()->m_is_vanish == 0)
        md_cc_ac_pos_c.refresh_frame();
    return 1;
}

int daWanwan_c::render()
{
    m_anm_model.render(&m_scale);

    int j = 0;
    dExtSimpleModel_c* p = m_link_models;
    for (;;) {
        p->render(0);
        j++;
        p = p + 1;
        if (j >= WANWAN_NUM_LINKS)
            break;
    }
    return 1;
}

int daWanwan_c::cleanup_resources()
{
    g_wanwan_model_file.release();
    g_wanwan_chain_model_file.release();
    g_wanwan_wait_animation_file.release();
    g_wanwan_attack_animation_file.release();
    return 1;
}

void daWanwan_c::update_model_transform()
{
    Mat4x3 identity;
    int index;
    int t;
    dExtSimpleModel_c* m;
    daWanwan_c* e;
    daWanwan_c* o;
    dExtShadowModel_c* sm;
    matrix4_x3_from_rotation_xyz_ext(&m_anm_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = m_pos.y >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;
    t = m_pos.y - m_spawn_pos.y;
    if (t <= FX32_CONST(1))
        t = FX32_CONST(1);
    drop_shadow_rad_height(
            m_shadow_model,
            m_anm_model.mat4x3,
            FX32_CONST(350) - FX_MUL(t, WANWAN_SHADOW_DEPTH_SCALE),
            t + FX32_CONST(40),
            WANWAN_SHADOW_ALPHA
    );
    identity = g_identity_matrix4x3;
    sm = m_link_shadows;
    index = 0;
    m = m_link_models;
    e = this;
    o = this;
    for (; index < WANWAN_NUM_LINKS; index++) {
        m->mat4x3 = identity;
        o->m_link_models[0].mat4x3.t.x = e->m_link_pos[0].x >> 3;
        o->m_link_models[0].mat4x3.t.y = e->m_link_pos[0].y >> 3;
        o->m_link_models[0].mat4x3.t.z = e->m_link_pos[0].z >> 3;
        t = e->m_link_pos[0].y - m_spawn_pos.y;
        if (t <= WANWAN_SHADOW_MIN_HEIGHT)
            t = WANWAN_SHADOW_MIN_HEIGHT;
        drop_shadow_rad_height(
                *sm,
                m->mat4x3,
                FX32_CONST(120) - FX_MUL(t, WANWAN_SHADOW_DEPTH_SCALE),
                t + FX32_CONST(40),
                WANWAN_SHADOW_ALPHA
        );
        m++;
        e = (daWanwan_c*)((char*)e + sizeof(FxVec3));
        o = (daWanwan_c*)((char*)o + sizeof(dExtSimpleModel_c));
        sm++;
    }
}

void daWanwan_c::update_chain_segments()
{
    int yoff;
    FxVec3 dvec;
    FxVec3 head;
    FxVec3 rotated;
    FxVec3 saved;
    FxVec3 link_pos;
    FxVec3 sum;
    FxVec3 diff;
    FxVec3 mul;
    int scale;
    FxVec3* seg;
    FxVec3* dest;
    int* bound;
    int state;
    short ang_y;
    short ang_x;
    FxVec3* previous;
    int index;

    head.x = 0;
    head.y = 0;
    rotated.x = 0;
    rotated.y = 0;
    rotated.z = 0;
    head.z = -REST_LIFT;

    seg = &m_link_pos[1];
    dest = &m_link_delta[1];
    state = m_state;
    bound = m_link_floor_y;
    scale = WANWAN_LINK_SCALE;
    yoff = -FX32_CONST(5);

    if (state == STATE_ATTACK || state == STATE_BOMB_DAMAGE) {
        if (m_chain_broken == 0) {
            scale += FX32_CONST(7.5);
            yoff = 0;
        } else {
            scale += WANWAN_BROKEN_CHAIN_SCALE_BONUS;
        }
    }

    matrix4_x3_from_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    MTX_MultVec43(&head, &g_scratch_mtx, &rotated);
    vec3_add(&link_pos, &m_pos, &rotated);
    saved.x = link_pos.x;
    saved.y = link_pos.y;
    saved.z = link_pos.z;
    m_link_pos[0].x = link_pos.x;
    m_link_pos[0].y = saved.y;
    m_link_pos[0].z = saved.z;

    head.z = m_chain_extension;
    head.x = 0;
    head.y = 0;
    rotated.x = 0;
    rotated.y = 0;
    rotated.z = 0;
    index = 1;

    for (; index < WANWAN_NUM_LINKS; index++, bound++) {
        if (index == 0)
            previous = &saved;
        else
            previous = seg - 1;

        dvec.x = (seg->x - previous->x) + dest->x;
        dvec.z = (seg->z - previous->z) + dest->z;
        {
            int t = (seg->y + dest->y) + yoff;
            if (t <= *bound)
                t = *bound;
            dvec.y = t - previous->y;
        }

        ang_y = CoreLib::atan2(dvec.x, dvec.z);
        ang_x = (short)(-CoreLib::atan2(dvec.y, vec3_horz_len(&dvec)));
        matrix4_x3_from_rotation_y(&g_scratch_mtx, ang_y);
        matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, ang_x);
        MTX_MultVec43(&head, &g_scratch_mtx, &rotated);

        dest->x = seg->x;
        dest->y = seg->y;
        dest->z = seg->z;
        vec3_add(&sum, previous, &rotated);
        seg->x = sum.x;
        seg->y = sum.y;
        seg->z = sum.z;
        vec3_sub(&diff, seg, dest);
        vec3_mul_scalar(&mul, &diff, scale);
        dest->x = mul.x;
        dest->y = mul.y;
        dest->z = mul.z;

        if (*bound <= m_spawn_pos.y)
            *bound = m_spawn_pos.y + FX32_CONST(40);

        seg++;
        dest++;
    }
}

void daWanwan_c::cap_chain_to_pivot()
{
    FxVec3 dir;
    FxVec3 head;
    FxVec3 turned_vec;
    FxVec3 sum;
    FxVec3 prevpos;
    FxVec3 diff;
    FxVec3 delta;
    FxVec3 scaled;
    FxVec3 mul;
    short ang_y;
    FxVec3* target;
    FxVec3* cur;
    u32 cursor;
    short ang_x;
    int index;
    int z;

    z = m_chain_extension;
    head.x = 0;
    head.y = 0;
    head.z = z;
    turned_vec.x = 0;
    turned_vec.y = 0;
    turned_vec.z = 0;

    prevpos.x = m_spawn_pos.x;
    {
        int py = m_spawn_pos.y;
        prevpos.y = py;
        prevpos.z = m_spawn_pos.z;
        prevpos.y = py + FX32_CONST(30);
    }

    z = m_chain_extension;
    head.x = 0;
    head.y = 0;
    head.z = z;
    turned_vec.x = 0;
    turned_vec.y = 0;
    turned_vec.z = 0;

    cursor = (u32)&m_link_pos[WANWAN_NUM_LINKS - 1];
    index = WANWAN_NUM_LINKS - 1;
    do {
        cur = (FxVec3*)cursor;
        target = (index == WANWAN_NUM_LINKS - 1) ? &prevpos : cur + 1;
        vec3_sub(&diff, cur, target);
        dir.x = diff.x;
        dir.y = diff.y;
        dir.z = diff.z;
        ang_y = CoreLib::atan2(dir.x, dir.z);
        ang_x = (short)(-CoreLib::atan2(dir.y, vec3_horz_len(&dir)));
        matrix4_x3_from_rotation_y(&g_scratch_mtx, ang_y);
        matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, ang_x);
        MTX_MultVec43(&head, &g_scratch_mtx, &turned_vec);
        sum.x = cur->x;
        sum.y = cur->y;
        sum.z = cur->z;
        vec3_add(&delta, target, &turned_vec);
        cur->x = delta.x;
        cur->y = delta.y;
        cur->z = delta.z;
        vec3_sub(&scaled, cur, &sum);
        vec3_mul_scalar(&mul, &scaled, WANWAN_LINK_SCALE);
        sum.x = mul.x;
        sum.y = mul.y;
        sum.z = mul.z;
        --index;
        cursor -= sizeof(*cur);
    } while (index >= 0);
}

void daWanwan_c::pin_chain_to_head()
{
    FxVec3* p;
    int index;
    FxVec3 diff;
    FxVec3 scaled;

    vec3_sub(&diff, &m_pos, &m_link_pos[0]);
    p = &m_link_pos[0];
    index = 0;
    do {
        vec3_mul_scalar(&scaled, &diff, (WANWAN_NUM_LINKS - index) / WANWAN_NUM_LINKS);
        VEC_Add(p, &scaled, p);
        index++;
        p++;
    } while (index < WANWAN_NUM_LINKS);
}

void daWanwan_c::handle_cylinder_hit()
{
    dActor_c* other;
    unsigned id;
    int ang;

    if ((unsigned)(m_state - STATE_ESCAPE_DEMO) <= STATE_BOMB_DAMAGE - STATE_ESCAPE_DEMO)
        return;
    id = md_cc_ac_pos_c.other_owner;
    if (id == 0)
        return;
    other = dActor_c::find_with_id(id);
    if (other == 0)
        return;

    if (is_actor_id(other, YOSHI_EGG_ID)) {
        if (md_cc_ac_pos_c.hit_flags & DCC_EGG) {
            m_scale.x = FX32_CONST(2);
            m_scale.y = m_scale.x;
            m_scale.z = m_scale.y;
            set_state(STATE_WAIT);
            return;
        }
    }

    if (md_cc_ac_pos_c.hit_flags & DCC_EXPLOSION) {
        m_scale.x = FX32_CONST(2);
        m_scale.y = m_scale.x;
        m_scale.z = m_scale.y;
        set_state(STATE_BOMB_DAMAGE);
        return;
    }

    if (is_actor_id(other, kPlayerActorId)) {
        ang = vec3_horz_angle(&m_pos, &other->m_pos);
        if (md_cc_ac_pos_c.hit_flags & DCC_MEGA_CHARACTER) {
            set_state(STATE_GIANT_DAMAGE);
            m_prev_angle.y = other->m_angle.y;
        }
        if (angle_delta(ang, m_angle.y) < DEG(90)) {
            FxVec3 v;
            v.x = m_pos.x;
            v.y = m_pos.y;
            v.z = m_pos.z;
            ((daPly_c*)other)->hurt(v, WANWAN_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
        }
    }

    if (m_state == STATE_BOMB_DAMAGE)
        return;
    if (is_actor_id(other, kBobOmbActorId)) {
        ((daBmb_c*)other)->explode();
        set_state(STATE_BOMB_DAMAGE);
    }
}

void daWanwan_c::restrict_to_chain()
{
    FxVec3 v;
    FxVec3 out;
    int len;
    int lim;
    vec3_sub(&v, &m_pos, &m_spawn_pos);
    len = VEC_Mag(&v);
    lim = m_chain_extension * WANWAN_NUM_LINKS + REST_LIFT;
    if (len <= lim)
        return;
    v.x = FX_MUL(v.x, FX_Div(lim, len));
    v.y = FX_MUL(v.y, FX_Div(lim, len));
    v.z = FX_MUL(v.z, FX_Div(lim, len));
    vec3_add(&out, &m_spawn_pos, &v);
    m_pos.x = out.x;
    m_pos.y = out.y;
    m_pos.z = out.z;
    if (m_state != STATE_ATTACK)
        return;
    if (m_chain_extension == CHAIN_MAX) {
        m_horz_speed = 0;
        m_speed.y = 0;
    }
}

void daWanwan_c::play_landing_effects()
{
    play_bank3_sound_at(NCS_SE_SCT_WANWAN_WALK, &m_cam_space_pos);
    huge_landing_dust(true);
}

int daWanwan_c::try_start_release_cutscene()
{
    daObjPile_c* stump = (daObjPile_c*)dActor_c::find_with_id(m_stump_unique_id);
    if (stump->m_steps_left == 0
        && closest_player()->set_no_control_state(PLAYER_NOCTRL_FACE_CAMERA, -1, 0) != 0) {
        set_state(STATE_ESCAPE_DEMO);
        m_chain_broken = 1;
        return 1;
    }
    return 0;
}

typedef void (daWanwan_c::*wanwan_pmf)();

extern "C" wanwan_pmf s_state_wait_init_pmf;
extern "C" wanwan_pmf s_state_wait_main_pmf;
extern "C" wanwan_pmf s_state_walk_init_pmf;
extern "C" wanwan_pmf s_state_walk_main_pmf;
extern "C" wanwan_pmf s_state_attack_init_pmf;
extern "C" wanwan_pmf s_state_attack_main_pmf;
extern "C" wanwan_pmf s_state_escape_demo_init_pmf;
extern "C" wanwan_pmf s_state_escape_demo_main_pmf;
extern "C" wanwan_pmf s_state_bomb_damage_init_pmf;
extern "C" wanwan_pmf s_state_bomb_damage_main_pmf;
extern "C" wanwan_pmf s_state_giant_damage_init_pmf;
extern "C" wanwan_pmf s_state_giant_damage_main_pmf;

extern "C" char s_wait_state_name[];
extern "C" char s_walk_state_name[];
extern "C" char s_attack_state_name[];
extern "C" char s_escape_demo_state_name[];
extern "C" char s_bomb_damage_state_name[];
extern "C" char s_giant_damage_state_name[];

struct WanwanStateRow {
    wanwan_pmf enter;
    wanwan_pmf update;
    const char* name;
};
extern "C" WanwanStateRow s_wanwan_states[6];

void daWanwan_c::update_state()
{
    (this->*s_wanwan_states[m_state].update)();
}

void daWanwan_c::set_state(int index)
{
    m_state = index;
    (this->*s_wanwan_states[m_state].enter)();
}

void daWanwan_c::state_wait_init()
{
    m_speed.y = 0;
    m_horz_speed = 0;
    m_action_timer = WANWAN_WAIT_FRAMES;
    set_chomp_anim(this, g_wanwan_wait_animation_file);
}

void daWanwan_c::state_wait_main()
{
    m_speed.y = 0;
    approach_linear(m_scale.x, FX32_ONE, FX32_CONST(0.3125));
    m_scale.z = m_scale.x;
    m_scale.y = m_scale.z;
    if (dec_if_above0_short(&m_action_timer) != 0)
        return;
    set_state(STATE_WALK);
}

void daWanwan_c::state_walk_init()
{
    m_speed.y = 0;
    m_vert_accel = -FX32_CONST(2);
    m_action_timer = WANWAN_WAIT_FRAMES;
    set_chomp_anim(this, g_wanwan_wait_animation_file);
}

void daWanwan_c::state_walk_main()
{
    if (try_start_release_cutscene())
        return;
    approach_angle(&m_angle.x, 0, WANWAN_PITCH_DIVISOR, DEG(2.8125), DEG(0.703125));
    dec_if_above0_short(&m_action_timer);
    approach_linear(m_chain_extension, CHAIN_SLACK, FX32_ONE);
    approach_linear(m_angle.y, m_target_ang_y, WANWAN_TURN_STEP);
    approach_linear(m_horz_speed, 0, FX32_CONST(0.25));
    if (m_is_on_ground) {
        int d = dist_to_c_player();
        m_target_ang_y = horz_angle_to_c_player();
        m_prev_angle.y = m_angle.y;
        m_horz_speed = FX32_CONST(10);
        m_speed.y = FX32_CONST(20);
        m_unused_angle = 0;
        if (d < FX32_CONST(1280) && angle_delta(m_target_ang_y, m_angle.y) < DEG(11.25)
            && m_action_timer == 0) {
            set_state(STATE_ATTACK);
        }
    }
    static_cast<dExtFrameCtrl_c&>(m_anm_model).advance();
}

void daWanwan_c::state_attack_init()
{
    FxVec3 tgt;
    daPly_c* player;
    int a;
    int v;

    m_vert_accel = 0;
    play_bank3_sound_at(NCS_SE_SCT_WANWAN_ATTACK, &m_cam_space_pos);
    set_chomp_anim(this, g_wanwan_attack_animation_file);
    player = closest_player();

    {
        int y = player->m_pos.y;
        int z = player->m_pos.z;
        int x = player->m_pos.x;
        tgt.x = x;
        tgt.y = y + FX32_CONST(80);
        tgt.z = z;
    }

    a = (unsigned short)vec3_vert_angle(&m_pos, &tgt);
    m_speed.y = -FX_MUL(FX_SinIdx(a >> 4), FX32_CONST(140));
    v = m_speed.y;
    if (v < FX32_CONST(5))
        v = FX32_CONST(5);
    else if (v > FX32_CONST(45))
        v = FX32_CONST(45);
    m_speed.y = v;
    m_horz_speed = FX_MUL(FX_CosIdx(a >> 4), FX32_CONST(140));
    m_action_timer = WANWAN_ATTACK_HOLD_FRAMES;
}

void daWanwan_c::state_attack_main()
{
    if (try_start_release_cutscene())
        return;
    if (!approach_asymptotic_min_step(
                &m_chain_extension,
                CHAIN_MAX,
                WANWAN_CHAIN_STRETCH_RATE,
                FX32_CONST(16),
                WANWAN_CHAIN_STRETCH_RATE
        )
        && !dec_if_above0_short(&m_action_timer))
        set_state(STATE_WALK);
    static_cast<dExtFrameCtrl_c&>(m_anm_model).advance();
}

void daWanwan_c::state_escape_demo_init()
{
    set_chomp_anim(this, g_wanwan_wait_animation_file);
    m_speed.y = 0;
    m_horz_speed = 0;
    m_vert_accel = -FX32_CONST(2);
    m_release_step = ESCAPE_STEP_FACE_PLAYER;
    m_unused_angle = 0;
    m_action_timer = WANWAN_ESCAPE_STEP_FRAMES;
    m_flags &= ~(MFLAG_CLIP_BEHAVIOR | MFLAG_CLIP_RENDER);
    m_pos.y = m_spawn_pos.y + REST_LIFT;
}

void daWanwan_c::state_escape_demo_main()
{
    daObjWanwanShutter_c* fence;
    FxVec3 partner_pos;
    s16 angle_to_player;
    s16 angle_to_anchor;
    dCamera_c* camera;

    Audio::play_secret_sound(this, &m_secret_sound);
    fence = (daObjWanwanShutter_c*)dActor_c::find_with_id(m_fence_unique_id);
    {
        s32* src = &fence->m_pos.x;
        partner_pos.x = src[0];
        partner_pos.y = src[1];
        partner_pos.z = src[2];
        approach_angle(&m_angle.x, 0, WANWAN_PITCH_DIVISOR, DEG(2.8125), DEG(0.703125));
    }
    camera = g_camera;
    angle_to_player = horz_angle_to_c_player();
    angle_to_anchor = vec3_horz_angle(&m_pos, &m_spawn_pos);
    switch (m_release_step) {
        case ESCAPE_STEP_FACE_PLAYER:
            camera->m_focus_actor = this;
            if (approach_linear(m_angle.y, angle_to_player, WANWAN_AIM_STEP) != 0
                && dec_if_above0_short(&m_action_timer) == 0)
                m_release_step++;
            m_prev_angle.y = m_angle.y;
            break;
        case ESCAPE_STEP_HOP_1:
        case ESCAPE_STEP_HOP_2:
        case ESCAPE_STEP_HOP_3:
        case ESCAPE_STEP_HOP_4:
            camera->m_focus_actor = this;
            approach_linear(m_horz_speed, 0, FX32_CONST(0.25));
            if (m_is_on_ground != 0) {
                m_prev_angle.y = (s16)(angle_to_anchor + DEG(45));
                m_angle.y = m_prev_angle.y;
                m_speed.y = FX32_CONST(50);
                m_horz_speed = FX32_CONST(30);
                m_release_step++;
            }
            break;
        case ESCAPE_STEP_HOP_TO_ANCHOR:
            camera->m_focus_actor = this;
            approach_linear(m_horz_speed, 0, FX32_CONST(0.25));
            if (m_is_on_ground != 0) {
                m_prev_angle.y = angle_to_anchor;
                m_angle.y = m_prev_angle.y;
                m_speed.y = FX32_CONST(50);
                m_horz_speed = FX32_CONST(30);
                m_release_step++;
                if (fence->m_disabled != 0)
                    m_release_step = ESCAPE_STEP_LAND;
            }
            break;
        case ESCAPE_STEP_LUNGE_AT_FENCE: {
            camera->m_focus_actor = this;
            approach_linear(m_release_speed, FX32_ONE, FX32_CONST(0.25));
            if (m_is_on_ground != 0) {
                set_chomp_anim(this, g_wanwan_attack_animation_file);
                m_angle.y = vec3_horz_angle(&m_pos, &partner_pos);
                m_prev_angle.y = m_angle.y;
                m_speed.y = FX32_CONST(20);
                m_release_speed = CHAIN_MAX;
            }
            {
                FxVec3 target = partner_pos;
                target.x += FX_MUL(FX_SinIdx((u16)fence->m_angle.y >> 4), FX32_CONST(150));
                target.z += FX_MUL(FX_CosIdx((u16)fence->m_angle.y >> 4), FX32_CONST(150));
                if (vec3_approach_horz(&m_pos, &target, m_release_speed) != 0) {
                    m_release_step++;
                    m_prev_angle.y = (s16)(vec3_horz_angle(&m_pos, &partner_pos) + DEG(180));
                    m_horz_speed = FX32_CONST(40);
                    m_speed.y = FX32_CONST(10);
                    fence->smash_apart();
                }
            }
            break;
        }
        case ESCAPE_STEP_LAND:
            if (m_is_on_ground != 0) {
                set_chomp_anim(this, g_wanwan_wait_animation_file);
                m_prev_angle.y = vec3_horz_angle(&m_pos, &partner_pos);
                m_action_timer = WANWAN_ESCAPE_STEP_FRAMES;
                m_angle.y = m_prev_angle.y;
                if (fence->m_disabled != 0) {
                    m_horz_speed = FX32_CONST(40);
                    m_speed.y = FX32_CONST(90);
                } else {
                    m_horz_speed = FX32_CONST(30);
                    m_speed.y = CHAIN_SLACK;
                }
                camera->set_flag_3();
                m_release_step++;
            }
            break;
        case ESCAPE_STEP_WAIT_EVENT_END:
            if (dec_if_above0_short(&m_action_timer) == 0) {
                camera->m_flags &= ~CAMERA_FLAG_SCRIPT_HOLD;
                if (closest_player()->end_watch_event(PLAYER_NOCTRL_FACE_CAMERA) != 0) {
                    m_release_step++;
                    m_action_timer = WANWAN_ESCAPE_STEP_FRAMES;
                }
            } else {
                camera->set_look_at(m_pos);
            }
            break;
        case ESCAPE_STEP_WAIT_DESPAWN:
            if (dec_if_above0_short(&m_action_timer) == 0)
                mark_for_destruction();
            break;
    }
    static_cast<dExtFrameCtrl_c&>(m_anm_model).advance();
}

void daWanwan_c::state_bomb_damage_init()
{
    play_bank3_sound_at(NCS_SE_SCT_WANWAN_ATTACK, &m_cam_space_pos);
    m_speed.y = FX32_CONST(300);
    m_vert_accel = 0;
}

void daWanwan_c::state_bomb_damage_main()
{
    approach_linear(m_scale.x, FX32_ONE, FX32_CONST(0.3125));
    m_scale.z = m_scale.x;
    m_scale.y = m_scale.z;
    approach_angle(&m_angle.x, -DEG(90), WANWAN_PITCH_DIVISOR, DEG(22.5), DEG(5.625));
    if (approach_asymptotic_min_step(
                &m_chain_extension,
                CHAIN_MAX,
                WANWAN_CHAIN_STRETCH_RATE,
                FX32_CONST(16),
                WANWAN_CHAIN_STRETCH_RATE
        )
        == 0) {
        if (dec_if_above0_short(&m_action_timer) == 0)
            set_state(STATE_WALK);
    }
}

void daWanwan_c::state_giant_damage_init()
{
    m_angle.y = m_prev_angle.y;
    m_action_timer = WANWAN_DAMAGE_FRAMES;
    m_horz_speed = CHAIN_MAX;
    m_speed.y = REST_LIFT;
    m_vert_accel = -FX32_CONST(10);
}

void daWanwan_c::state_giant_damage_main()
{
    if (dec_if_above0_short(&m_action_timer) == 0)
        set_state(STATE_WALK);
    if (m_is_on_ground != 0)
        m_speed.y = m_horz_speed;
    approach_linear(m_horz_speed, 0, FX32_CONST(2));
}

enum DaWanwanCAssetId {
    ASSET_CHAIN_BMD = 0x9c01,
    ASSET_WANWAN_BMD = 0x9c02,
    ASSET_WANWAN_ATTACK_BCA = 0x9c03,
    ASSET_WANWAN_WAIT_BCA = 0x9c04
};

ModelFileRef g_wanwan_model_file(ASSET_WANWAN_BMD);
ModelFileRef g_wanwan_chain_model_file(ASSET_CHAIN_BMD);
AnimationFileRef g_wanwan_wait_animation_file(ASSET_WANWAN_WAIT_BCA);
AnimationFileRef g_wanwan_attack_animation_file(ASSET_WANWAN_ATTACK_BCA);

extern "C" WanwanStateRow s_wanwan_states[6] = {
    { s_state_wait_init_pmf, s_state_wait_main_pmf, s_wait_state_name },
    { s_state_walk_init_pmf, s_state_walk_main_pmf, s_walk_state_name },
    { s_state_attack_init_pmf, s_state_attack_main_pmf, s_attack_state_name },
    { s_state_escape_demo_init_pmf, s_state_escape_demo_main_pmf, s_escape_demo_state_name },
    { s_state_bomb_damage_init_pmf, s_state_bomb_damage_main_pmf, s_bomb_damage_state_name },
    { s_state_giant_damage_init_pmf, s_state_giant_damage_main_pmf, s_giant_damage_state_name },
};

char s_walk_state_name[8] = "WALK";
char s_wait_state_name[8] = "WAIT";
char s_attack_state_name[8] = "ATTACK";
char s_escape_demo_state_name[12] = "ESCAPE_DEMO";
char s_bomb_damage_state_name[12] = "BOMB_DAMAGE";
char s_giant_damage_state_name[16] = "GIANT_DAMAGE";
int s_wanwan_contact_offset[3] = { 0, 0xfff38000, 0 };
