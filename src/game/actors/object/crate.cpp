enum DaObjBlockSCAssetId {
    ASSET_BROKEN_BLOCK_S_BMD = 0x0458,
    ASSET_BROKEN_BLOCK_S_KCL = 0x0459
};

#include "game/actor/actor_decls.h"
#include "msl/msl_core.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "game/game_decls.h"
#include "game/actors/object/crate.h"
#include "engine/model/model_animated.h"
#include "game/actor/game_actor.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/file/resource_spec.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/collision/surface_attributes.h"
#include "engine/collision/hitbox.h"
#include "audio/sound_player.h"
#include "engine/math/approach.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"

#define OBJ_BLOCK_S_HANDLE_HITS_BREAK_TIMER_FRAMES 60
#define OBJ_BLOCK_S_HANDLE_WALL_HIT_WALL_COOLDOWN_FRAMES 3

#define OBJ_BLOCK_S_CLSN_SCALE 0x199
#define OBJ_BLOCK_S_SLIDE_DECEL 0x555
#define OBJ_BLOCK_S_NUM_BOUNCES 3
#define OBJ_BLOCK_S_NUM_COINS 3
#define OBJ_BLOCK_S_THROW_TABLE_LAST 4
#define OBJ_BLOCK_S_BREAK_PTCL 0xe
#define OBJ_BLOCK_S_LEVEL_ANGLE 0x10
#define OBJ_BLOCK_S_ROLL_TURN_DIV 4
#define OBJ_BLOCK_S_CARRY_FRAME 0xe
#define OBJ_BLOCK_S_CARRY_WARIO_ROWS 2
#define OBJ_BLOCK_S_CARRY_INDEX_MASK 0xff
#define OBJ_BLOCK_S_CARRY_MIN_STEP 4

enum {
    ACTOR_BLOCK_L = 15,
    ACTOR_DOSUN = 161,
    ACTOR_DONKAKU = 162,
    ACTOR_DONGURU = 163,
    ACTOR_BATAN = 164,
    ACTOR_PLAYER = 191,
    ACTOR_BLOCK_S = 194,
    ACTOR_ONIMASU = 309
};

enum {
    ACTOR_FLAG_OFF_SCREEN = 0x8,
    ACTOR_FLAG_YOSHI_MOUTH_A = 0x20000,
    ACTOR_FLAG_YOSHI_MOUTH_B = 0x40000
};

enum {
    CC_HIT_MEGA_CHAR = 0x10,
    CC_HIT_KICKS = 0x380,
    CC_HIT_GRAB = 0x1000,
    CC_HIT_EXPLOSION = 0x4000,
    CC_HIT_FIRE = 0x40000
};

extern u32 g_next_actor_update_mask;
extern CLPSBlock g_block_s_clps;
extern ResourceSpec s_block_s_resources;
namespace ParticleFx {
void running_sliding_dust_at(s32, s32, s32);
}
int clps_is_water(int* p);
#include "engine/collision/terrain_event.h"
#include "audio/sound_ids.h"

#define OBJ_BLOCK_S_VULN_FLAGS (DCC_MEGA_CHARACTER | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_GRAB | DCC_EXPLOSION | DCC_YOSHI_TONGUE | DCC_FIRE)

#define OBJ_BLOCK_S_SHADOW_ALPHA 15

int slope_get_slide_loss_factor(int segment);

extern "C" int approach_asymptotic_min_step(int* dst, int a, int b, int c, int d);

typedef void (daObjBlockS_c::*block_s_state_fn)();
struct BlockSStateEntry {
    block_s_state_fn enter;
    block_s_state_fn update;
};
extern BlockSStateEntry s_block_s_states[];

extern ModelFileRef g_broken_block_s_model_file;
extern CollisionFileRef g_broken_block_s_collision_file;

struct BlockSW4 {
    u32 w[4];
};
BlockSW4 s_block_s_throw_horz_speeds = { { 0x28000, 0x28000, 0x50000, 0x1e000 } };
BlockSW4 s_block_s_throw_vert_speeds = { { 0x14000, 0x14000, 0x14000, 0xf000 } };

#pragma defer_codegen off

daObjBlockS_c::~daObjBlockS_c()
{ }

void daObjBlockS_c::update_broken()
{
    reset_to_home();
    unsigned b = ((m_flags & ACTOR_FLAG_OFF_SCREEN) != 0);
    if (b != 0 && dist_to_c_player() > FX32_CONST(2000)) {
        set_state(STATE_IDLE);
        return;
    }
    m_body_clsn.clear();
    m_interact_clsn.clear();
    update_model_matrix();
    update_mesh_collider();
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
}

