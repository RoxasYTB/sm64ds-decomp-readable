enum DAPgMthrAssetId {
    ASSET_PENGUIN_BMD = 0x03fb,
    ASSET_PENGUIN_ANGRY_BTP = 0x03fd,
    ASSET_PENGUIN_WAIT1_BCA = 0x0406,
    ASSET_PENGUIN_WAIT1_BTP = 0x0407,
    ASSET_PENGUIN_WALK_BCA = 0x0408
};

#include "game/game_common.h"
#include "audio/sound_ids.h"
#include "game/actors/npc/mother_penguin.h"
#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "game/game_decls.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/animation/frame_control.h"
#include "engine/collision/surface_attributes.h"
#include "engine/collision/surface_hit.h"
#include "game/player/player_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "audio/sound_player.h"
#include "engine/math/approach.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "game/player/player_dialog_ids.h"

#define PG_MTHR_NUM_ANIM_FILES 2
#define PG_MTHR_NUM_TEX_PAT_FILES 2

#define PG_MTHR_STATE_TALK_ENTER_TALK_TIMER_FRAMES 60

#define PG_MTHR_SLOT_PARAM_MASK 0xf

#define PG_MTHR_SHADOW_ALPHA 15
#define PG_MTHR_TURN_RATE 0x514
#define PG_MTHR_LOOK_RATE 0x250
#define PG_MTHR_FOOT_FRAME_A 9
#define PG_MTHR_FOOT_FRAME_B 0x15
#define PG_MTHR_CRY_FRAME_A 0x10
#define PG_MTHR_CRY_FRAME_B 0x25
#define PG_MTHR_STAR_PARAM_NO_MARKER 0x40
#define TALK_STEP_TURN_AND_SPEAK 1
#define TALK_STEP_WAIT_END 2
#define TALK_STEP_COOLDOWN 3

#define STATE_STAND 0
#define STATE_TALK 1
#define STATE_FOLLOW 2

enum {
    ACTOR_PLAYER = 0xbf,
    ACTOR_BABY_PENGUIN_ID = 0x100,
    ACTOR_POWER_STAR_ID = 0xb2,
    YOSHI_CHARACTER = 3,
    MESSAGE_NO_BABY = 0xac,
    MESSAGE_OWN_BABY = 0xad,
    MESSAGE_OTHER_BABY = 0xae,
    BABY_IS_OWN = 0,
    BABY_IS_OTHER = 1,

    HOME_RANGE = 0x5dc000,
    LOOK_RANGE = 0x1c2000,

    LOOK_BONE = 5,
    HIT_TOUCH = 0x8000000
};

typedef daPgMthr_c::MachineState PgMthrState;
extern "C" {
extern int angle_delta(int a, int b);
extern AnimationFileRef g_penguin_walk_animation_file;
extern TexPatternFileRef g_penguin_angry_texture_sequence_file;
extern TexPatternFileRef g_penguin_wait1_texture_sequence_file;
extern AnimationFileRef g_penguin_wait1_animation_file;
extern PgMthrState s_pg_mthr_states[3];
extern ModelFileRef g_pg_mthr_penguin_model_file;
extern SharedFileRef* s_pg_mthr_tex_pat_files[2];
extern SharedFileRef* s_pg_mthr_anim_files[2];
}

daPgMthr_c* da_pg_mthr_c_class_init()
{
    return new daPgMthr_c();
}

int daPgMthr_c::init_resources()
{
    BMDFile* m = dExtSimpleModel_c::load_file(g_pg_mthr_penguin_model_file);
    m_anm_model.set_file(m, 1, 1);
    for (int i = 0; i < PG_MTHR_NUM_ANIM_FILES; i++)
        dExtFrameCtrl_c::load_file(*s_pg_mthr_anim_files[i]);
    for (int i = 0; i < PG_MTHR_NUM_TEX_PAT_FILES; i++) {
        SharedFileRef* t = s_pg_mthr_tex_pat_files[i];
        dExtAnmTexPat_c::load_file(*t);
        dExtAnmTexPat_c::prepare(*(BMDFile*)g_pg_mthr_penguin_model_file.file_ptr, *(BTPFile*)t->file_ptr);
    }
    if (m_shadow_model.init_cylinder() == 0)
        return 0;
    md_cc_ac_c.init(
            this,
            FX32_CONST(260),
            FX32_CONST(300),
            DCC_TOUCH | DCC_PLAYER_INTERACT | DCC_CHAR_PROJECTILE,
            DCC_COLLECTABLE | DCC_PLAYER_INTERACT
    );
    change_state(STATE_STAND);
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    m_with_mesh_clsn.init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
    FxVec3 pos;
    pos.x = m_pos.x;
    pos.y = m_pos.y;
    pos.z = m_pos.z;
    pos.y += FX32_CONST(20);
    dBgCh_Gnd ground;
    ground.set_obj_and_pos(pos, 0);
    if (ground.detect_clsn())
        m_pos.y = ground.clsn_y;
    else
        m_pos.y = pos.y;
    m_home_pos = m_pos;
    m_player = 0;
    update_model_and_shadow();
    return 1;
}

