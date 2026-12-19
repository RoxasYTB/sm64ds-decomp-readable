#include "game/game_common.h"
#include "game/actors/enemy/cheep_cheep.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/animation/frame_control.h"
#include "game/game_decls.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"

#define PUKUPUKU_DIRECTION_MASK 0xf
#define PUKUPUKU_PHASE_TIMER_RANDOM_MASK 0x3f
#define PUKUPUKU_PHASE_TIMER_MIN 50
#define PUKUPUKU_STATE_SWIM_STATE_TIMER_FRAMES 50

#define PUKUPUKU_POS_SHIFT 3

#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191

typedef void (dEnemyBase_c::*puku_main_pmf)();
struct PukuMainView {
    char enter[8];
    puku_main_pmf main;
};

typedef int (daPukupuku_c::*puku_state_entry)();
struct PukuStateRow {
    puku_state_entry enter, update;
};

struct PukuBodyOffset {
    fx32 x, y, z;
};

extern ModelFileRef g_pukupuku_model_file;
extern AnimationFileRef g_pukupuku_swim_animation_file;
extern PukuStateRow s_pukupuku_swim_state;
extern PukuStateRow s_pukupuku_pause_state;

extern PukuBodyOffset s_pukupuku_collider_offset;

int* da_pukupuku_c_class_init(void)
{
    return (int*)new daPukupuku_c;
}

int daPukupuku_c::init_resources()
{
    struct BMDFile* bmd;
    struct FxVec3 v;

    bmd = (struct BMDFile*)dExtSimpleModel_c::load_file(g_pukupuku_model_file);
    m_anm_model.set_file(bmd, 1, -1);

    dExtFrameCtrl_c::load_file(g_pukupuku_swim_animation_file);

    v.x = s_pukupuku_collider_offset.x;
    v.y = s_pukupuku_collider_offset.y;
    v.z = s_pukupuku_collider_offset.z;
    md_cc_ac_pos_c.init(
            this, v, FX32_CONST(50), FX32_CONST(60), DCC_CHAR_PROJECTILE | DCC_ENEMY, DCC_YOSHI_TONGUE
    );

    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_angle.y = m_prev_angle.y;
    m_with_mesh_clsn.init(this, FX32_CONST(30), FX32_CONST(30), 0, 0);

    m_anm_model.set_anim((BCAFile*)g_pukupuku_swim_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);

    set_state((puku_state_pmf*)&s_pukupuku_swim_state);
    return 1;
}

int daPukupuku_c::behavior()
{
    if (update_yoshi_eat(m_with_mesh_clsn) != 0) {
        md_cc_ac_pos_c.clear();
        if (m_eaten_by_yoshi != 0) {
            if (m_spit_out_timer == 0) {
                md_cc_ac_pos_c.refresh_frame();
            }
        }
        update_model_matrix();
        return 1;
    }

    dec_if_above0_short(&m_state_timer);
    update_pos(&md_cc_ac_pos_c);
    {
        PukuMainView* q = (PukuMainView*)m_state;
        if (q->main != 0)
            (this->*(q->main))();
    }
    m_angle.y = m_prev_angle.y;
    m_anm_model.speed = FX32_ONE;
    static_cast<dExtFrameCtrl_c&>(m_anm_model).advance();
    update_model_matrix();
    check_player_hit();
    md_cc_ac_pos_c.clear();
    {
        daPly_c* p = closest_player();
        if (p != 0 && p->m_is_vanish == 0) {
            md_cc_ac_pos_c.refresh_frame();
        }
    }
    return 1;
}

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
}

int daPukupuku_c::render()
{
    if (is_in_yoshi_mouth(this))
        return 1;
    m_anm_model.render(0);
    return 1;
}

void daPukupuku_c::on_pending_destroy()
{ }

int daPukupuku_c::cleanup_resources()
{
    g_pukupuku_model_file.release();
    g_pukupuku_swim_animation_file.release();
    return 1;
}

