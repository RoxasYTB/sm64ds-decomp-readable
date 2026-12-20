enum DaHanachanCAssetId {
    ASSET_HANACHAN_BODY01_BMD = 0x0302,
    ASSET_HANACHAN_BODY01_BTP = 0x0303,
    ASSET_HANACHAN_BODY01_DAMAGE_BCA = 0x0304,
    ASSET_HANACHAN_BODY01_WAIT_BCA = 0x0305,
    ASSET_HANACHAN_BODY01_WALK_BCA = 0x0306,
    ASSET_HANACHAN_BODY01_WALK_END_BCA = 0x0307,
    ASSET_HANACHAN_BODY01_WALK_START_BCA = 0x0308,
    ASSET_HANACHAN_BODY02_BMD = 0x0309,
    ASSET_HANACHAN_BODY02_BTP = 0x030a,
    ASSET_HANACHAN_BODY02_DAMAGE_BCA = 0x030b,
    ASSET_HANACHAN_BODY02_WAIT_BCA = 0x030c,
    ASSET_HANACHAN_BODY02_WALK_BCA = 0x030d,
    ASSET_HANACHAN_BODY02_WALK_END_BCA = 0x030e,
    ASSET_HANACHAN_BODY02_WALK_START_BCA = 0x030f,
    ASSET_HANACHAN_BODY03_BMD = 0x0310,
    ASSET_HANACHAN_BODY03_BTP = 0x0311,
    ASSET_HANACHAN_BODY03_DAMAGE_BCA = 0x0312,
    ASSET_HANACHAN_BODY03_WAIT_BCA = 0x0313,
    ASSET_HANACHAN_BODY03_WALK_BCA = 0x0314,
    ASSET_HANACHAN_BODY03_WALK_END_BCA = 0x0315,
    ASSET_HANACHAN_BODY03_WALK_START_BCA = 0x0316,
    ASSET_HANACHAN_BODY04_BMD = 0x0317,
    ASSET_HANACHAN_BODY04_BTP = 0x0318,
    ASSET_HANACHAN_BODY04_DAMAGE_BCA = 0x0319,
    ASSET_HANACHAN_BODY04_WAIT_BCA = 0x031a,
    ASSET_HANACHAN_BODY04_WALK_BCA = 0x031b,
    ASSET_HANACHAN_BODY04_WALK_END_BCA = 0x031c,
    ASSET_HANACHAN_BODY04_WALK_START_BCA = 0x031d,
    ASSET_HANACHAN_HEAD_BMD = 0x031e,
    ASSET_HANACHAN_HEAD_BTP = 0x031f,
    ASSET_HANACHAN_HEAD_DAMAGE_BCA = 0x0320,
    ASSET_HANACHAN_HEAD_WAIT_BCA = 0x0321,
    ASSET_HANACHAN_HEAD_WALK_BCA = 0x0322,
    ASSET_HANACHAN_HEAD_WALK_END_BCA = 0x0323,
    ASSET_HANACHAN_HEAD_WALK_START_BCA = 0x0324
};

#pragma defer_codegen off

#include "game/actors/boss/wiggler.h"
#include "game/game_common.h"
#include "game/player/player_decls.h"
#include "game/camera/camera.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "engine/collision/terrain_query_ground.h"
#include "menu/message/message_screen.h"
#include "engine/math/vector3_s16.h"
#include "nitro/fx/fx_types.h"
#include "audio/sound_player.h"
#include "engine/math/approach.h"
#include "engine/particle/particle_engine.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "game/stage/course_overlay.h"
#include "game/actor/spawn_params.h"
#include "engine/collision/surface_params.h"
#include "audio/sound_ids.h"
#include "game/player/player_dialog_ids.h"

#define STATE_DEMOWAIT 0
#define STATE_DEMOCALL 1
#define STATE_MOVE_STOP 2
#define STATE_MOVE_START 3
#define STATE_MOVE 4
#define STATE_DAMAGE 5
#define STATE_DAMAGETALK 6
#define STATE_DEAD 7
#define STATE_DAMAGE_STOP 8
#define STATE_DAMAGE_WAIT 9
#define STATE_DAMAGE_START 10

#define HANA_NUM_SEGMENTS 5
#define HANA_FIRST_STAGGERED_SEGMENT 2
#define HANA_RUNNING_HEALTH 2
#define HANA_MAX_HEALTH 4
#define HANA_FINAL_STAGE_HITS 3
#define HANA_SEGMENT_STAGGER_FRAMES 3
#define HANA_STAGGER_TIMER_CAP 13
#define HANA_DAMAGE_WAIT_FRAMES 90
#define HANA_DEATH_STEP_FRAMES 5
#define HANA_DEFEATED_MOVE_FRAMES 150
#define HANA_STAR_MARKER_TYPE 2
#define HANA_STAR_SPAWN_HOW 4
#define HANA_TURN_FRAMES_PER_HIT 30
#define HANA_TURN_TIMER_LIMIT 64
#define HANA_TURN_RATE_PER_SPEED 0x1e
#define HANA_ACTOR_PLAYER 0xbf
#define HANA_BOUNCE_FRAMES 30
#define HANA_WALK_STEP_FRAME 6
#define HANA_DOWN_SOUND_FRAME 0xf
#define HANA_FIRST_WALK_PHASE 0xc
#define HANA_CYL_HIT_MASK 0x26FE0

extern daHanachan_c::MachineState s_hanachan_states[];

extern "C" {
extern AnimationFileRef* const s_segment_walk_start_anims[];
extern AnimationFileRef* const s_segment_walk_end_anims[];
extern AnimationFileRef* const s_segment_wait_anims[];
extern const int s_segment_spacing[];
extern const short s_talk_message_ids[];
extern AnimationFileRef* const s_segment_damage_anims[];
extern int s_walk_speed_by_index[];
extern ModelFileRef* const s_segment_model_files[];
extern TexPatternFileRef* const s_segment_tex_seq_files[];
extern AnimationFileRef* const s_segment_walk_anims[];
extern unsigned char s_demo_wait_time_by_health[];
extern const s32 s_segment_clip_radius[];
extern int camera_ease_out_toward(void* camera, void* out, void* target);
extern const u32 s_segment_particle_ids[];
extern dCamera_c* g_camera;
}

daHanachan_c::~daHanachan_c()
{ }