int daPgMthr_c::behavior()
{
    call_state_update();
    m_anm_model.dExtFrameCtrl_c::advance();
    m_texture_sequence.advance();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    m_anm_model.update_verts();
    update_model_and_shadow();
    return 1;
}

int daPgMthr_c::render()
{
    m_texture_sequence.refresh_frame(m_anm_model.data);
    m_anm_model.dExtSimpleModel_c::render(0);
    return 1;
}

void daPgMthr_c::on_pending_destroy()
{ }

int daPgMthr_c::cleanup_resources()
{
    g_pg_mthr_penguin_model_file.release();
    for (int i = 0; i < PG_MTHR_NUM_ANIM_FILES; i++)
        s_pg_mthr_anim_files[i]->release();
    for (int i = 0; i < PG_MTHR_NUM_TEX_PAT_FILES; i++)
        s_pg_mthr_tex_pat_files[i]->release();
    return 1;
}

void daPgMthr_c::change_state(int i)
{
    m_state = &s_pg_mthr_states[i];
    call_state_enter();
}

void daPgMthr_c::call_state_enter()
{
    state_func* enter = &m_state->enter;
    (this->**enter)();
}

void daPgMthr_c::call_state_update()
{
    state_func* update = &m_state->update;
    (this->**update)();
}

int daPgMthr_c::state_stand_enter()
{
    m_anm_model.set_anim((BCAFile*)g_penguin_wait1_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_ONE;
    m_texture_sequence.set_file(
            *(BTPFile*)g_penguin_wait1_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
    );
    m_horz_speed = 0;
    m_player = 0;
    m_current_state_id = STATE_STAND;
    return 1;
}

int daPgMthr_c::state_stand_update()
{
    daPly_c* toucher;
    dActor_c* held;
    daPly_c* near;

    if (m_gave_star != 0)
        check_follow();
    toucher = find_new_toucher();
    held = 0;
    if (toucher != 0) {
        if (toucher->create_param != YOSHI_CHARACTER)
            held = toucher->m_held_obj;
        begin_talk(toucher, held);
    }
    near = closest_player();
    turn_head_toward((char*)near);
    update_pos(&md_cc_ac_c);
    update_floor_and_walls(&m_with_mesh_clsn);
    if (m_gave_star == 0 && m_holding_baby == 0) {
        unsigned int frame = ((unsigned int)m_anm_model.curr_frame << 4) >> 16;
        if (frame == PG_MTHR_CRY_FRAME_A || frame == PG_MTHR_CRY_FRAME_B)
            play_bank3_sound_at(NCS_SE_SCT_LPN_VOICE, &m_cam_space_pos);
    }
    return 1;
}

int daPgMthr_c::state_talk_enter()
{
    m_anm_model.set_anim((BCAFile*)g_penguin_wait1_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_ONE;
    m_talk_step = 0;
    m_talk_timer = PG_MTHR_STATE_TALK_ENTER_TALK_TIMER_FRAMES;
    m_current_state_id = STATE_TALK;
    return 1;
}

int daPgMthr_c::state_talk_update()
{
    switch (m_talk_step) {
        case 0:
            if (md_cc_ac_c.hit_flags & HIT_TOUCH) {
                if (m_player->start_talk(*this, 1)) {
                    m_talk_step++;
                }
            } else {
                change_state(STATE_STAND);
            }
            break;
        case TALK_STEP_TURN_AND_SPEAK:
            if (approach_linear(m_angle.y, vec3_horz_angle(&m_pos, &m_player->m_pos), PG_MTHR_TURN_RATE)) {
                matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x, m_pos.y, m_pos.z);
                matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle.y);
                matrix4_x3_apply_in_place_to_translation(
                        &g_scratch_mtx, 0, FX32_CONST(768), -FX32_CONST(1152)
                );
                {
                    FxVec3 mouth;
                    mouth.x = g_scratch_mtx.t.x;
                    mouth.y = g_scratch_mtx.t.y;
                    mouth.z = g_scratch_mtx.t.z;
                    if (m_player->show_message(*this, mMessageId, &mouth, 0, 0)) {
                        play_bank3_sound_at(NCS_SE_SCT_LPN_VOICE, &m_cam_space_pos);
                        m_talk_step++;
                    }
                }
            }
            break;
        case TALK_STEP_WAIT_END:
            if (m_player->get_talk_state() == PLAYER_TALK_NONE) {
                if (mMessageId == MESSAGE_OWN_BABY) {
                    unsigned star_param;
                    unsigned char slot;
                    m_gave_star = 1;
                    slot = (unsigned char)(create_param & PG_MTHR_SLOT_PARAM_MASK);
                    star_param = slot | PG_MTHR_STAR_PARAM_NO_MARKER;
                    dActor_c::spawn(ACTOR_POWER_STAR_ID, star_param, m_pos, 0, m_area_id, -1);
                }
                m_player->drop_actor();
                m_talk_step++;
            }
            break;
        case TALK_STEP_COOLDOWN:
            if (!dec_if_above0_byte(&m_talk_timer))
                change_state(STATE_STAND);
            break;
    }
    turn_head_toward((char*)m_player);
    if (m_gave_star == 0 && m_holding_baby == 0) {
        unsigned frame = ((unsigned)m_anm_model.curr_frame << 4) >> 0x10;
        if (frame == PG_MTHR_CRY_FRAME_A || frame == PG_MTHR_CRY_FRAME_B)
            play_bank3_sound_at(NCS_SE_SCT_LPN_VOICE, &m_cam_space_pos);
    }
    return 1;
}