void daObjBlockS_c::enter_broken()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    reset_to_home();
    update_model_matrix();
    update_mesh_collider();
    m_flags &= ~(ACTOR_FLAG_YOSHI_MOUTH_A | ACTOR_FLAG_YOSHI_MOUTH_B | ACTOR_FLAG_SPAT_OUT);
}

void daObjBlockS_c::update_in_mouth()
{
    unsigned int flags = m_flags;
    int t1;
    t1 = flags & ACTOR_FLAG_SPAT_OUT;
    t1 = t1 != 0;

    if (t1 != 0) {
        set_state(STATE_SPIT_OUT);
    } else {
        int mouth_a;
        mouth_a = flags & ACTOR_FLAG_YOSHI_MOUTH_A;
        mouth_a = mouth_a != 0;
        if (mouth_a == 0) {
            int mouth_b;
            mouth_b = flags & ACTOR_FLAG_YOSHI_MOUTH_B;
            mouth_b = mouth_b != 0;
            if (mouth_b == 0) {
                set_state(STATE_BOUNCING);
            }
        }
    }

    {
        unsigned int actor_flags = m_flags;
        int t4;
        t4 = actor_flags & ACTOR_FLAG_YOSHI_MOUTH_A;
        t4 = t4 != 0;
        if (t4 == 0) {
            if (m_eating_player != 0) {
                m_pos = m_eating_player->m_pos;
            }
        }
    }

    m_body_clsn.clear();
    update_model_matrix();
    if (!m_mesh_collider.is_enabled())
        return;
    m_mesh_collider.disable();
}

void daObjBlockS_c::enter_in_mouth()
{
    m_clsn_y_offset_target = 0;
    m_clsn_y_offset = 0;
    m_horz_speed = 0;
    m_body_clsn.flags &= ~DCC_EGG;
}

void daObjBlockS_c::update_bouncing()
{
    update_pos(&m_body_clsn);
    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
    approach_linear(m_horz_speed, 0, OBJ_BLOCK_S_SLIDE_DECEL);
    if (m_with_mesh_clsn.is_on_ground() != 0) {
        Audio::play_bank3(NCS_SE_SCT_BOX_BOUND, m_cam_space_pos);
        dec_if_above0_byte(&m_bounce_count);
        m_speed.y = m_bounce_count * FX32_CONST(10);
        m_horz_speed = m_bounce_count * FX32_CONST(5);
    }
    if (m_horz_speed == 0 && m_bounce_count == 0) {
        set_state(STATE_IDLE);
    }
    update_floor_contact();
    handle_hits();
    handle_wall_hit();
    if (is_on_water_floor() != 0) {
        kill();
    }
    m_body_clsn.clear();
    m_body_clsn.refresh_frame();
    update_model_matrix();
    if (m_with_mesh_clsn.is_on_ground() == 0) {
        update_drop_shadow();
    }
    if (is_clsn_in_range_on_screen(0, 0) != 0) {
        update_mesh_collider();
    }
}

void daObjBlockS_c::enter_bouncing()
{
    m_clsn_y_offset_target = 0;
    m_clsn_y_offset = 0;
    m_flags &= ~ACTOR_FLAG_SPAT_OUT;
    m_bounce_count = OBJ_BLOCK_S_NUM_BOUNCES;
    m_speed.y = m_bounce_count * FX32_CONST(10);
    m_horz_speed = m_bounce_count * FX32_CONST(5);
    m_eating_player = 0;
    m_holding_player = 0;
    m_body_clsn.flags &= ~DCC_EGG;
}

void daObjBlockS_c::update_spit_out()
{
    update_pos(&m_body_clsn);
    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
    if (update_floor_contact()) {
        set_state(STATE_IDLE);
        return;
    }
    approach_linear(m_horz_speed, 0, OBJ_BLOCK_S_SLIDE_DECEL);
    handle_hits();
    handle_wall_hit();
    if (is_on_water_floor()) {
        kill();
    }
    m_body_clsn.clear();
    m_body_clsn.refresh_frame();
    update_model_matrix();
    if (!m_with_mesh_clsn.is_on_ground()) {
        update_drop_shadow();
    }
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
}

void daObjBlockS_c::enter_spit_out()
{
    daPly_c* obj;
    short angle;
    int xw, zw;

    m_clsn_y_offset_target = 0;
    m_clsn_y_offset = 0;

    obj = m_eating_player;
    angle = obj->m_angle.y;
    m_angle.y = angle;
    m_prev_angle.y = m_angle.y;

    m_pos = m_eating_player->m_pos;

    xw = FX_SinIdx((unsigned short)m_angle.y >> 4);
    m_pos.x += FX_MUL(xw, FX32_CONST(80));

    m_pos.y += FX32_CONST(80);

    zw = FX_CosIdx((unsigned short)m_angle.y >> 4);
    m_pos.z += FX_MUL(zw, FX32_CONST(80));

    m_flags &= ~ACTOR_FLAG_SPAT_OUT;

    m_horz_speed = FX32_CONST(30);
    m_speed.y = FX32_CONST(15);
    m_prev_holder = m_eating_player;
    m_eating_player = 0;
    m_body_clsn.flags |= DCC_EGG;
}

