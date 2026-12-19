enum DaOwlCAssetId {
    ASSET_OWL_BMD = 0x03cb,
    ASSET_OWL_FLY_1_BCA = 0x03cc,
    ASSET_OWL_FLY_2_BCA = 0x03cd,
    ASSET_OWL_FLY_FREE_BCA = 0x03ce
};

#pragma defer_codegen off

#include "game/game_decls.h"

#define OWL_ENTER_CARRYING_STATE_TIMER_FRAMES 30
#define OWL_UPDATE_HOVER_STATE_TIMER_FRAMES 50

#define OWL_MSG_UPDATE_HOVER 0xa2

#define OWL_POS_SHIFT 3

int s_owl_rider_offset[3] = { 0, 0xfffe0000, 0 };
#include "game/actors/npc/hoot.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "engine/math/course_random.h"
#include "audio/sound_player.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define OWL_SHADOW_ALPHA 15
#define OWL_FLAP_FRAME 2
#define OWL_GRIP_FLAP_FRAMES 10
#define OWL_TURN_DIVISOR 0xa
#define OWL_WANDER_RANDOM_MASK 0x3f
#define OWL_BOB_PHASE_STEP 0x200
#define OWL_BOB_AMPLITUDE FX32_CONST(100)

struct OwlState {
    int (daOwl_c::*enter)();
    int (daOwl_c::*main)();

    OwlState(int (daOwl_c::*enter_fn)(), int (daOwl_c::*main_fn)())
        : enter(enter_fn)
        , main(main_fn)
    { }
};

typedef char OwlStateSizeMustBe0x10[sizeof(OwlState) == 0x10 ? 1 : -1];

extern ModelFileRef g_owl_model_file;
extern AnimationFileRef g_owl_fly2_animation_file;
extern AnimationFileRef g_owl_fly_free_animation_file;
extern AnimationFileRef g_owl_fly1_animation_file;
extern OwlState s_owl_return_state;
extern OwlState s_dormant_state;
extern OwlState s_owl_talk_state;
extern OwlState s_owl_hover_state;
extern OwlState s_carrying_state;

enum {
    ACTOR_PLAYER = 0xbf,
    OPACITY_MAX = 0x1f,
    TALK_IDLE = 0,
    TALK_TALKING = 1,
    TALK_DONE = 2
};

#define OWL_STATE(sym)      ((daOwl_c::MachineState *)&(sym))
#define OWL_STATE_DORMANT   OWL_STATE(s_dormant_state)
#define OWL_STATE_HOVER     OWL_STATE(s_owl_hover_state)
#define OWL_STATE_TALK      OWL_STATE(s_owl_talk_state)
#define OWL_STATE_CARRY     OWL_STATE(s_carrying_state)
#define OWL_STATE_RETURN    OWL_STATE(s_owl_return_state)

#define OWL_TIMER(o)        ((o)->m_state_timer)

#define OWL_FRAME(o)        ((u16)((o)->m_anm_model.curr_frame >> 12))

