enum DaBttBkCAssetId {
    ASSET_BATTA_BLOCK_BMD = 0x02ac
};

#include "game/game_decls.h"
#include "game/actors/object/crazed_crate.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "game/player/player_actor.h"
#include "nitro/fx/fx_types.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"

#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define STATE_FALL 0
#define STATE_CARRIED 1
#define STATE_YOSHI_MOUTH 2

#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_CLIP_RENDER 0x2
#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191

#define BTTBK_COIN_COUNT 5
#define BTTBK_POS_SHIFT 3
#define BTTBK_SHADOW_ALPHA 15
#define BTTBK_SHADOW_STRETCH 0x28000
#define BTTBK_BOUNCE_PERCENT 60

typedef daBttBk_c::StateTableRow DaBttBkStateRow;

extern ModelFileRef g_batta_block_model_file;
extern DaBttBkStateRow s_btt_bk_states[3];

#pragma defer_codegen off

daBttBk_c::~daBttBk_c()
{ }

s32 daBttBk_c::on_yoshi_try_eat()
{
    return YOSHI_EAT_PLAYER;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

static inline int is_being_eaten(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_A) != 0;
}

void daBttBk_c::handle_collision()
{
    if (md_cc_ac_c.other_owner == 0)
        return;
    void* p = get_grabbing_player(&md_cc_ac_c);
    if (p != 0) {
        m_carrier = (dActor_c*)p;
        set_state(STATE_CARRIED);
        return;
    }
    dActor_c* other = dActor_c::find_with_id(md_cc_ac_c.other_owner);
    if (other == 0)
        return;
    if (!is_player_actor(other))
        return;
    if (is_being_eaten(this)) {
        set_state(STATE_YOSHI_MOUTH);
        return;
    }
    if ((md_cc_ac_c.hit_flags & DCC_MEGA_CHARACTER) == 0)
        return;
    ((daPly_c*)other)->inc_mega_kill_count();
    FxVec3 v;
    FxVec3 v2;
    FxVec3 v3;
    int y0 = m_pos.y;
    int z = m_pos.z;
    int x = m_pos.x;
    int y = y0 + FX32_CONST(50);
    v.x = x;
    v.y = y;
    v.z = z;
    ParticleFx::EffectSystem::new_simple(PTCL_BATTA_BLOCK_BREAK, v.x, v.y, v.z);
    v2.x = v.x;
    v2.y = v.y;
    v2.z = v.z;
    poof_dust_at(v2);
    int t = m_pos.y + FX32_CONST(100);
    v3.x = v.x;
    v.y = t;
    v3.y = t;
    v3.z = v.z;
    spawn_coins(v3, BTTBK_COIN_COUNT, FX32_CONST(15), 0);
    Audio::play_bank3(NCS_SE_SCT_BLOCK_BURST, m_cam_space_pos);
    mark_for_destruction();
}

void daBttBk_c::update_model_transform()
{
    FxVec3 t;
    FxVec3 pos;
    int flags = m_flags;
    int in_yoshi_mouth_b = (flags & MFLAG_YOSHI_MOUTH_B) != 0;
    if (in_yoshi_mouth_b != false)
        return;
    dActor_c* carrier = m_carrier;
    if (carrier != 0) {
        int is_carried = (flags & ACTOR_FLAG_CARRIED) != 0;
        if (is_carried != false) {
            if (carrier->m_carry_matrix != 0) {
                int tx = FX32_CONST(12), ty = FX32_CONST(2), tz = 0;
                t.x = tx;
                t.y = ty;
                t.z = tz;
                carrier = m_carrier;
                g_scratch_mtx = *carrier->m_carry_matrix;
                matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, t.x, t.y, t.z);

                m_pos.x = g_scratch_mtx.t.x;
                m_pos.y = g_scratch_mtx.t.y;
                m_pos.z = g_scratch_mtx.t.z;
                vec3_lsl_in_place(&m_pos, BTTBK_POS_SHIFT);
            }
        }
    }
    matrix4_x3_from_rotation_xyz_ext(&m_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
    pos.x = m_pos.x;
    pos.y = m_pos.y;
    pos.z = m_pos.z;
    pos.y = pos.y + FX32_CONST(20);
    dBgCh_Gnd rg;
    rg.set_obj_and_pos(pos, 0);
    int ground_y = pos.y;
    if (rg.detect_clsn()) {
        ground_y = rg.clsn_y;
    }
    matrix4_x3_from_rotation_y(&m_shadow_mtx, m_angle.y);
    m_shadow_mtx.t.x = m_pos.x >> 3;
    m_shadow_mtx.t.y = ground_y >> 3;
    m_shadow_mtx.t.z = m_pos.z >> 3;
    {
        s16 a = m_angle.x;
        int sv = FX_SinIdx((unsigned short)(short)(a << 1) >> 4);
        if (sv < 0)
            sv = -sv;
        int result = FX_MUL(sv, BTTBK_SHADOW_STRETCH);
        drop_shadow_scale_xyz(
                m_shadow_model,
                m_shadow_mtx,
                FX32_CONST(150),
                FX32_CONST(50),
                result + FX32_CONST(150),
                BTTBK_SHADOW_ALPHA
        );
    }
}

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
}

int daBttBk_c::state_yoshi_mouth_main()
{
    if (!is_being_eaten(this) && !is_in_yoshi_mouth(this)) {
        m_eating_player = 0;
        set_state(STATE_FALL);
    }
    return 1;
}

int daBttBk_c::state_yoshi_mouth_init()
{
    m_horz_speed = 0;
    md_cc_ac_c.clear();
    m_state = STATE_YOSHI_MOUTH;
    return 1;
}

static inline int is_flag_set(dActor_c* actor, u32 bit)
{
    return (actor->m_flags & bit) != 0;
}