int daPgMthr_c::state_follow_enter()
{
    if (m_player == 0 && m_gave_star == 0)
        change_state(STATE_STAND);
    m_horz_speed = FX32_CONST(5);
    m_anm_model.set_anim((BCAFile*)g_penguin_walk_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_ONE;
    m_texture_sequence.set_file(
            *(BTPFile*)g_penguin_angry_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
    );
    m_current_state_id = STATE_FOLLOW;
    return 1;
}

int daPgMthr_c::state_follow_update()
{
    approach_linear(m_angle.y, vec3_horz_angle(&m_pos, &m_player->m_pos), PG_MTHR_TURN_RATE);
    m_prev_angle.y = m_angle.y;
    update_pos(&md_cc_ac_c);
    update_floor_and_walls(&m_with_mesh_clsn);
    turn_head_toward((char*)m_player);
    unsigned int frame = ((unsigned int)m_anm_model.curr_frame << 4) >> 0x10;
    if (frame == PG_MTHR_FOOT_FRAME_A || frame == PG_MTHR_FOOT_FRAME_B)
        play_bank3_sound_at(NCS_SE_SCT_LPN_WALK, &m_cam_space_pos);
    int holding;
    if (m_player->create_param == YOSHI_CHARACTER)
        holding = (m_player->m_obj_in_mouth != 0);
    else
        holding = (m_player->m_held_obj != 0);
    if (holding == 0 || vec3_dist(&m_home_pos, &m_player->m_pos) > HOME_RANGE) {
        m_player = 0;
        change_state(STATE_STAND);
    }
    return 1;
}

void daPgMthr_c::update_model_and_shadow()
{
    matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = m_pos.y >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;
    drop_shadow_rad_height(
            m_shadow_model, m_anm_model.mat4x3, FX32_CONST(320), FX32_CONST(80), PG_MTHR_SHADOW_ALPHA
    );
    if (m_look_ang_x != 0 || m_look_ang_y != 0) {
        Mat4x3* bone = &m_anm_model.data.transforms[LOOK_BONE];
        g_scratch_mtx = *bone;
        matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_look_ang_y);
        matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_look_ang_x);
        m_anm_model.data.transforms[LOOK_BONE] = g_scratch_mtx;
    }
}

void daPgMthr_c::update_floor_and_walls(dBgCh_Actr* w)
{
    d_bg_ch_actr_update_discrete_no_lava_veneer(w);
    if (w->is_on_ground() != 0) {
        FxVec3 n;
        dBgPi* floor = w->get_floor_result();
        floor->surface.copy_normal_to(n);
        if (n.y != 0) {
            int s = FX_MUL(n.x, m_speed.x) + FX_MUL(n.z, m_speed.z);
            m_speed.y = -(FX_Div(s, n.y) + FX32_CONST(8));
        }
    }
    if (w->is_on_wall() != 0) {
        dBgPi wall(*w->get_wall_result());
        FxVec3 wn;
        wall.surface.copy_normal_to(wn);
    }
}

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