void daObjBlockS_c::update_thrown()
{
    update_pos(&m_body_clsn);
    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
    if (update_floor_contact()) {
        set_state(STATE_IDLE);
        return;
    }
    approach_linear(m_horz_speed, 0, OBJ_BLOCK_S_SLIDE_DECEL);
    handle_hits();
    handle_wall_hit();
    if (is_on_water_floor()) {
        kill();
    }
    m_body_clsn.clear();
    m_body_clsn.refresh_frame();
    update_model_matrix();
    if (!m_with_mesh_clsn.is_on_ground()) {
        update_drop_shadow();
    }
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
}

void daObjBlockS_c::enter_thrown()
{
    BlockSW4 arr1;
    BlockSW4 arr2;
    daPly_c* p;
    u32 idx;

    m_clsn_y_offset_target = 0;
    m_clsn_y_offset = 0;

    arr1 = s_block_s_throw_horz_speeds;
    arr2 = s_block_s_throw_vert_speeds;

    p = m_holding_player;
    idx = 0;
    if (p != 0) {
        idx = p->create_param;
        if (idx > OBJ_BLOCK_S_THROW_TABLE_LAST)
            idx = OBJ_BLOCK_S_THROW_TABLE_LAST;
    }

    m_horz_speed = arr1.w[idx];
    m_speed.y = arr2.w[idx];

    m_prev_holder = m_holding_player;
    m_holding_player = 0;

    m_body_clsn.flags |= DCC_EGG;
}

void daObjBlockS_c::update_carried()
{
    int flags;
    bool t;

    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
    if (m_with_mesh_clsn.is_on_ground() != 0) {
        if (clps_is_water((int*)&m_with_mesh_clsn.get_floor_result()->surface) != 0) {
            daPly_c* p = m_holding_player;
            if (p != 0) {
                p->drop_actor();
                kill();
                return;
            }
        }
    }

    flags = m_flags;
    t = flags & ACTOR_FLAG_THROWN;
    if (t != false) {
        set_state(STATE_THROWN);
    } else {
        t = flags & ACTOR_FLAG_DROPPED;
        if (t != false) {
            set_state(STATE_BOUNCING);
        } else {
            t = flags & ACTOR_FLAG_HELD;
            if (t == false) {
                set_state(STATE_IDLE);
            }
        }
    }

    m_body_clsn.clear();
    update_model_matrix();
    update_drop_shadow();
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
}

void daObjBlockS_c::enter_carried()
{
    m_horz_speed = 0;
    m_body_clsn.flags &= ~DCC_EGG;
    m_clsn_y_offset_target = 0;
    m_clsn_y_offset = 0;
}

void daObjBlockS_c::update_idle()
{
    int flag = (m_flags & ACTOR_FLAG_OFF_SCREEN) != 0;
    if (flag) {
        if (m_horz_speed == 0) {
            if (m_speed.y == 0) {
                return;
            }
        }
    }
    update_pos(&m_body_clsn);
    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
    update_floor_contact();
    handle_hits();
    handle_wall_hit();
    if (is_on_water_floor() || is_touching_crusher()) {
        kill();
    }
    m_body_clsn.clear();
    m_body_clsn.refresh_frame();
    m_interact_clsn.clear();
    m_interact_clsn.refresh_frame();
    update_model_matrix();
    if (!m_with_mesh_clsn.is_on_ground()) {
        update_drop_shadow();
    }
    if (!is_clsn_in_range_on_screen(FX32_CONST(1536), 0)) {
        return;
    }
    update_mesh_collider();
}

void daObjBlockS_c::enter_idle()
{
    m_holding_player = 0;
    m_eating_player = 0;
}

void daObjBlockS_c::set_state(int state)
{
    m_state = state;
    int j = m_state;
    (this->*s_block_s_states[j].enter)();
}

void daObjBlockS_c::call_state_update()
{
    int j = m_state;
    (this->*s_block_s_states[j].update)();
}

int daObjBlockS_c::is_on_water_floor()
{
    if (m_with_mesh_clsn.is_on_ground()) {
        if (clps_is_water((int*)&m_with_mesh_clsn.get_floor_result()->surface))
            return 1;
    }
    return 0;
}

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