int daBttBk_c::state_carried_main()
{
    m_angle.x = m_carrier->m_angle.x;
    m_angle.y = m_carrier->m_angle.y;
    m_prev_angle.x = m_angle.x;
    m_prev_angle.y = m_angle.y;
    if (!is_flag_set(this, ACTOR_FLAG_HELD) || is_flag_set(this, ACTOR_FLAG_DROPPED)) {
        FxVec3 vector;
        FxVec3 vec2;
        int x = m_pos.x;
        int z = m_pos.z;
        int y = m_pos.y + FX32_CONST(180);
        vector.x = x;
        vector.y = y;
        vector.z = z;
        vec2.x = vector.x;
        vec2.y = vector.y;
        vec2.z = vector.z;
        poof_dust_at(vec2);
        ParticleFx::EffectSystem::new_simple(PTCL_BATTA_BLOCK_BREAK, vector.x, vector.y, vector.z);

        {
            int ybase = m_pos.y;
            int xx = vector.x;
            int y2 = ybase + FX32_CONST(100);
            int zz = vector.z;
            FxVec3 v3;
            v3.x = xx;
            v3.z = zz;
            vector.y = y2;
            v3.y = y2;
            spawn_coins(v3, BTTBK_COIN_COUNT, FX32_CONST(15), 0);
        }

        Audio::play_bank3(NCS_SE_SCT_BLOCK_BURST, m_cam_space_pos);
        mark_for_destruction();
    }
    md_cc_ac_c.clear();
    return 1;
}

int daBttBk_c::state_carried_init()
{
    m_state = STATE_CARRIED;
    m_flags &= ~(MFLAG_CLIP_BEHAVIOR | MFLAG_CLIP_RENDER);
    return 1;
}

int daBttBk_c::state_fall_main()
{
    d_bg_ch_actr_update_discrete_no_lava_veneer(&m_with_mesh_clsn);
    if (m_with_mesh_clsn.just_hit_ground()) {
        int v = m_speed.y * -BTTBK_BOUNCE_PERCENT;
        m_speed.y = v / 100;
    } else if (m_with_mesh_clsn.is_on_ground()) {
        m_speed.y = FX32_CONST(12);
    }
    update_pos(&md_cc_ac_c);
    handle_collision();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daBttBk_c::state_fall_init()
{
    m_speed.y = FX32_CONST(12);
    m_with_mesh_clsn.set_lim_mov_flag();
    m_state = STATE_FALL;
    return 1;
}

void daBttBk_c::update_state()
{
    state_func* p = &m_state_row->update;
    (this->**p)();
}

void daBttBk_c::enter_state()
{
    state_func* p = &m_state_row->enter;
    (this->**p)();
}

void daBttBk_c::set_state(int i)
{
    m_state_row = &s_btt_bk_states[i];
    enter_state();
}

s32 daBttBk_c::cleanup_resources()
{
    g_batta_block_model_file.release();
    return 1;
}

void daBttBk_c::on_pending_destroy()
{ }

int daBttBk_c::render()
{
    if (is_in_yoshi_mouth(this))
        return 1;
    m_model.render(0);
    return 1;
}

int daBttBk_c::behavior()
{
    update_state();
    update_model_transform();
    return 1;
}

int daBttBk_c::init_resources()
{
    FxVec3 pos;
    BMDFile* file = dExtSimpleModel_c::load_file(g_batta_block_model_file);
    m_model.set_file(file, 1, 1);
    m_shadow_model.init_cuboid();
    md_cc_ac_c.init(
            this,
            FX32_CONST(100),
            FX32_CONST(120),
            DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT,
            DCC_MEGA_CHARACTER | DCC_GRAB | DCC_YOSHI_TONGUE
    );
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    {
        int spawn_y;
        pos.x = m_pos.x;
        spawn_y = m_pos.y;
        pos.y = spawn_y;
        pos.z = m_pos.z;
        pos.y = spawn_y + FX32_CONST(200);
    }
    dBgCh_Gnd ground;
    ground.set_obj_and_pos(pos, 0);
    if (ground.detect_clsn())
        m_pos.y = ground.clsn_y;
    else
        m_pos.y = pos.y;
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    m_with_mesh_clsn.init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
    m_carrier = 0;
    set_state(STATE_FALL);
    update_model_transform();
    return 1;
}

void daBttBk_c::on_turn_into_egg(daPly_c& player)
{
    if (player.is_collecting_cap()) {
        give_player_coins(player, BTTBK_COIN_COUNT, 0);
    }
    FxVec3 vector;
    FxVec3 vec2;
    int x = m_pos.x;
    int z = m_pos.z;
    int y = m_pos.y + FX32_CONST(180);
    vector.x = x;
    vector.y = y;
    vector.z = z;
    vec2.x = vector.x;
    vec2.y = vector.y;
    vec2.z = vector.z;
    poof_dust_at(vec2);
    ParticleFx::EffectSystem::new_simple(PTCL_BATTA_BLOCK_BREAK, vector.x, vector.y, vector.z);
    Audio::play_bank3(NCS_SE_SCT_BLOCK_BURST, m_cam_space_pos);
    mark_for_destruction();
}

daBttBk_c* da_btt_bk_c_class_init()
{
    return new daBttBk_c();
}

ModelFileRef g_batta_block_model_file(ASSET_BATTA_BLOCK_BMD);
DaBttBkStateRow s_btt_bk_states[3] = {
    { &daBttBk_c::state_fall_init, &daBttBk_c::state_fall_main },
    { &daBttBk_c::state_carried_init, &daBttBk_c::state_carried_main },
    { &daBttBk_c::state_yoshi_mouth_init, &daBttBk_c::state_yoshi_mouth_main },
};