void daPgMthr_c::check_follow()
{
    daPly_c* p = closest_player();
    dActor_c* held;

    if (p == 0)
        return;
    if (vec3_dist(&m_home_pos, &p->m_pos) > HOME_RANGE)
        return;
    if (p->create_param == YOSHI_CHARACTER)
        held = (dActor_c*)p->m_obj_in_mouth;
    else
        held = (dActor_c*)p->m_held_obj;
    if (held == 0)
        return;
    {
        if (!is_actor_id(held, ACTOR_BABY_PENGUIN_ID))
            return;
    }
    if (held->create_param != BABY_IS_OWN)
        return;
    m_player = p;
    change_state(STATE_FOLLOW);
}

void daPgMthr_c::turn_head_toward(char* b)
{
    dActor_c* who;
    fx32 dist;
    s16 horz_angle;
    s16 delta, vert;
    FxVec3 look_target;
    FxVec3 node_pos;
    Mat4x3* bone;
    fx32 tx, ty, tz;

    if (b == 0)
        return;
    who = (dActor_c*)b;

    dist = vec3_horz_dist(&m_pos, &who->m_pos);
    horz_angle = vec3_horz_angle(&m_pos, &who->m_pos);

    if (dist < LOOK_RANGE && angle_delta(horz_angle, m_angle.y) < DEG(28.125)) {
        tz = who->m_pos.z;
        ty = who->m_pos.y + FX32_CONST(1600);
        tx = who->m_pos.x;
        look_target.x = tx;
        look_target.z = tz;
        look_target.y = ty;
        bone = &m_anm_model.data.transforms[LOOK_BONE];
        node_pos.x = bone->t.x;
        node_pos.y = bone->t.y;
        node_pos.z = bone->t.z;
        vert = vec3_vert_angle(&node_pos, &look_target);
        delta = horz_angle - m_angle.y;
    } else {
        vert = 0;
        delta = 0;
    }

    approach_linear(m_look_ang_y, delta, PG_MTHR_LOOK_RATE);
    approach_linear(m_look_ang_x, vert, PG_MTHR_LOOK_RATE);
}

void daPgMthr_c::begin_talk(daPly_c* who, dActor_c* held)
{
    if (held && is_actor_id(held, ACTOR_BABY_PENGUIN_ID) && held->create_param == BABY_IS_OTHER) {
        m_player = who;
        mMessageId = MESSAGE_OTHER_BABY;
        m_holding_baby = 1;
        change_state(STATE_TALK);
        return;
    }
    if (m_gave_star)
        return;
    if (held && is_actor_id(held, ACTOR_BABY_PENGUIN_ID) && held->create_param == BABY_IS_OWN) {
        mMessageId = MESSAGE_OWN_BABY;
    } else {
        if (m_holding_baby)
            return;
        mMessageId = MESSAGE_NO_BABY;
    }
    m_player = who;
    change_state(STATE_TALK);
}

daPly_c* daPgMthr_c::find_new_toucher()
{
    daPly_c* new_toucher = 0;
    if (md_cc_ac_c.hit_flags & HIT_TOUCH) {
        struct dActor_c* a = dActor_c::find_with_id(md_cc_ac_c.other_owner);
        if (a) {
            if (is_actor_id(a, ACTOR_PLAYER)) {
                if (a != m_last_player)
                    new_toucher = static_cast<daPly_c*>(a);
                m_last_player = a;
            }
        }
    } else {
        m_last_player = new_toucher;
    }
    return new_toucher;
}

ModelFileRef g_pg_mthr_penguin_model_file(ASSET_PENGUIN_BMD);
AnimationFileRef g_penguin_wait1_animation_file(ASSET_PENGUIN_WAIT1_BCA);
AnimationFileRef g_penguin_walk_animation_file(ASSET_PENGUIN_WALK_BCA);
TexPatternFileRef g_penguin_angry_texture_sequence_file(ASSET_PENGUIN_ANGRY_BTP);
TexPatternFileRef g_penguin_wait1_texture_sequence_file(ASSET_PENGUIN_WAIT1_BTP);

PgMthrState s_pg_mthr_states[3] = {
    { &daPgMthr_c::state_stand_enter, &daPgMthr_c::state_stand_update },
    { &daPgMthr_c::state_talk_enter, &daPgMthr_c::state_talk_update },
    { &daPgMthr_c::state_follow_enter, &daPgMthr_c::state_follow_update },
};