void daHanachan_c::state_damage_start_main()
{
    int i;

    for (i = HANA_FIRST_STAGGERED_SEGMENT; i < HANA_NUM_SEGMENTS; i++) {
        if (m_state_timer == (i - 1) * HANA_SEGMENT_STAGGER_FRAMES)
            m_anm_models[i].set_anim(
                    (BCAFile*)s_segment_walk_start_anims[i]->file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
            );
    }
    {
        int idx;
        for (idx = 0; idx < HANA_NUM_SEGMENTS; idx++) {
            if (m_anm_models[idx].finished())
                m_anm_models[idx].set_anim(
                        (BCAFile*)s_segment_walk_anims[idx]->file_ptr, ANIM_LOOP, FX32_ONE, 0
                );
        }
    }
    {
        int flag;
        int i;
        flag = 1;
        for (i = 0; i < HANA_NUM_SEGMENTS; i++) {
            if (m_anm_models[i].file != s_segment_walk_anims[i]->file_ptr)
                flag = 0;
        }
        if (flag == 1)
            set_state(STATE_MOVE);
    }
    m_state_timer++;
    if (m_state_timer > HANA_STAGGER_TIMER_CAP - 1)
        m_state_timer = HANA_STAGGER_TIMER_CAP;
}

void daHanachan_c::state_damage_start_init()
{
    m_state_timer = 0;
    m_anm_models[0].set_anim((BCAFile*)s_segment_walk_start_anims[0]->file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    m_anm_models[1].set_anim((BCAFile*)s_segment_walk_start_anims[1]->file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
}

void daHanachan_c::state_damage_wait_main()
{
    if (dec_if_above0_byte(&m_state_timer))
        return;
    set_state(STATE_DAMAGE_START);
}

void daHanachan_c::state_damage_wait_init()
{
    m_state_timer = HANA_DAMAGE_WAIT_FRAMES;
}

void daHanachan_c::state_damage_stop_main()
{
    int i;

    approach_linear(m_horz_speed, 0, FX32_ONE);

    for (i = HANA_FIRST_STAGGERED_SEGMENT; i < HANA_NUM_SEGMENTS; i++) {
        if (m_state_timer == (i - 1) * HANA_SEGMENT_STAGGER_FRAMES)
            m_anm_models[i].set_anim(
                    (BCAFile*)s_segment_walk_end_anims[i]->file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
            );
    }

    if (m_anm_models[HANA_NUM_SEGMENTS - 1].finished()) {
        int i;
        for (i = 0; i < HANA_NUM_SEGMENTS; i++)
            m_anm_models[i].set_anim((BCAFile*)s_segment_wait_anims[i]->file_ptr, ANIM_LOOP, FX32_ONE, 0);
    }

    {
        int flag;
        int i;
        flag = 1;
        for (i = 0; i < HANA_NUM_SEGMENTS; i++) {
            if (m_anm_models[i].file != s_segment_wait_anims[i]->file_ptr)
                flag = 0;
        }
        if (flag == 1)
            set_state(STATE_DAMAGE_WAIT);
    }

    m_state_timer++;
    if (m_state_timer > HANA_STAGGER_TIMER_CAP - 1)
        m_state_timer = HANA_STAGGER_TIMER_CAP;
}

void daHanachan_c::state_damage_stop_init()
{
    m_state_timer = 0;
    m_anm_models[0].set_anim((BCAFile*)s_segment_walk_end_anims[0]->file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    m_anm_models[1].set_anim((BCAFile*)s_segment_walk_end_anims[1]->file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
}

void daHanachan_c::state_dead_main()
{
    FxVec3 star_pos;
    FxVec3 v;
    int a, b;
    int i;

    if (dec_if_above0_byte(&m_state_timer) == 0) {
        unsigned int idx = m_death_segment;
        if (idx < HANA_NUM_SEGMENTS) {
            FxVec3* vp = &m_segment_pos[idx];
            v.x = vp->x;
            v.y = vp->y;
            v.z = vp->z;
            poof_dust_at(v);
            m_death_segment++;
            m_state_timer = HANA_DEATH_STEP_FRAMES;
        }
    }

    for (i = 0; i < HANA_NUM_SEGMENTS; i++) {
        if (i > m_death_segment)
            break;
        m_segment_scale[i].z = m_segment_scale[i].x;
        m_segment_scale[i].y = m_segment_scale[i].z;
        a = approach_asymptotic_min_step(
                    &m_segment_spacing[i],
                    s_segment_spacing[i] >> 1,
                    FX32_CONST(0.5),
                    FX32_CONST(32),
                    FX32_CONST(0.125)
            ) & 0xff;
        b = approach_asymptotic_min_step(
                    &m_segment_scale[i].x, FX32_CONST(0.5), FX32_CONST(0.5), FX32_CONST(2), FX32_CONST(0.125)
            ) & 0xff;
    }

    if (a != 0)
        return;
    if (b != 0)
        return;

    if (m_death_delay < HANA_DEATH_STEP_FRAMES) {
        m_death_delay++;
        return;
    }

    {
        int px = m_pos.x;
        int pz = m_pos.z;
        int py = m_pos.y + FX32_CONST(100);
        star_pos.x = px;
        star_pos.y = py;
        star_pos.z = pz;
    }
    untrack_and_spawn_star((s8&)m_star_track_id, mStarID, m_pos, HANA_STAR_SPAWN_HOW);
    Audio::stop_loaded_music_layer3();
    set_state(STATE_MOVE_START);
}

void daHanachan_c::state_dead_init()
{
    m_death_delay = 0;
    m_death_segment = 0;
    m_defeated = 1;
    m_state_timer = HANA_DEATH_STEP_FRAMES;
    play_bank3_sound_at(NCS_SE_SCT_HNA_SMALL, &m_cam_space_pos);
}

void daHanachan_c::state_damage_talk_main()
{
    approach_linear(m_horz_speed, 0, FX32_ONE);
    if (m_player->get_talk_state() != PLAYER_TALK_HELD)
        return;
    if (m_health > 1) {
        set_state(STATE_MOVE_START);
        return;
    }
    set_state(STATE_DEAD);
}

void daHanachan_c::state_damage_talk_init()
{
    int i;
    for (i = 0; i < HANA_NUM_SEGMENTS; i++)
        m_anm_models[i].set_anim((BCAFile*)s_segment_wait_anims[i]->file_ptr, ANIM_LOOP, FX32_ONE, 0);
}

void daHanachan_c::state_damage_main()
{
    FxVec3 st;
    daPly_c* talk;

    approach_linear(m_horz_speed, 0, FX32_ONE);
    m_target_angle_y = horz_angle_to_c_player();

    talk = m_player;
    st.x = m_segment_pos[0].x;
    st.y = m_segment_pos[0].y;
    st.z = m_segment_pos[0].z;
    st.y = st.y + FX32_CONST(140);
    if (!talk->start_talk(*this, true))
        return;

    g_camera->hold_for_script();
    m_drive_camera = 1;

    approach_linear(m_player->m_angle.y, vec3_horz_angle(&m_segment_pos[0], &m_player->m_pos), DEG(1.406));

    (talk)->set_talk_look_target(&st);

    if (!m_anm_models[0].finished())
        return;

    {
        unsigned int idx = (HANA_MAX_HEALTH - m_health) & 0xff;
        if (idx >= HANA_MAX_HEALTH)
            idx = 0;
        if (!talk->show_message(*this, s_talk_message_ids[idx], &st, 1, 0))
            return;
    }

    play_bank3_sound_at(NCS_SE_SCT_HNA_MESSAGE, &m_cam_space_pos);
    set_state(STATE_DAMAGETALK);
}

void daHanachan_c::state_damage_init()
{
    m_particle = 0;
    for (int i = 0; i < HANA_NUM_SEGMENTS; i++) {
        m_anm_models[i].set_anim((BCAFile*)s_segment_damage_anims[i]->file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        md_cc_cs1[i].flags |= DCC_CHAR_PROJECTILE;
    }
    if (m_health > 1)
        m_health--;
}

static inline int level_random()
{
    return random_int_internal(&g_actor_rng.value);
}

void daHanachan_c::state_move_main()
{
    int len;
    int rnd;
    FxVec3 v;

    vec3_sub(&v, &m_pos, &m_home_pos);
    len = VEC_Mag(&v);

    if (m_defeated != 0 && m_falling == 0) {
        daPly_c* cp = closest_player();
        if (vec3_horz_dist(&m_pos, &cp->m_pos) < FX32_CONST(200)) {
            m_falling = 1;
            m_vert_accel = -FX32_CONST(1.0);
            m_terminal_velocity = -FX32_CONST(60);
            m_speed.y = 0;
        }
    }

    if (dec_if_above0_byte(&m_state_timer) == 0) {
        rnd = level_random();
        {
            unsigned char health = m_health;
            unsigned int bits;
            if (health <= HANA_MAX_HEALTH - 1 || (((bits = (unsigned int)rnd >> 0x1b)) & 1) == 0) {
                m_target_angle_y = horz_angle_to_c_player();
            } else {
                m_target_angle_y = ((bits & 0xf) << 0xc);
            }
        }
        m_state_timer = ((unsigned int)(rnd + 0x1e) >> 0x1b);
        m_state_timer = (m_state_timer - (HANA_MAX_HEALTH - m_health) * HANA_TURN_FRAMES_PER_HIT);
        if (m_state_timer >= HANA_TURN_TIMER_LIMIT)
            m_state_timer = 0;
    }

    if (m_with_mesh_clsn.is_on_wall() != 0 || len > FX32_CONST(1500)) {
        rnd = level_random();
        m_target_angle_y = vec3_horz_angle(&m_pos, &m_home_pos);
        m_state_timer = ((unsigned int)(rnd + 0x1e) >> 0x1b);
        m_state_timer = (m_state_timer - (HANA_MAX_HEALTH - m_health) * HANA_TURN_FRAMES_PER_HIT);
        if (m_state_timer >= HANA_TURN_TIMER_LIMIT)
            m_state_timer = 0;
    }

    {
        unsigned int idx = ((HANA_MAX_HEALTH - m_health) & 0xff);
        if (idx >= HANA_MAX_HEALTH)
            idx = 0;
        approach_linear(m_horz_speed, s_walk_speed_by_index[idx], FX32_ONE);
    }

    if (m_defeated != 0)
        return;
    handle_player_hits();
}

void daHanachan_c::state_move_init()
{
    m_player = 0;
    if (m_defeated != 0)
        m_state_timer = HANA_DEFEATED_MOVE_FRAMES;
}

void daHanachan_c::state_move_start_main()
{
    int i;
    unsigned health;
    daPly_c* player;

    for (i = HANA_FIRST_STAGGERED_SEGMENT; i < HANA_NUM_SEGMENTS; i++) {
        if (m_state_timer == (i - 1) * HANA_SEGMENT_STAGGER_FRAMES)
            m_anm_models[i].set_anim(
                    (BCAFile*)s_segment_walk_start_anims[i]->file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
            );
    }

    {
        int idx;
        for (idx = 0; idx < HANA_NUM_SEGMENTS; idx++) {
            if (m_anm_models[idx].finished())
                m_anm_models[idx].set_anim(
                        (BCAFile*)s_segment_walk_anims[idx]->file_ptr, ANIM_LOOP, FX32_ONE, 0
                );
        }
    }

    player = m_player;
    {
        int flag;
        int i;
        flag = 1;
        for (i = 0; i < HANA_NUM_SEGMENTS; i++) {
            if (m_anm_models[i].file != s_segment_walk_anims[i]->file_ptr)
                flag = 0;
        }
        if (flag == 1) {
            if (player->has_finished_talking()) {
                health = m_health;
                if (health < HANA_MAX_HEALTH) {
                    if (health > 1) {
                        m_speed.y = FX32_CONST(65) - (((health - 2) * 10) << 12);
                        m_vert_accel = -FX32_CONST(4);
                    }
                }
                g_camera->m_flags &= ~CAMERA_FLAG_SCRIPT_HOLD;
                m_drive_camera = 0;
                set_state(STATE_MOVE);
            }
        }
    }

    m_state_timer++;
    if (m_state_timer > HANA_STAGGER_TIMER_CAP - 1)
        m_state_timer = HANA_STAGGER_TIMER_CAP;
}

void daHanachan_c::state_move_start_init()
{
    int i;
    for (i = 0; i < HANA_NUM_SEGMENTS; i++)
        md_cc_cs1[i].flags &= ~DCC_CHAR_PROJECTILE;
    m_state_timer = 0;
    m_anm_models[0].set_anim((BCAFile*)s_segment_walk_start_anims[0]->file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    m_anm_models[1].set_anim((BCAFile*)s_segment_walk_start_anims[1]->file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
}

void daHanachan_c::state_move_stop_main()
{
    int i;
    daPly_c* player;

    approach_linear(m_horz_speed, 0, FX32_ONE);

    if (m_state_timer == 0) {
        m_anm_models[0].set_anim(
                (BCAFile*)s_segment_walk_end_anims[0]->file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
        );
        m_anm_models[1].set_anim(
                (BCAFile*)s_segment_walk_end_anims[1]->file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
        );
    }

    for (i = HANA_FIRST_STAGGERED_SEGMENT; i < HANA_NUM_SEGMENTS; i++) {
        if (m_state_timer == (i - 1) * HANA_SEGMENT_STAGGER_FRAMES)
            m_anm_models[i].set_anim(
                    (BCAFile*)s_segment_walk_end_anims[i]->file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
            );
    }

    if (m_anm_models[HANA_NUM_SEGMENTS - 1].finished()) {
        int i;
        for (i = 0; i < HANA_NUM_SEGMENTS; i++)
            m_anm_models[i].set_anim((BCAFile*)s_segment_wait_anims[i]->file_ptr, ANIM_LOOP, FX32_ONE, 0);
    }

    player = m_player;

    {
        int flag;
        int i;
        flag = 1;
        for (i = 0; i < HANA_NUM_SEGMENTS; i++) {
            if (m_anm_models[i].file != s_segment_wait_anims[i]->file_ptr)
                flag = 0;
        }
        if (flag == 1) {
            if (player->get_talk_state() == PLAYER_TALK_HELD) {
                Audio::load_and_set_music_layer3(NCS_BGM_BOSS);
                DialogMessage::end_talk();
                set_state(STATE_MOVE_START);
            }
        }
    }

    m_state_timer++;
    if (m_state_timer > HANA_STAGGER_TIMER_CAP - 1)
        m_state_timer = HANA_STAGGER_TIMER_CAP;
}

void daHanachan_c::state_move_stop_init()
{
    m_state_timer = 0;
    m_intro_done = 1;
}

void daHanachan_c::state_demo_call_main()
{
    FxVec3 v;
    daPly_c* player = m_player;
    v.x = m_segment_pos[0].x;
    v.y = m_segment_pos[0].y;
    v.z = m_segment_pos[0].z;
    v.y = v.y + FX32_CONST(40);
    if (player->show_message(*this, s_talk_message_ids[0], &v, 1, 0) == 0)
        return;
    DialogMessage::prepare_talk();
    g_camera->hold_for_script();
    m_drive_camera = 1;
    play_bank3_sound_at(NCS_SE_SCT_HNA_MESSAGE, &m_cam_space_pos);
    set_state(STATE_MOVE_STOP);
}

void daHanachan_c::state_demo_call_init()
{
    m_player = closest_player();
}

void daHanachan_c::state_demo_wait_main()
{
    FxVec3 v;
    int len;
    daPly_c* player;

    vec3_sub(&v, &m_pos, &m_home_pos);
    len = VEC_Mag(&v);
    player = closest_player();
    if (player->m_pos.y > m_pos.y + FX32_CONST(300)) {
        set_state(STATE_DEMOCALL);
        return;
    }

    if (dec_if_above0_byte(&m_state_timer) == 0) {
        int r = (unsigned)level_random() >> 0x1b;
        if (r & 1) {
            m_target_angle_y = ((r & 0xf) << 0xc);
        } else {
            m_target_angle_y = horz_angle_to_c_player();
        }
        m_state_timer = s_demo_wait_time_by_health[m_health];
    }

    if (m_with_mesh_clsn.is_on_wall() || len > FX32_CONST(1500)) {
        m_target_angle_y = vec3_horz_angle(&m_pos, &m_home_pos);
        m_state_timer = s_demo_wait_time_by_health[m_health];
    }
    approach_linear(m_horz_speed, s_walk_speed_by_index[0], FX32_ONE);
}

void daHanachan_c::state_demo_wait_init()
{
    int seg;
    FxVec3 in;
    FxVec3 out;
    FxVec3 sum;

    m_player = 0;
    m_horz_speed = s_walk_speed_by_index[0];
    for (seg = 0; seg < HANA_NUM_SEGMENTS; seg++) {
        if (seg == 0) {
            m_segment_pos[seg].x = m_pos.x;
            m_segment_pos[seg].y = m_pos.y;
            m_segment_pos[seg].z = m_pos.z;
            m_segment_rot[seg].y = horz_angle_to_c_player();
            m_prev_angle.y = m_segment_rot[seg].y;
        } else {
            in.z = -m_segment_spacing[seg];
            in.x = 0;
            in.y = 0;
            out.x = 0;
            out.y = 0;
            out.z = 0;
            matrix4_x3_from_rotation_y(&g_scratch_mtx, (short)(m_segment_rot[0].y + DEG(2.812)));
            MTX_MultVec43(&in, &g_scratch_mtx, &out);
            vec3_add(&sum, &m_segment_pos[seg - 1], &out);
            m_segment_pos[seg].x = sum.x;
            m_segment_pos[seg].y = sum.y;
            m_segment_pos[seg].z = sum.z;
            m_segment_rot[seg].y = m_segment_rot[seg - 1].y;
        }
    }
}

void daHanachan_c::set_state(int state)
{
    m_state = state;
    (this->*s_hanachan_states[m_state].m_init)();
}

void daHanachan_c::exec_state()
{
    (this->*s_hanachan_states[m_state].m_main)();
}

int daHanachan_c::is_stomped_by(dCcAcPos_c* cyl, dActor_c* actor)
{
    FxVec3 push = cyl->pushback;
    if (actor->m_speed.y < 0 && push.y < 0 && push.y > actor->m_speed.y)
        return 1;
    return 0;
}

void daHanachan_c::handle_player_hits()
{
    int i;
    dActor_c* a;
    dCcAcPos_c* cyl;
    FxVec3 player_pos;
    FxVec3 v;
    FxVec3 hv;

    cyl = &md_cc_cs1[0];
    for (i = 0; i < HANA_NUM_SEGMENTS; i++, cyl++) {
        unsigned int id;
        int isPlayer;
        u16 type;
        FxVec3* src;
        id = md_cc_cs1[i].other_owner;
        if (id == 0)
            continue;
        a = dActor_c::find_with_id(id);
        if (a == 0)
            continue;
        type = a->actor_id_value;
        isPlayer = type == HANA_ACTOR_PLAYER;
        if (isPlayer == 0)
            continue;
        src = &a->m_pos;
        player_pos = *src;
        if (is_stomped_by(cyl, a) != 0) {
            ((daPly_c*)a)->bounce_off(FX32_CONST(40));
            play_bank3_sound_at(NCS_SE_SCT_HNA_DAMAGE, &m_cam_space_pos);
            if ((unsigned int)i > 1) {
                m_segment_bounce_timer[i] = HANA_BOUNCE_FRAMES;
                return;
            }
            m_segment_bounce_timer[0] = HANA_BOUNCE_FRAMES;
            m_player = (daPly_c*)a;
            set_state(STATE_DAMAGE);
            return;
        }
        if (i == 0) {
            v = m_pos;
            ((daPly_c*)a)->hurt(v, 2, FX32_CONST(12), 1, 0, 1);
            set_state(STATE_DAMAGE_STOP);
        }
    }
    {
        int j;
        for (j = 0; j < HANA_NUM_SEGMENTS; j++) {
            unsigned int id;
            int isPlayer;
            u16 type;
            id = md_cc_cs2[j].other_owner;
            if (id == 0)
                continue;
            a = dActor_c::find_with_id(id);
            if (a == 0)
                continue;
            type = a->actor_id_value;
            isPlayer = type == HANA_ACTOR_PLAYER;
            if (isPlayer == 0)
                continue;
            hv = m_pos;
            ((daPly_c*)a)->hurt(hv, 0, FX32_CONST(5), 1, 0, 1);
        }
    }
}

void daHanachan_c::update_segments()
{
    FxVec3 diff;
    FxVec3 cast_pos;
    FxVec3 sum;

    for (int seg = 1; seg < HANA_NUM_SEGMENTS; seg++) {
        FxVec3* cur = &m_segment_pos[seg];
        vec3_sub(&diff, cur, &m_segment_pos[seg - 1]);
        if (normalize_vec3_if_non_zero(&diff) != 0) {
            vec3_mul_scalar_in_place(&diff, m_segment_spacing[seg]);
        }
        FxVec3* prev = &m_segment_pos[seg - 1];
        m_segment_rot[seg].y = vec3_horz_angle(cur, prev);
        vec3_add(&sum, prev, &diff);

        m_segment_pos[seg] = sum;
        md_cc_cs1[seg].pos = m_segment_pos[seg];
        md_cc_cs2[seg].pos = m_segment_pos[seg];

        if (m_falling == 0) {
            dBgCh_Gnd ray;
            cast_pos = m_segment_pos[seg];
            cast_pos.y += FX32_CONST(60);
            ray.set_obj_and_pos(cast_pos, 0);
            if (ray.detect_clsn() != 0) {
                if (m_segment_pos[seg].y <= ray.clsn_y)
                    m_segment_pos[seg].y = ray.clsn_y;
            }
        }
    }
}

void daHanachan_c::update_segment_models()
{
    int i;
    for (i = 0; i < HANA_NUM_SEGMENTS; i++) {
        dExtAnmModel_c* model = &m_anm_models[i];
        matrix4_x3_from_rotation_y(&model->mat4x3, m_segment_rot[i].y);
        m_anm_models[i].mat4x3.t.x = m_segment_pos[i].x >> 3;
        m_anm_models[i].mat4x3.t.y = m_segment_pos[i].y >> 3;
        m_anm_models[i].mat4x3.t.z = m_segment_pos[i].z >> 3;
    }
}

int daHanachan_c::cleanup_resources()
{
    int i;
    for (i = 0; i < HANA_NUM_SEGMENTS; i++) {
        s_segment_model_files[i]->release();
        s_segment_tex_seq_files[i]->release();
        s_segment_wait_anims[i]->release();
        s_segment_walk_anims[i]->release();
        s_segment_walk_start_anims[i]->release();
        s_segment_walk_end_anims[i]->release();
        s_segment_damage_anims[i]->release();
    }
    return 1;
}

int daHanachan_c::render()
{
    for (int i = 0; i < HANA_NUM_SEGMENTS; i++) {
        dExtAnmModel_c& model = m_anm_models[i];
        m_texture_sequences[i].refresh_frame(model.data);
        model.render(&m_segment_scale[i]);
    }
    return 1;
}

int daHanachan_c::behavior()
{
    AnimationFileRef* anim_file;
    s32 i;
    FxVec3 head;
    FxVec3 part;
    FxVec3 cam_a;
    FxVec3 cam_b;
    FxVec3 scratch;
    FxVec3 t0;
    FxVec3 t1;

    if (m_falling != 0) {
        if (m_home_pos.y + m_pos.y < -FX32_CONST(500))
            mark_for_destruction();
    }

    exec_state();

    if (m_speed.y <= 0) {
        approach_linear(
                m_segment_rot[0].y, m_target_angle_y, ((m_horz_speed / 0x1000) * HANA_TURN_RATE_PER_SPEED)
        );
    }

    if (m_with_mesh_clsn.just_hit_ground() != 0) {
        m_vert_accel = -FX32_CONST(1.0);
        landing_dust(true);
    }

    if (m_anm_models[0].file == s_segment_walk_start_anims[0]->file_ptr
        || m_anm_models[0].file == s_segment_walk_anims[0]->file_ptr
        || m_anm_models[0].file == s_segment_walk_end_anims[0]->file_ptr) {
        if (m_with_mesh_clsn.is_on_ground() != 0) {
            if ((((u32)m_anm_models[0].curr_frame << 4) >> 16) == HANA_WALK_STEP_FRAME) {
                if (m_health == HANA_RUNNING_HEALTH)
                    play_bank3_sound_at(NCS_SE_SCT_HNA_WALK, &m_cam_space_pos);
                else
                    play_bank3_sound_at(NCS_SE_SCT_HNA_SLOWWALK, &m_cam_space_pos);
            }
            if (m_health == HANA_RUNNING_HEALTH) {
                ParticleFx::running_sliding_dust_at(m_pos.x, m_pos.y, m_pos.z);
            }
        }
    }

    anim_file = s_segment_damage_anims[0];
    if (m_anm_models[0].file == anim_file->file_ptr
        && (((u32)m_anm_models[0].curr_frame << 4) >> 16) == HANA_DOWN_SOUND_FRAME) {
        play_bank3_sound_at(NCS_SE_SCT_HNA_DOWN, &m_cam_space_pos);
    }

    for (i = 0; i < HANA_NUM_SEGMENTS; i++) {
        u16 n = HANA_MAX_HEALTH - m_health;
        bool ok;
        if (n >= HANA_FINAL_STAGE_HITS)
            n = 0;
        ok = false;
        if (n <= HANA_FINAL_STAGE_HITS - 1)
            ok = true;
        if (ok)
            m_texture_sequences[i].curr_frame = n << 12;

        if (m_falling == 0)
            m_anm_models[i].advance();

        if (m_defeated == 0) {
            if (dec_if_above0_byte(&m_segment_bounce_timer[i]) != 0) {
                m_segment_bounce_phase[i] += DEG(25.312);
                m_segment_scale[i].y = (FX_MUL(FX_CosIdx((u16)m_segment_bounce_phase[i] >> 4), FX32_CONST(3))
                                        + FX32_CONST(12.0))
                        / 10;
            } else {
                approach_linear(m_segment_scale[i].y, FX32_ONE, FX32_CONST(0.0999));
            }
        }
    }

    if (m_health == HANA_MAX_HEALTH) {
        if (m_intro_done != 0)
            m_texture_sequences[0].curr_frame = FX32_ONE;
        else
            m_texture_sequences[0].curr_frame = 0;
    }

    m_prev_angle.y = m_segment_rot[0].y;
    update_pos(0);

    if (m_falling == 0)
        update_wm_clsn(m_with_mesh_clsn, 0);

    m_segment_pos[0].x = m_pos.x;
    m_segment_pos[0].y = m_pos.y;
    m_segment_pos[0].z = m_pos.z;
    update_segments();

    m_segment_pos[0].y = m_segment_pos[1].y + FX32_ONE;
    head = m_segment_pos[0];
    head.x += FX_MUL(FX_SinIdx((u16)m_segment_rot[0].y >> 4), FX32_CONST(100));
    head.z += FX_MUL(FX_CosIdx((u16)m_segment_rot[0].y >> 4), FX32_CONST(100));
    md_cc_cs1[0].pos = head;
    md_cc_cs2[0].pos = head;

    if (m_anm_models[0].file != anim_file->file_ptr) {
        u32 n = (u8)(HANA_MAX_HEALTH - m_health);
        if (n < HANA_FINAL_STAGE_HITS) {
            part = m_segment_pos[0];
            part.x += FX_MUL(FX_SinIdx((u16)m_segment_rot[0].y >> 4), FX32_CONST(35));
            part.z += FX_MUL(FX_CosIdx((u16)m_segment_rot[0].y >> 4), FX32_CONST(35));
            if (n == 0)
                part.y += FX32_CONST(137);
            else
                part.y += FX32_CONST(185);
            if (m_intro_done != 0) {
                m_particle = (void*)ParticleFx::EffectSystem::New(
                        (u32)m_particle, s_segment_particle_ids[n], part.x, part.y, part.z, 0, 0
                );
            }
        }
    }

    update_segment_models();

    {
        int j;
        for (j = 0; j < HANA_NUM_SEGMENTS; j++) {
            md_cc_cs1[j].clear();
            md_cc_cs1[j].refresh_frame();
            md_cc_cs2[j].clear();
            md_cc_cs2[j].refresh_frame();
        }
    }

    if (m_drive_camera != 0) {
        dCamera_c* cam = g_camera;
        cam_a.x = 0;
        cam_a.y = FX32_CONST(128);
        cam_a.z = 0;
        cam_b.x = 0;
        cam_b.y = FX32_CONST(128);
        cam_b.z = FX32_CONST(500);
        scratch.x = 0;
        scratch.y = 0;
        scratch.z = 0;
        matrix4_x3_from_rotation_y(&g_scratch_mtx, m_segment_rot[0].y);
        MTX_MultVec43(&cam_a, &g_scratch_mtx, &scratch);
        vec3_add(&t0, &m_pos, &scratch);
        cam_a = t0;
        scratch.x = 0;
        scratch.y = 0;
        scratch.z = 0;
        MTX_MultVec43(&cam_b, &g_scratch_mtx, &scratch);
        vec3_add(&t1, &m_pos, &scratch);
        cam_b = t1;
        camera_ease_out_toward(cam, &cam->lookAt, &cam_a);
        camera_ease_out_toward(cam, &cam->pos, &cam_b);
    }

    return 1;
}

int daHanachan_c::init_resources()
{
    char* c = (char*)this;
    s32 i;
    dExtAnmModel_c* anim_row;
    dExtAnmTexPat_c* tex_seq;
    char* pos_row;
    char* rot_row;
    FxVec3* seg_pos;
    char* tex_row;
    dCcAcPos_c* cyl1;
    dCcAcPos_c* cyl2;
    ModelFileRef* model_file;
    AnimationFileRef* anim_file;
    TexPatternFileRef* tex_file;
    s32 prev;
    s32 radius;
    s32 one;
    s32 minus_one;
    s32 zero_a;
    s32 zero_b;
    s32 zero_c;
    s32 cyl1_height;
    s32 cyl1_flags;
    s32 cyl2_height;
    FxVec3 va;
    FxVec3 vb;
    FxVec3 out;
    s32 j;

    mStarID = create_param;
    if (mStarID == STAR_ID_NONE) {
        mStarID = 0;
    }
    m_star_track_id = track_star(mStarID, HANA_STAR_MARKER_TYPE);

    i = 0;
    cyl1 = &md_cc_cs1[0];
    cyl2 = &md_cc_cs2[0];
    cyl1_height = FX32_CONST(120);
    cyl1_flags = DCC_ENEMY;
    cyl2_height = FX32_CONST(50);
    one = 1;

    tex_row = c;
    pos_row = c;
    rot_row = c;
    anim_row = &m_anm_models[0];
    tex_seq = &m_texture_sequences[0];
    seg_pos = &m_segment_pos[0];
    minus_one = -1;
    zero_a = 0;
    zero_b = 0;
    zero_c = 0;
    do {
        m_segment_spacing[i] = s_segment_spacing[i];
        model_file = s_segment_model_files[i];
        dExtSimpleModel_c::load_file(*model_file);
        tex_file = s_segment_tex_seq_files[i];
        dExtAnmTexPat_c::load_file(*tex_file);
        anim_file = s_segment_wait_anims[i];
        dExtFrameCtrl_c::load_file(*anim_file);
        dExtFrameCtrl_c::load_file(*s_segment_walk_anims[i]);
        dExtFrameCtrl_c::load_file(*s_segment_walk_start_anims[i]);
        dExtFrameCtrl_c::load_file(*s_segment_walk_end_anims[i]);
        dExtFrameCtrl_c::load_file(*s_segment_damage_anims[i]);
        anim_row->set_file((BMDFile*)model_file->file_ptr, one, minus_one);
        (anim_row)->set_anim((BCAFile*)anim_file->file_ptr, zero_a, FX32_ONE, zero_a);
        dExtAnmTexPat_c::prepare(*(BMDFile*)model_file->file_ptr, *(BTPFile*)tex_file->file_ptr);
        tex_seq->set_file(*(BTPFile*)tex_file->file_ptr, zero_b, FX32_ONE, zero_b);
        ((daHanachan_c*)tex_row)->m_texture_sequences[0].speed = zero_c;
        if (i == 0) {
            ((daHanachan_c*)pos_row)->m_segment_pos[0].x = m_pos.x;
            ((daHanachan_c*)pos_row)->m_segment_pos[0].y = m_pos.y;
            ((daHanachan_c*)pos_row)->m_segment_pos[0].z = m_pos.z;
            ((daHanachan_c*)rot_row)->m_segment_rot[0].x = m_angle.x;
            ((daHanachan_c*)rot_row)->m_segment_rot[0].y = m_angle.y;
            ((daHanachan_c*)rot_row)->m_segment_rot[0].z = m_angle.z;
            m_prev_angle.y = ((daHanachan_c*)rot_row)->m_segment_rot[0].y;
        } else {
            va.z = 0 - m_segment_spacing[i];
            va.x = zero_c;
            va.y = zero_c;
            vb.x = zero_c;
            vb.y = zero_c;
            vb.z = zero_c;
            matrix4_x3_from_rotation_y(&g_scratch_mtx, m_segment_rot[0].y);
            MTX_MultVec43(&va, &g_scratch_mtx, &vb);
            prev = i - 1;
            vec3_add(&out, &m_segment_pos[prev], &vb);
            ((daHanachan_c*)pos_row)->m_segment_pos[0].x = out.x;
            ((daHanachan_c*)pos_row)->m_segment_pos[0].y = out.y;
            ((daHanachan_c*)pos_row)->m_segment_pos[0].z = out.z;
            ((daHanachan_c*)rot_row)->m_segment_rot[0].y
                    = ((daHanachan_c*)(c + prev * 6))->m_segment_rot[0].y;
        }
        ((daHanachan_c*)pos_row)->m_segment_scale[0].x = FX32_ONE;
        ((daHanachan_c*)pos_row)->m_segment_scale[0].y = FX32_ONE;
        ((daHanachan_c*)pos_row)->m_segment_scale[0].z = FX32_ONE;
        radius = s_segment_clip_radius[i];
        cyl1->init(this, *seg_pos, radius + FX32_CONST(10), cyl1_height, cyl1_flags, HANA_CYL_HIT_MASK);
        cyl2->init(this, *seg_pos, radius, cyl2_height, DCC_CHAR_PROJECTILE | DCC_ENEMY, HANA_CYL_HIT_MASK);
        tex_row += 0x14;
        anim_row++;
        cyl1++;
        tex_seq++;
        pos_row += 0xc;
        rot_row += 6;
        seg_pos++;
        cyl2++;
        i += 1;
    } while (i < HANA_NUM_SEGMENTS);

    m_vert_accel = -FX32_CONST(1.0);
    m_terminal_velocity = -FX32_CONST(100);
    m_anm_models[0].set_anim(
            (BCAFile*)s_segment_walk_anims[0]->file_ptr, ANIM_LOOP, FX32_ONE, HANA_FIRST_WALK_PHASE
    );
    for (j = 1; j < HANA_NUM_SEGMENTS; j++) {
        m_anm_models[j].set_anim(
                (BCAFile*)s_segment_walk_anims[j]->file_ptr,
                ANIM_LOOP,
                FX32_ONE,
                (s16)((HANA_NUM_SEGMENTS - j) * HANA_SEGMENT_STAGGER_FRAMES)
        );
    }

    set_state(STATE_DEMOWAIT);
    m_with_mesh_clsn.init(this, FX32_CONST(20), FX32_CONST(20), 0, 0);
    m_health = HANA_MAX_HEALTH;
    update_segment_models();
    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    return 1;
}

daHanachan_c* da_hanachan_c_class_init()
{
    return new daHanachan_c;
}

SpawnInfo<daHanachan_c> g_profile_hanachan = {
    da_hanachan_c_class_init, 0x00f8, 0x006a, 0x00000006, 0x00100000, 0x00800000, 0x01000000, 0x01000000
};

ModelFileRef g_hanachan_head_model_file(ASSET_HANACHAN_HEAD_BMD);
ModelFileRef g_hanachan_body01_model_file(ASSET_HANACHAN_BODY01_BMD);
ModelFileRef g_hanachan_body02_model_file(ASSET_HANACHAN_BODY02_BMD);
ModelFileRef g_hanachan_body03_model_file(ASSET_HANACHAN_BODY03_BMD);
ModelFileRef g_hanachan_body04_model_file(ASSET_HANACHAN_BODY04_BMD);
AnimationFileRef g_hanachan_head_walk_animation_file(ASSET_HANACHAN_HEAD_WALK_BCA);
AnimationFileRef g_hanachan_body01_walk_animation_file(ASSET_HANACHAN_BODY01_WALK_BCA);
AnimationFileRef g_hanachan_body02_walk_animation_file(ASSET_HANACHAN_BODY02_WALK_BCA);
AnimationFileRef g_hanachan_body03_walk_animation_file(ASSET_HANACHAN_BODY03_WALK_BCA);
AnimationFileRef g_hanachan_body04_walk_animation_file(ASSET_HANACHAN_BODY04_WALK_BCA);
AnimationFileRef g_hanachan_head_walk_start_animation_file(ASSET_HANACHAN_HEAD_WALK_START_BCA);
AnimationFileRef g_hanachan_body01_walk_start_animation_file(ASSET_HANACHAN_BODY01_WALK_START_BCA);
AnimationFileRef g_hanachan_body02_walk_start_animation_file(ASSET_HANACHAN_BODY02_WALK_START_BCA);
AnimationFileRef g_hanachan_body03_walk_start_animation_file(ASSET_HANACHAN_BODY03_WALK_START_BCA);
AnimationFileRef g_hanachan_body04_walk_start_animation_file(ASSET_HANACHAN_BODY04_WALK_START_BCA);
AnimationFileRef g_hanachan_head_walk_end_animation_file(ASSET_HANACHAN_HEAD_WALK_END_BCA);
AnimationFileRef g_hanachan_body01_walk_end_animation_file(ASSET_HANACHAN_BODY01_WALK_END_BCA);
AnimationFileRef g_hanachan_body02_walk_end_animation_file(ASSET_HANACHAN_BODY02_WALK_END_BCA);
AnimationFileRef g_hanachan_body03_walk_end_animation_file(ASSET_HANACHAN_BODY03_WALK_END_BCA);
AnimationFileRef g_hanachan_body04_walk_end_animation_file(ASSET_HANACHAN_BODY04_WALK_END_BCA);
AnimationFileRef g_hanachan_head_wait_animation_file(ASSET_HANACHAN_HEAD_WAIT_BCA);
AnimationFileRef g_hanachan_body01_wait_animation_file(ASSET_HANACHAN_BODY01_WAIT_BCA);
AnimationFileRef g_hanachan_body02_wait_animation_file(ASSET_HANACHAN_BODY02_WAIT_BCA);
AnimationFileRef g_hanachan_body03_wait_animation_file(ASSET_HANACHAN_BODY03_WAIT_BCA);
AnimationFileRef g_hanachan_body04_wait_animation_file(ASSET_HANACHAN_BODY04_WAIT_BCA);
AnimationFileRef g_hanachan_head_damage_animation_file(ASSET_HANACHAN_HEAD_DAMAGE_BCA);
AnimationFileRef g_hanachan_body01_damage_animation_file(ASSET_HANACHAN_BODY01_DAMAGE_BCA);
AnimationFileRef g_hanachan_body02_damage_animation_file(ASSET_HANACHAN_BODY02_DAMAGE_BCA);
AnimationFileRef g_hanachan_body03_damage_animation_file(ASSET_HANACHAN_BODY03_DAMAGE_BCA);
AnimationFileRef g_hanachan_body04_damage_animation_file(ASSET_HANACHAN_BODY04_DAMAGE_BCA);
TexPatternFileRef g_hanachan_head_texture_sequence_file(ASSET_HANACHAN_HEAD_BTP);
TexPatternFileRef g_hanachan_body01_texture_sequence_file(ASSET_HANACHAN_BODY01_BTP);
TexPatternFileRef g_hanachan_body02_texture_sequence_file(ASSET_HANACHAN_BODY02_BTP);
TexPatternFileRef g_hanachan_body03_texture_sequence_file(ASSET_HANACHAN_BODY03_BTP);
TexPatternFileRef g_hanachan_body04_texture_sequence_file(ASSET_HANACHAN_BODY04_BTP);

const short s_talk_message_ids[4] = { 0x00c6, 0x00c7, 0x00c8, 0x00c9 };
const u32 s_segment_particle_ids[4] = { 0x6a, 0x6b, 0x6c, 0 };
ModelFileRef* const s_segment_model_files[5] = {
    &g_hanachan_head_model_file,   &g_hanachan_body01_model_file, &g_hanachan_body02_model_file,
    &g_hanachan_body03_model_file, &g_hanachan_body04_model_file,
};
TexPatternFileRef* const s_segment_tex_seq_files[5] = {
    &g_hanachan_head_texture_sequence_file,   &g_hanachan_body01_texture_sequence_file,
    &g_hanachan_body02_texture_sequence_file, &g_hanachan_body03_texture_sequence_file,
    &g_hanachan_body04_texture_sequence_file,
};
AnimationFileRef* const s_segment_wait_anims[5] = {
    &g_hanachan_head_wait_animation_file,   &g_hanachan_body01_wait_animation_file,
    &g_hanachan_body02_wait_animation_file, &g_hanachan_body03_wait_animation_file,
    &g_hanachan_body04_wait_animation_file,
};
AnimationFileRef* const s_segment_walk_anims[5] = {
    &g_hanachan_head_walk_animation_file,   &g_hanachan_body01_walk_animation_file,
    &g_hanachan_body02_walk_animation_file, &g_hanachan_body03_walk_animation_file,
    &g_hanachan_body04_walk_animation_file,
};
AnimationFileRef* const s_segment_walk_start_anims[5] = {
    &g_hanachan_head_walk_start_animation_file,   &g_hanachan_body01_walk_start_animation_file,
    &g_hanachan_body02_walk_start_animation_file, &g_hanachan_body03_walk_start_animation_file,
    &g_hanachan_body04_walk_start_animation_file,
};
AnimationFileRef* const s_segment_walk_end_anims[5] = {
    &g_hanachan_head_walk_end_animation_file,   &g_hanachan_body01_walk_end_animation_file,
    &g_hanachan_body02_walk_end_animation_file, &g_hanachan_body03_walk_end_animation_file,
    &g_hanachan_body04_walk_end_animation_file,
};
AnimationFileRef* const s_segment_damage_anims[5] = {
    &g_hanachan_head_damage_animation_file,   &g_hanachan_body01_damage_animation_file,
    &g_hanachan_body02_damage_animation_file, &g_hanachan_body03_damage_animation_file,
    &g_hanachan_body04_damage_animation_file,
};
const int s_segment_spacing[5] = { 0, 0x00057b2b, 0x000858c9, 0x0007afaf, 0x00081a98 };
const s32 s_segment_clip_radius[5] = { 0x0004399a, 0x0003e666, 0x0004b666, 0x0003e666, 0x0004b666 };

unsigned char s_demo_wait_time_by_health[4] = { 0x5e, 0x40, 0x22, 0x5e };

int s_walk_speed_by_index[4] = { 0x10000, 0x14000, 0x18000, 0x4000 };

daHanachan_c::MachineState s_hanachan_states[11] = {
    { &daHanachan_c::state_demo_wait_init, &daHanachan_c::state_demo_wait_main, "DEMOWAIT" },
    { &daHanachan_c::state_demo_call_init, &daHanachan_c::state_demo_call_main, "DEMOCALL" },
    { &daHanachan_c::state_move_stop_init, &daHanachan_c::state_move_stop_main, "MOVE_STOP" },
    { &daHanachan_c::state_move_start_init, &daHanachan_c::state_move_start_main, "MOVE_START" },
    { &daHanachan_c::state_move_init, &daHanachan_c::state_move_main, "MOVE" },
    { &daHanachan_c::state_damage_init, &daHanachan_c::state_damage_main, "DAMAGE" },
    { &daHanachan_c::state_damage_talk_init, &daHanachan_c::state_damage_talk_main, "DAMAGETALK" },
    { &daHanachan_c::state_dead_init, &daHanachan_c::state_dead_main, "DEAD" },
    { &daHanachan_c::state_damage_stop_init, &daHanachan_c::state_damage_stop_main, "DAMAGE_STOP" },
    { &daHanachan_c::state_damage_wait_init, &daHanachan_c::state_damage_wait_main, "DAMAGE_WAIT" },
    { &daHanachan_c::state_damage_start_init, &daHanachan_c::state_damage_start_main, "DAMAGE_START" },
};

extern "C" {
u32 s_hanachan_bss_tail[1];
}