int daObjBlockS_c::is_touching_crusher()
{
    dBgPi* r;
    dActor_c* a;
    if (!d_bg_ch_actr_is_on_ceiling(&m_with_mesh_clsn))
        return 0;
    r = m_with_mesh_clsn.get_sphere_result();
    if (r->get_clsn_id() == -1)
        return 0;
    a = dActor_c::find_with_id(r->get_clsn_id());
    if (!a)
        return 0;
    if (!(is_actor_id(a, ACTOR_ONIMASU) || is_actor_id(a, ACTOR_DONKAKU) || is_actor_id(a, ACTOR_DONGURU)
          || is_actor_id(a, ACTOR_DOSUN) || is_actor_id(a, ACTOR_BATAN)))
        return 0;
    return 1;
}

void daObjBlockS_c::reset_to_home()
{
    struct FxVec3 zero, body_offset, interact_offset;

    m_clsn_y_offset_target = 0;
    m_clsn_y_offset = 0;
    m_particle_handle1 = 0;
    m_particle_handle2 = 0;
    m_break_timer = 0;
    m_pos.x = m_home_pos.x;
    m_pos.y = m_home_pos.y;
    m_pos.z = m_home_pos.z;
    m_angle.x = m_home_angle_x;
    m_angle.y = m_home_angle_y;
    m_angle.z = m_home_angle_z;
    m_horz_speed = 0;
    m_speed.x = 0;
    m_speed.y = 0;
    m_speed.z = 0;

    ((struct FxVec3*)(((long long)(int)&zero)))->x = 0;
    ((struct FxVec3*)(((long long)(int)&zero)))->y = 0;
    ((struct FxVec3*)(((long long)(int)&zero)))->z = 0;

    body_offset.x = zero.x;
    body_offset.y = zero.y;
    body_offset.z = zero.z;
    m_body_clsn.init(
            this,
            body_offset,
            FX32_CONST(60),
            FX32_CONST(110),
            DCC_CHAR_MOVEMENT | DCC_ENEMY,
            OBJ_BLOCK_S_VULN_FLAGS
    );

    interact_offset.x = zero.x;
    interact_offset.y = zero.y;
    interact_offset.z = zero.z;
    m_interact_clsn.init(
            this,
            interact_offset,
            FX32_CONST(60),
            FX32_CONST(30),
            DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT,
            0
    );
}

void daObjBlockS_c::spawn_break_coins()
{
    FxVec3 v;
    if (m_coins_paid == 1)
        return;
    v.x = m_pos.x;
    v.y = m_pos.y;
    v.z = m_pos.z;
    spawn_coins(v, OBJ_BLOCK_S_NUM_COINS, FX32_CONST(15), 0);
    m_coins_paid = 1;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

static inline int is_being_eaten(dActor_c* actor)
{
    return (actor->m_flags & ACTOR_FLAG_YOSHI_MOUTH_A) != 0;
}

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & ACTOR_FLAG_YOSHI_MOUTH_B) != 0;
}

void daObjBlockS_c::handle_hits()
{
    daPly_c* a;
    u32 fl;
    int b;

    if (m_break_timer != 0)
        return;

    if (is_being_eaten(this)) {
        set_state(STATE_IN_MOUTH);
    } else if (is_in_yoshi_mouth(this)) {
        set_state(STATE_IN_MOUTH);
    }

    if (m_body_clsn.other_owner == 0)
        return;

    if ((m_body_clsn.hit_flags & CC_HIT_FIRE) != 0) {
        u32* pp = &m_body_clsn.flags;
        m_break_timer = OBJ_BLOCK_S_HANDLE_HITS_BREAK_TIMER_FRAMES;
        *pp = *pp & ~DCC_YOSHI_TONGUE;
    }
    if ((m_body_clsn.hit_flags & CC_HIT_EXPLOSION) != 0) {
        kill();
    }

    a = static_cast<daPly_c*>(dActor_c::find_with_id(m_body_clsn.other_owner));
    if (a == 0)
        return;
    {
        if (!is_player_actor(a))
            return;
    }

    fl = m_body_clsn.hit_flags;
    if ((fl & CC_HIT_KICKS) != 0) {
        kill();
        return;
    }
    if ((fl & CC_HIT_MEGA_CHAR) != 0) {
        kill();
        return;
    }
    if ((fl & CC_HIT_GRAB) != 0) {
        if (a->try_grab(*this) == 0)
            return;
        m_holding_player = a;
        set_state(STATE_CARRIED);
        return;
    }

    if (m_state != daObjBlockS_c::STATE_THROWN)
        return;
    b = 1;
    if (m_prev_holder == a)
        b = 0;
    if (b == 0)
        return;

    {
        struct FxVec3 v;
        v.x = m_pos.x;
        v.y = m_pos.y;
        v.z = m_pos.z;
        a->hurt(v, 1, FX32_CONST(12), 1, 0, 1);
    }
}