void daPukupuku_c::update_model_matrix()
{
    FxVec3 v;
    vec3_asr(&v, &m_pos, PUKUPUKU_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    m_anm_model.mat4x3 = g_scratch_mtx;
}

struct PukuStateC { };
int daPukupuku_c::set_state(puku_state_pmf* p)
{
    m_state = p;
    puku_state_pmf* q = m_state;
    if (*q == 0)
        return 1;
    return (((PukuStateC*)this)->**q)();
}

int daPukupuku_c::init_state_swim()
{
    unsigned int r = random_int_internal(&g_actor_rng.value);
    m_target_angle_y = ((r >> 8) & PUKUPUKU_DIRECTION_MASK) << 0xc;
    r = random_int_internal(&g_actor_rng.value);
    m_state_timer = (s16)(((r >> 8) & PUKUPUKU_PHASE_TIMER_RANDOM_MASK) + PUKUPUKU_PHASE_TIMER_MIN);
    m_horz_speed = FX32_CONST(5);
    return 1;
}

int daPukupuku_c::state_swim()
{
    if (vec3_dist(&m_pos, &m_home_pos) > FX32_CONST(1000)) {
        m_state_timer = PUKUPUKU_STATE_SWIM_STATE_TIMER_FRAMES;
        m_target_angle_y = vec3_horz_angle(&m_pos, &m_home_pos);
    }
    approach_angle(&m_prev_angle.y, m_target_angle_y, 1, DEG(1.40625), DEG(2.8125));
    if (m_state_timer == 0)
        set_state((puku_state_pmf*)&s_pukupuku_pause_state);
    return 1;
}

int daPukupuku_c::init_state_pause()
{
    unsigned int r = random_int_internal(&g_actor_rng.value);
    m_state_timer = (s16)(((r >> 8) & PUKUPUKU_PHASE_TIMER_RANDOM_MASK) + PUKUPUKU_PHASE_TIMER_MIN);
    m_horz_speed = 0;
    return 1;
}

int daPukupuku_c::state_pause()
{
    if (m_state_timer == 0) {
        set_state((puku_state_pmf*)&s_pukupuku_swim_state);
    }
    return 1;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

void daPukupuku_c::check_player_hit()
{
    FxVec3 v;
    v.x = s_pukupuku_collider_offset.x;
    v.y = s_pukupuku_collider_offset.y;
    v.z = s_pukupuku_collider_offset.z;
    md_cc_ac_pos_c.set_pos_relative_to_actor(v);
    {
        unsigned int id = md_cc_ac_pos_c.other_owner;
        if (id == 0)
            return;
        {
            daPly_c* a = (daPly_c*)dActor_c::find_with_id(id);
            if (!is_player_actor(a))
                return;
            if (a->m_is_vanish != 0)
                return;
            {
                FxVec3 hv;
                hv.x = m_pos.x;
                hv.y = m_pos.y;
                hv.z = m_pos.z;
                a->hurt(hv, 1, FX32_CONST(12), 1, 0, 1);
            }
        }
    }
}

enum DaPukupukuCAssetId {
    ASSET_PUKUPUKU_BMD = 0x0418,
    ASSET_PUKUPUKU_SWIM_BCA = 0x0419
};

ModelFileRef g_pukupuku_model_file(ASSET_PUKUPUKU_BMD);
AnimationFileRef g_pukupuku_swim_animation_file(ASSET_PUKUPUKU_SWIM_BCA);
PukuStateRow s_pukupuku_swim_state = { &daPukupuku_c::init_state_swim, &daPukupuku_c::state_swim };
PukuStateRow s_pukupuku_pause_state = { &daPukupuku_c::init_state_pause, &daPukupuku_c::state_pause };

PukuBodyOffset s_pukupuku_collider_offset = { 0, -0x1e000, 0 };