extern signed char g_current_sublevel;
extern unsigned char g_current_star_id;
void play_bank3_sound_at_position(unsigned int a, const FxVec3* pos);
int is_star_collected_in_cur_level(int);
extern "C" {
int get_owl_grip_state(void* c);
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

daOwl_c::~daOwl_c()
{ }

void daOwl_c::try_pick_up_rider()
{
    FxVec3 st;
    FxVec3 offset;
    offset.x = s_owl_rider_offset[0];
    offset.y = s_owl_rider_offset[1];
    offset.z = s_owl_rider_offset[2];
    md_cc_ac_pos_c.set_pos_relative_to_actor(offset);
    if (md_cc_ac_pos_c.other_owner == 0)
        return;
    dActor_c* other = dActor_c::find_with_id(md_cc_ac_pos_c.other_owner);
    if (other == 0)
        return;
    if (!is_player_actor(other))
        return;
    m_rider = (daPly_c*)other;
    st.x = 0;
    st.y = 0;
    st.z = 0;
    st.y = FX32_CONST(6200);
    if (g_current_sublevel == SUBLEVEL_HIGH_MT)
        st.y = FX32_CONST(4500);
    m_speed.x = 0;
    m_speed.y = 0;
    m_speed.z = 0;
    if (m_rider->grab_owl(this, &st) != 1) {
        m_rider = 0;
        return;
    }
    change_state(OWL_STATE_CARRY);
}

int daOwl_c::update_return()
{
    if (m_owl_scratch == 0) {
        if (m_opacity != 0) {
            m_opacity--;
            m_prev_angle.x = 0;
            m_speed.y = FX32_CONST(20);
        } else {
            m_owl_scratch = 1;
            m_speed.x = 0;
            m_speed.y = 0;
            m_speed.z = 0;
            m_pos.x = m_anchor.x;
            m_pos.y = m_anchor.y;
            m_pos.z = m_anchor.z;
            m_pos.y += FX32_CONST(100);
        }
    } else {
        approach_linear(m_pos, m_anchor, FX32_CONST(2));
        if (m_opacity < OPACITY_MAX) {
            m_opacity++;
        } else {
            m_opacity = OPACITY_MAX;
            change_state(OWL_STATE_HOVER);
        }
    }
    return 1;
}

int daOwl_c::enter_return()
{
    m_owl_scratch = 0;
    m_state_timer = 0;
    m_anim_speed = FX32_CONST(2);
    m_anm_model.set_anim((BCAFile*)g_owl_fly1_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daOwl_c::update_carrying()
{
    daPly_c* rider;

    if (OWL_TIMER(this) == 1) {
        m_anm_model.set_anim((BCAFile*)g_owl_fly2_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
        m_anim_speed = FX32_ONE;
    }

    if (OWL_TIMER(this) == 0) {
        m_sound_handle = Audio::play_long(
                m_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_OWL_GLIDE_LV, m_cam_space_pos, 0
        );
    }

    if (OWL_TIMER(this) != 0) {
        if (m_owl_scratch == 0 && OWL_FRAME(this) <= OWL_FLAP_FRAME) {
            play_bank3_sound_at_position(NCS_SE_SCT_OWL, &m_cam_space_pos);
            m_owl_scratch = 1;
        } else {
            if (OWL_FRAME(this) > OWL_FLAP_FRAME)
                m_owl_scratch = 0;
        }
    }

    rider = m_rider;
    if (rider != 0 && (rider)->get_owl_grip_state() == 1) {
        OWL_TIMER(this) = OWL_GRIP_FLAP_FRAMES;
        m_anm_model.set_anim((BCAFile*)g_owl_fly1_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    }

    approach_angle(&m_prev_angle.x, 0, OWL_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));

    if (m_with_mesh_clsn.is_on_wall() != 0 || d_bg_ch_actr_is_on_ceiling(&m_with_mesh_clsn) != 0) {
        rider = m_rider;
        if (rider != 0 && rider->release_owl() != 0) {
            m_with_mesh_clsn.reset_sphere_query();
            m_rider = 0;
            m_owl_scratch = 0;
            m_state_timer = 0;
            change_state(OWL_STATE_RETURN);
            return 1;
        }
    }

    rider = m_rider;
    if (rider == 0 || (rider != 0 && (rider)->get_owl_grip_state() < 0)) {
        m_rider = 0;
        m_owl_scratch = 0;
        m_state_timer = 0;
        change_state(OWL_STATE_RETURN);
    }
    return 1;
}

int daOwl_c::enter_carrying()
{
    m_state_timer = OWL_ENTER_CARRYING_STATE_TIMER_FRAMES;
    m_owl_scratch = 0;
    m_anm_model.set_anim((BCAFile*)g_owl_fly1_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anim_speed = FX32_CONST(2);
    return 1;
}

int daOwl_c::update_hover()
{
    if (m_talk_state == TALK_IDLE) {
        if (closest_player() != 0) {
            daPly_c* player = m_talk_target;
            if (player != 0) {
                u16 busy = player->m_state_flags & PLAYER_SF_HELD_BY_MESSAGE;
                if (busy == 0) {
                    if (player->start_talk(*this, 1) != 0) {
                        if (m_talk_target->show_message(*this, OWL_MSG_UPDATE_HOVER, &m_pos, 0, 0) == 1) {
                            play_bank3_sound_at_position(NCS_SE_OWL_VOICE, &m_cam_space_pos);
                            m_talk_state = TALK_TALKING;
                            change_state(OWL_STATE_TALK);
                            return 1;
                        }
                    }
                }
            }
        }
    }

    if (vec3_dist(&m_pos, &m_anchor) > FX32_CONST(400)) {
        m_state_timer = OWL_UPDATE_HOVER_STATE_TIMER_FRAMES;
        m_wander_angle_y = vec3_horz_angle(&m_pos, &m_anchor);
    } else if (OWL_TIMER(this) == 0) {
        m_wander_angle_y = (((u32)random_int_internal(&g_actor_rng.value) >> 8) << 12);
        m_state_timer = (((u32)random_int_internal(&g_actor_rng.value) >> 8) & OWL_WANDER_RANDOM_MASK)
                + OWL_UPDATE_HOVER_STATE_TIMER_FRAMES;
    }

    approach_angle(&m_prev_angle.y, m_wander_angle_y, OWL_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));
    approach_angle(&m_prev_angle.x, 0, OWL_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));

    FxVec3 step(0, 0, FX32_CONST(5));
    FxVec3 unused(0, 0, 0);

    m_owl_scratch += OWL_BOB_PHASE_STEP;
    approach_linear(
            m_pos.y,
            m_anchor.y + FX_MUL(FX_SinIdx((u16)(s16)m_owl_scratch >> 4), OWL_BOB_AMPLITUDE),
            FX32_CONST(3)
    );

    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_prev_angle.y);
    MTX_MultVec43(&step, &g_scratch_mtx, &m_speed);
    return 1;
}

int daOwl_c::enter_hover()
{
    m_anm_model.set_anim((BCAFile*)g_owl_fly_free_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_wander_angle_y = (((u32)random_int_internal(&g_actor_rng.value) >> 8) << 0xc);
    m_state_timer = (((u32)random_int_internal(&g_actor_rng.value) >> 8) & OWL_WANDER_RANDOM_MASK)
            + OWL_UPDATE_HOVER_STATE_TIMER_FRAMES;
    m_anim_speed = FX32_ONE;
    return 1;
}

int daOwl_c::update_talk()
{
    if (m_talk_target == 0) {
        change_state(OWL_STATE_HOVER);
        return 1;
    }

    VecFx32 v = *(VecFx32*)&m_talk_target->m_pos;
    FxVec3 w;
    w.x = v.x;
    w.y = v.y;
    w.z = v.z;
    approach_angle(&m_prev_angle.y, vec3_horz_angle(&m_pos, &w), OWL_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));
    FxVec3 u;
    v.y += FX32_CONST(200);
    u.x = v.x;
    u.y = v.y;
    u.z = v.z;
    approach_angle(&m_prev_angle.x, vec3_vert_angle(&m_pos, &u), OWL_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));
    if (m_talk_target->get_talk_state() < 0) {
        m_talk_state = TALK_DONE;
        change_state(OWL_STATE_HOVER);
    }
    return 1;
}

int daOwl_c::enter_talk()
{
    m_speed.x = 0;
    m_speed.y = 0;
    m_speed.z = 0;
    m_anm_model.set_anim((BCAFile*)g_owl_fly_free_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daOwl_c::update_dormant()
{
    daPly_c* p = closest_player();
    if (p != 0 && p->m_climb_clsn != 0) {
        const FxVec3* player_pos = &p->m_pos;
        FxVec3 pp;
        FxVec3 d;
        pp.x = player_pos->x;
        pp.y = player_pos->y;
        pp.z = player_pos->z;
        m_pos.y = p->m_ground_y + FX32_CONST(400);
        m_talk_target = p;
        vec3_sub(&d, &m_pos, &pp);
        if (VEC_Mag(&d) < FX32_CONST(40)) {
            d.x = m_pos.x;
            d.y = m_pos.y;
            d.z = m_pos.z;
            d.x = 0;
            d.y = 0;
            d.z = FX32_CONST(800);
            matrix4_x3_from_rotation_y(&g_scratch_mtx, DEG(90));
            MTX_MultVec43(&d, &g_scratch_mtx, &m_anchor);
            {
                m_anchor.x += m_pos.x;
                m_anchor.y += m_pos.y;
                m_anchor.z += m_pos.z;
            }
            m_prev_angle.y = vec3_horz_angle(&m_pos, &m_anchor);
            m_angle.y = m_prev_angle.y;
            change_state(OWL_STATE_HOVER);
        }
    }
    return 1;
}

int daOwl_c::enter_dormant()
{
    m_anm_model.set_anim((BCAFile*)g_owl_fly_free_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daOwl_c::change_state(MachineState* state)
{
    m_current_state = state;
    MachineState* s = m_current_state;
    if (s->m_enter == 0)
        return 1;
    return (this->*(s->m_enter))();
}

void daOwl_c::update_model_transform()
{
    Mat4x3 out;
    FxVec3 v;
    vec3_asr(&v, &m_pos, OWL_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    m_anm_model.apply_opacity(m_opacity, 1);
    m_anm_model.mat4x3 = g_scratch_mtx;
    MTX_Concat43(&m_anm_model.data.transforms[1], &m_anm_model.mat4x3, &out);
    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x >> 3, (m_pos.y - FX32_CONST(56)) >> 3, m_pos.z >> 3);
    m_shadow_mat = g_scratch_mtx;
    drop_shadow_rad_height(m_shadow_model, m_shadow_mat, FX32_CONST(100), FX32_CONST(800), OWL_SHADOW_ALPHA);
}

void daOwl_c::follow_rider_matrix()
{
    daPly_c* m;
    if (m_rider == 0)
        return;
    FxVec3 v(0, 0, 0);
    m = m_rider;
    g_scratch_mtx = *m->m_carry_matrix;
    matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, FX32_CONST(3), 0, 0);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, -DEG(135), DEG(22.5), FX32_CONST(4));
    v.x = g_scratch_mtx.t.x;
    v.y = g_scratch_mtx.t.y;
    v.z = g_scratch_mtx.t.z;
    m_pos.x = v.x << 3;
    m_pos.y = v.y << 3;
    m_pos.z = v.z << 3;
    m_prev_angle.y = m_rider->m_angle.y;
    m_prev_angle.x = 0;
    m_anm_model.mat4x3 = g_scratch_mtx;
}

int daOwl_c::cleanup_resources()
{
    g_owl_model_file.release();
    g_owl_fly1_animation_file.release();
    g_owl_fly2_animation_file.release();
    g_owl_fly_free_animation_file.release();
    return 1;
}

void daOwl_c::on_pending_destroy()
{ }

int daOwl_c::render()
{
    if (m_current_state == OWL_STATE_DORMANT)
        return 1;
    m_anm_model.render(0);
    return 1;
}

int daOwl_c::behavior()
{
    dec_if_above0_short(&OWL_TIMER(this));
    {
        MachineState* o = m_current_state;
        if (o->m_main != 0) {
            (this->*(o->m_main))();
        }
    }
    if (m_current_state == OWL_STATE_DORMANT)
        return 1;
    m_anm_model.speed = m_anim_speed;
    m_anm_model.advance();
    {
        MachineState* m = m_current_state;
        if ((m == OWL_STATE_TALK || m == OWL_STATE_HOVER || m == OWL_STATE_RETURN)
            && (unsigned short)(m_anm_model.curr_frame >> 0xc) == 0) {
            play_bank3_sound_at_position(NCS_SE_SCT_OWL, &m_cam_space_pos);
        }
    }
    if (m_current_state == OWL_STATE_CARRY) {
        if (m_current_state == OWL_STATE_CARRY) {
            follow_rider_matrix();
            m_angle.x = m_prev_angle.x;
            m_angle.y = m_prev_angle.y;
            m_angle.z = m_prev_angle.z;
            update_wm_clsn(m_with_mesh_clsn, 0);
        } else {
            update_model_transform();
        }
        return 1;
    }
    {
        int fall_speed = m_speed.y + m_vert_accel;
        int clamped = m_terminal_velocity;
        int keep = m_speed.z;
        if (fall_speed >= clamped)
            clamped = fall_speed;
        m_speed.y = clamped;
        m_speed.z = keep;
    }
    update_pos_with_only_speed(&md_cc_ac_pos_c);
    m_angle.x = m_prev_angle.x;
    m_angle.y = m_prev_angle.y;
    m_angle.z = m_prev_angle.z;
    update_model_transform();
    if (m_current_state == OWL_STATE_HOVER && m_talk_state == TALK_DONE) {
        try_pick_up_rider();
    }
    md_cc_ac_pos_c.clear();
    md_cc_ac_pos_c.refresh_frame();
    return 1;
}

int daOwl_c::init_resources()
{
    FxVec3 v0;
    void* f;

    f = dExtSimpleModel_c::load_file(g_owl_model_file);
    m_anm_model.set_file((BMDFile*)f, 1, -1);
    m_shadow_model.init_cylinder();
    dExtFrameCtrl_c::load_file(g_owl_fly1_animation_file);
    dExtFrameCtrl_c::load_file(g_owl_fly2_animation_file);
    dExtFrameCtrl_c::load_file(g_owl_fly_free_animation_file);
    v0.x = s_owl_rider_offset[0];
    v0.y = s_owl_rider_offset[1];
    v0.z = s_owl_rider_offset[2];
    md_cc_ac_pos_c.init(
            this, v0, FX32_CONST(100), FX32_CONST(100), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0
    );

    m_rider = 0;
    md_cc_ac_pos_c.flags |= DCC_CHAR_MOVEMENT;
    m_terminal_velocity = -FX32_CONST(30);
    m_anim_speed = FX32_ONE;
    m_opacity = OPACITY_MAX;
    m_with_mesh_clsn.init(this, FX32_CONST(80), FX32_CONST(100), (Vector316*)0, 0);
    change_state(OWL_STATE_DORMANT);

    if (g_current_sublevel == SUBLEVEL_BATTAN_KING_MAP) {
        if (g_current_star_id == 1 || is_star_collected_in_cur_level(1) == 0) {
            mark_for_destruction();
            return 0;
        }
    }
    return 1;
}

daOwl_c* da_owl_c_class_init()
{
    return new daOwl_c();
}

ModelFileRef g_owl_model_file(ASSET_OWL_BMD);
AnimationFileRef g_owl_fly1_animation_file(ASSET_OWL_FLY_1_BCA);
AnimationFileRef g_owl_fly2_animation_file(ASSET_OWL_FLY_2_BCA);
AnimationFileRef g_owl_fly_free_animation_file(ASSET_OWL_FLY_FREE_BCA);

OwlState s_dormant_state(&daOwl_c::enter_dormant, &daOwl_c::update_dormant);
OwlState s_owl_talk_state(&daOwl_c::enter_talk, &daOwl_c::update_talk);
OwlState s_owl_hover_state(&daOwl_c::enter_hover, &daOwl_c::update_hover);
OwlState s_carrying_state(&daOwl_c::enter_carrying, &daOwl_c::update_carrying);
OwlState s_owl_return_state(&daOwl_c::enter_return, &daOwl_c::update_return);