void daObjBlockS_c::kill()
{
    FxVec3 vector;
    FxVec3 vec2;
    int x, y, z;
    spawn_break_coins();
    x = m_pos.x;
    y = m_pos.y + FX32_CONST(40);
    z = m_pos.z;
    vector.x = x;
    vector.y = y;
    vector.z = z;
    ParticleFx::EffectSystem::new_simple(OBJ_BLOCK_S_BREAK_PTCL, vector.x, vector.y, vector.z);
    vec2.x = vector.x;
    vec2.y = vector.y;
    vec2.z = vector.z;
    disappear_poof_dust_at(vec2);
    Audio::play_bank3(NCS_SE_SCT_BLOCK_BURST, m_cam_space_pos);
    set_state(STATE_BROKEN);
}

void daObjBlockS_c::handle_wall_hit()
{
    if (dec_if_above0_byte(&m_wall_cooldown) != 0)
        return;
    if (m_with_mesh_clsn.is_on_wall() != 0) {
        dBgPi* wr = m_with_mesh_clsn.get_wall_result();
        if (wr->get_clsn_id() != -1) {
            dActor_c* a = dActor_c::find_with_id(wr->get_clsn_id());
            if (a != 0) {
                if (!is_actor_id(a, ACTOR_BLOCK_L)) {
                    kill();
                    return;
                }
            }
        }
    }
    if (((TerrainContactEvent*)&m_with_mesh_clsn)->notify_wall_attacked1(this) != 0) {
        m_wall_cooldown = OBJ_BLOCK_S_HANDLE_WALL_HIT_WALL_COOLDOWN_FRAMES;
        return;
    }
    if (m_with_mesh_clsn.is_on_wall() == 0)
        return;
    if (m_horz_speed > FX32_CONST(20)) {
        kill();
        return;
    }
    FxVec3 v;
    m_with_mesh_clsn.get_wall_result()->surface.copy_normal_to(v);
    m_prev_angle.y = reflect_angle(v.x, v.z, m_prev_angle.y);
}

int daObjBlockS_c::update_floor_contact()
{
    dBgPi* fr;
    int n;
    int ang;
    int new_ang;
    int hl;
    int unused_index, unused_angle;
    FxVec3 move_vel;
    FxVec3 slope_vel;
    FxVec3 sum;

    if (m_with_mesh_clsn.is_on_ground() == 0)
        return 0;

    fr = m_with_mesh_clsn.get_floor_result();
    switch (fr->surface.clps.get_surface_type()) {
        case SURFACE_TYPE_QUICKSAND_SHALLOW:
            m_clsn_y_offset_target = FX32_CONST(30);
            break;
        case SURFACE_TYPE_QUICKSAND_MEDIUM:
            m_clsn_y_offset_target = FX32_CONST(45);
            break;
        case SURFACE_TYPE_QUICKSAND_DEEP:
            m_clsn_y_offset_target = FX32_CONST(60);
            break;
        case SURFACE_TYPE_QUICKSAND_SINK:
            m_clsn_y_offset_target = FX32_CONST(100);
            if (m_clsn_y_offset_target == m_clsn_y_offset) {
                set_state(STATE_BROKEN);
                return 0;
            }
            break;
    }

    approach_linear(m_clsn_y_offset, m_clsn_y_offset_target, FX32_CONST(0.5));

    if ((m_floor_normal.y | m_horz_speed) == 0) {
        m_body_clsn.flags &= ~DCC_EGG;
        return 0;
    }

    if (m_speed.y < -FX32_CONST(11)) {
        kill();
    }

    fr->surface.copy_normal_to(m_floor_normal);
    n = fr->surface.clps.get_floor_class();
    ang = CoreLib::atan2(m_floor_normal.x, m_floor_normal.z);
    hl = slope_get_slide_accel(n);
    slope_get_slide_loss_factor(n);

    {
        int s_prev = (u16)m_prev_angle.y >> 4;
        s32 speed = m_horz_speed;
        move_vel.x = FX_MUL(speed, FX_SinIdx(s_prev));
        move_vel.y = 0;
        move_vel.z = FX_MUL(speed, FX_CosIdx(s_prev));
        slope_vel.x = FX_MUL(hl, FX_SinIdx((u16)ang >> 4));
        slope_vel.y = 0;
        slope_vel.z = FX_MUL(hl, FX_CosIdx((u16)ang >> 4));
    }
    vec3_mul_scalar_in_place(&slope_vel, vec3_horz_len(&m_floor_normal));
    vec3_add(&sum, &move_vel, &slope_vel);
    new_ang = CoreLib::atan2(sum.x, sum.z);
    m_horz_speed = vec3_horz_len(&sum);
    if (m_horz_speed > FX32_CONST(100))
        m_horz_speed = FX32_CONST(100);
    m_prev_angle.y = new_ang;
    angle_delta(m_prev_angle.y, m_angle.y);

    {
        s32 push_x = FX_MUL(m_floor_normal.x, m_speed.x);
        s32 push_z = FX_MUL(m_floor_normal.z, m_speed.z);
        m_speed.y = -(FX_Div(push_x + push_z, m_floor_normal.y) + FX32_CONST(8));
    }

    if (slope_is_steep(n, m_floor_normal.y) != 0 && m_horz_speed > FX32_CONST(5)) {
        int q0 = m_angle.x;
        int q1;
        int sd;
        if (q0 < 0)
            q0 = ((-q0) << 16) >> 16;
        if (q0 < OBJ_BLOCK_S_LEVEL_ANGLE) {
            q1 = m_angle.z;
            if (q1 < 0)
                q1 = ((-q1) << 16) >> 16;
            if (q1 < OBJ_BLOCK_S_LEVEL_ANGLE) {
                sd = FX_Div(FX_MUL(m_horz_speed, 8), 0xa);
                if (sd < 0)
                    sd = -sd;
                if (m_speed.y > FX32_CONST(10))
                    Audio::play_bank3(NCS_SE_SCT_BOX_BOUND, m_cam_space_pos);
                if (m_speed.y > sd)
                    m_speed.y = sd;
            }
        }
    }

    if (approach_linear(m_horz_speed, 0, FX32_CONST(0.5)) == 0 && m_clsn_y_offset_target != 0xa0
        && m_horz_speed > FX32_CONST(10)) {
        ParticleFx::running_sliding_dust_at(m_pos.x, m_pos.y, m_pos.z);
        m_slide_sound_handle = Audio::play_long(
                m_slide_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_BOXSLIDE_S, m_cam_space_pos, 0
        );
    }

    {
        s16 target_pitch = get_pitch_along_heading(&m_floor_normal, m_angle.y);
        s16 target_roll = get_pitch_along_heading(&m_floor_normal, (s16)(m_angle.y - DEG(90)));
        update_angle(m_angle.x, target_pitch, OBJ_BLOCK_S_ROLL_TURN_DIV, DEG(22.5));
        update_angle(m_angle.z, target_roll, OBJ_BLOCK_S_ROLL_TURN_DIV, DEG(22.5));
    }
    return 1;
}

void daObjBlockS_c::update_drop_shadow()
{
    struct FxVec3 v;
    int height_above_ground;
    int shadow_radius;

    v.x = m_pos.x;
    v.y = m_pos.y;
    v.z = m_pos.z;
    v.y -= FX32_CONST(10);
    dBgCh_Gnd rg;
    rg.set_obj_and_pos(v, 0);
    m_ground_y = v.y;
    if (rg.detect_clsn()) {
        m_ground_y = rg.clsn_y;
    }
    height_above_ground = m_pos.y - m_ground_y;
    if (height_above_ground <= FX32_CONST(1))
        height_above_ground = FX32_CONST(1);
    shadow_radius = FX32_CONST(100) - FX_MUL(height_above_ground, FX32_CONST(0.09375));
    if (shadow_radius < FX32_CONST(10))
        shadow_radius = FX32_CONST(10);
    matrix4_x3_from_rotation_y(&m_shadow_mtx, m_angle.y);
    m_shadow_mtx.t.x = m_pos.x >> 3;
    m_shadow_mtx.t.y = (m_pos.y - FX32_CONST(20)) >> 3;
    m_shadow_mtx.t.z = m_pos.z >> 3;
    drop_shadow_scale_xyz(
            m_shadow_model,
            m_shadow_mtx,
            shadow_radius,
            height_above_ground + FX32_CONST(40),
            shadow_radius,
            OBJ_BLOCK_S_SHADOW_ALPHA
    );
}

void daObjBlockS_c::update_mesh_collider()
{
    FxVec3 pos = m_pos;
    pos.y -= m_clsn_y_offset;
    m_clsn_mat = m_model.mat4x3;
    m_clsn_mat.t.x = pos.x;
    m_clsn_mat.t.y = pos.y;
    m_clsn_mat.t.z = pos.z;
    m_mesh_collider.transform(m_clsn_mat, m_angle.y);
}

void daObjBlockS_c::update_model_matrix()
{
    daPly_c* obj = m_holding_player;
    int b;

    if (obj != 0) {
        b = ((m_flags & ACTOR_FLAG_CARRIED) != 0);
        if (b != 0 && obj->m_carry_matrix != 0) {
            dExtAnmModel_c* body = (dExtAnmModel_c*)obj->get_body_model();
            int carry_row = 0;
            if (m_holding_player->is_front_sliding() != 0)
                carry_row = 1;
            if (m_holding_player->lost_grabbed_object() != 0) {
                if ((unsigned int)(body->curr_frame << 4) >> 0x10 < OBJ_BLOCK_S_CARRY_FRAME)
                    carry_row = 1;
            }
            if (m_holding_player->create_param == PLAYER_CHAR_WARIO) {
                carry_row = (carry_row + OBJ_BLOCK_S_CARRY_WARIO_ROWS) & OBJ_BLOCK_S_CARRY_INDEX_MASK;
            }
            approach_asymptotic_min_step(
                    &m_carry_offset.x,
                    s_wbm_carry_offsets[carry_row].x,
                    FX32_CONST(0.5),
                    FX32_CONST(1000),
                    OBJ_BLOCK_S_CARRY_MIN_STEP
            );
            approach_asymptotic_min_step(
                    &m_carry_offset.y,
                    s_wbm_carry_offsets[carry_row].y,
                    FX32_CONST(0.5),
                    FX32_CONST(1000),
                    OBJ_BLOCK_S_CARRY_MIN_STEP
            );
            approach_asymptotic_min_step(
                    &m_carry_offset.z,
                    s_wbm_carry_offsets[carry_row].z,
                    FX32_CONST(0.5),
                    FX32_CONST(1000),
                    OBJ_BLOCK_S_CARRY_MIN_STEP
            );
            {
                Mat4x3* carry = update_carry(*m_holding_player, m_carry_offset);
                m_model.mat4x3 = *carry;
            }
            m_flags |= ACTOR_UPDATE_MASK_STAR_CUTSCENE;
            return;
        }
    }
    {
        FxVec3 pos = m_pos;
        pos.y -= m_clsn_y_offset;
        matrix4_x3_from_rotation_zxy_ext(&m_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
        m_model.mat4x3.t.x = pos.x >> 3;
        m_model.mat4x3.t.y = pos.y >> 3;
        m_model.mat4x3.t.z = pos.z >> 3;
        m_carry_offset.x = 0;
        m_carry_offset.y = 0;
        m_carry_offset.z = 0;
        if (m_with_mesh_clsn.is_on_ground() != 0) {
            m_flags &= ~ACTOR_UPDATE_MASK_STAR_CUTSCENE;
        }
    }
}

int daObjBlockS_c::cleanup_resources()
{
    ResourceSpec* res;
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    res = 0;
    if (actor_id_value == ACTOR_BLOCK_S)
        res = &s_block_s_resources;
    if (res) {
        res->model->release();
        res->collision->release();
    }
    return 1;
}

int daObjBlockS_c::render()
{
    if (m_state == STATE_BROKEN)
        return 1;
    {
        if (is_in_yoshi_mouth(this))
            return 1;
    }
    m_model.render(0);
    return 1;
}

int daObjBlockS_c::behavior()
{
    struct FxVec3 v;
    struct FxVec3 vector;
    struct FxVec3 t;
    struct FxVec3 vec2;
    int b1, b2;
    int x, y, z;

    b1 = ((m_flags & ACTOR_UPDATE_MASK_STAR_CUTSCENE) != 0);
    if (b1 != 0 && (g_next_actor_update_mask & ACTOR_UPDATE_MASK_STAR_CUTSCENE) && m_holding_player) {
        m_holding_player->drop_actor();
    }

    b2 = ((m_flags & ACTOR_FLAG_OFF_SCREEN) != 0);
    if (b2 != 0 && vec3_horz_dist(&m_pos, &m_home_pos) && dist_to_c_player() > FX32_CONST(2000)) {
        set_state(STATE_BROKEN);
        return 1;
    }

    if (m_break_timer != 0) {
        x = m_pos.x;
        z = m_pos.z;
        y = m_pos.y + FX32_CONST(80);
        v.x = x;
        v.y = y;
        v.z = z;
        if (dec_if_above0_byte(&m_break_timer)) {
            m_particle_handle1 = ParticleFx::EffectSystem::New(m_particle_handle1, PTCL_DEATH_A, v.x, v.y, v.z, 0, 0);
            m_particle_handle2 = ParticleFx::EffectSystem::new_clean_particle(
                    m_particle_handle2, PTCL_DEATH_B, v.x, v.y, v.z, 0
            );
        } else {
            spawn_break_coins();
            x = m_pos.x;
            z = m_pos.z;
            y = m_pos.y + FX32_CONST(40);
            vector.x = x;
            vector.y = y;
            vector.z = z;
            vec2.x = vector.x;
            vec2.y = vector.y;
            vec2.z = vector.z;
            disappear_poof_dust_at(vec2);
            set_state(STATE_BROKEN);
            return 1;
        }
    }

    t.x = m_pos.x;
    t.y = m_pos.y;
    t.z = m_pos.z;
    t.y = t.y - m_clsn_y_offset;
    m_body_clsn.pos.x = t.x;
    m_body_clsn.pos.y = t.y;
    m_body_clsn.pos.z = t.z;
    m_interact_clsn.pos.x = t.x;
    m_interact_clsn.pos.y = t.y;
    m_interact_clsn.pos.z = t.z;
    call_state_update();
    return 1;
}

int daObjBlockS_c::init_resources()
{
    ResourceSpec* res = 0;
    if (actor_id_value == ACTOR_BLOCK_S)
        res = &s_block_s_resources;
    if (res == 0)
        return 0;
    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_home_angle_x = m_angle.x;
    m_home_angle_y = m_angle.y;
    m_home_angle_z = m_angle.z;
    m_model.set_file(dExtSimpleModel_c::load_file(*res->model), 1, -1);
    m_shadow_model.init_cuboid();
    m_mesh_collider.set_file(
            (KCLFile*)dBgW_Kc::load_file(*res->collision),
            m_clsn_mat,
            OBJ_BLOCK_S_CLSN_SCALE,
            m_angle.y,
            *res->clps
    );
    m_with_mesh_clsn.init(this, FX32_CONST(40), FX32_CONST(40), 0, 0);
    m_with_mesh_clsn.start_detecting_water();
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    set_state(STATE_IDLE);
    m_eating_player = 0;
    reset_to_home();
    return 1;
}

void daObjBlockS_c::on_ground_pounded(dActor_c& other)
{
    kill();
}

int daObjBlockS_c::on_yoshi_try_eat()
{
    unsigned char v = m_break_timer;
    if (v != 0)
        return YOSHI_EAT_NONE;
    return YOSHI_EAT_HOLD;
}

void daObjBlockS_c::on_turn_into_egg(daPly_c& player)
{
    if (player.is_collecting_cap()) {
        if (m_coins_paid != 1) {
            give_player_coins(player, OBJ_BLOCK_S_NUM_COINS, 0);
            m_coins_paid = 1;
        }
    } else {
        unsigned int count = 0;
        if (m_coins_paid != 1) {
            m_coins_paid = 1;
            count = OBJ_BLOCK_S_NUM_COINS;
        }
        player.register_egg_coin_count(count, 0, 0);
    }
    set_state(STATE_BROKEN);
}

daObjBlockS_c* da_obj_block_s_c_class_init()
{
    return new daObjBlockS_c();
}

ModelFileRef g_broken_block_s_model_file(ASSET_BROKEN_BLOCK_S_BMD);
CollisionFileRef g_broken_block_s_collision_file(ASSET_BROKEN_BLOCK_S_KCL);

ResourceSpec s_block_s_resources = {
    &g_broken_block_s_model_file,
    &g_broken_block_s_collision_file,
    &g_block_s_clps,
};

extern block_s_state_fn s_block_s_enter_idle_pmf;
extern block_s_state_fn s_block_s_update_idle_pmf;
extern block_s_state_fn s_block_s_enter_carried_pmf;
extern block_s_state_fn s_block_s_update_carried_pmf;
extern block_s_state_fn s_block_s_enter_thrown_pmf;
extern block_s_state_fn s_block_s_update_thrown_pmf;
extern block_s_state_fn s_block_s_enter_spit_out_pmf;
extern block_s_state_fn s_block_s_update_spit_out_pmf;
extern block_s_state_fn s_block_s_enter_bouncing_pmf;
extern block_s_state_fn s_block_s_update_bouncing_pmf;
extern block_s_state_fn s_block_s_enter_in_mouth_pmf;
extern block_s_state_fn s_block_s_update_in_mouth_pmf;
extern block_s_state_fn s_block_s_enter_broken_pmf;
extern block_s_state_fn s_block_s_update_broken_pmf;

BlockSStateEntry s_block_s_states[7] = {
    { s_block_s_enter_idle_pmf, s_block_s_update_idle_pmf },
    { s_block_s_enter_carried_pmf, s_block_s_update_carried_pmf },
    { s_block_s_enter_thrown_pmf, s_block_s_update_thrown_pmf },
    { s_block_s_enter_spit_out_pmf, s_block_s_update_spit_out_pmf },
    { s_block_s_enter_bouncing_pmf, s_block_s_update_bouncing_pmf },
    { s_block_s_enter_in_mouth_pmf, s_block_s_update_in_mouth_pmf },
    { s_block_s_enter_broken_pmf, s_block_s_update_broken_pmf },
};
