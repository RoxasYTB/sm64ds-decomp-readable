#include "engine/particle/particle_engine.h"
#include "game/scene/versus_entry_object.h"
#include "game/game_decls.h"
#include "engine/link/wireless_settings.h"
#include "game/game_common.h"
#include "engine/collision/view_culling.h"
#include "engine/file/shared_file_ref.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "game/actor/spawn_params.h"
#include "audio/sound_player.h"
#include "nitro/gx/gx_3d_engine.h"
#include "engine/math/approach.h"
#include "engine/model/model_file.h"
#include "engine/math/course_random.h"
#include "nitro/gx/gx_3d_util.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define ENT_NUM_FIGURES             4
#define ENT_TURN_STEP               0x800
#define ENT_EXIT_WAIT_BASE          30
#define ENT_EXIT_WAIT_MASK          15
#define ENT_CAMERA_RUN_OFF_Z        0x50000
#define ENT_CAMERA_FINISH_Y         0x2bc00
#define ENT_CAMERA_FINISH_Y_RATE    0x66
#define ENT_CAMERA_FINISH_Y_MIN_STEP 0x1c00
#define ENT_CAMERA_FINISH_Z_STEP    0x4000
#define ENT_CAMERA_FINISH_Z_MIN_STEP 0x100
#define ENT_FIRST_COPIED_BONE       2
#define ENT_MARKER_SCALE_SHIFT      3
#define ENT_FOV_IDX                 261
#define ENT_FOG_SHIFT               2
#define ENT_UNRANKED_COLUMN         3
#define ENT_ANIM_BLEND_FRAMES       4
#define ENT_ANIM_BLEND_FRAMES_SLOW  8
#define ENT_STEP_FRAME_1            4
#define ENT_STEP_FRAME_2            34
#define ENT_POSE_SOUND_FRAME        20
#define ENT_POSE_PARTICLE_BONE      15
#define ENT_PARTICLE_POSE           0x140
#define ENT_NUM_POSE_PATTERNS       6
#define ENT_POSE_INDEX_MASK         3

enum EntObjFileId {
    FILE_Y_HEAD_EAT_BCA = 0x8043,
    FILE_Y_RUN_BCA = 0x8048,
    FILE_Y_TX_SLEEP_WAIT_BTP = 0x804e,
    FILE_Y_TX_WAIT_BTP = 0x804f,
    FILE_Y_WAIT_BCA = 0x8050,
    FILE_Y_WALK_BCA = 0x8051,
    FILE_JUMP_BCA = 0x8078,
    FILE_YOSHI_HEAD_BMD = 0x80c2,
    FILE_YOSHI_MODEL_BMD = 0x80c4,
    FILE_ARROW_BCA = 0x8416,
    FILE_ARROW_BMD = 0x8417,
    FILE_Y_VS_HAND_UP_BCA = 0x8419,
    FILE_Y_VS_HANDUP_WAIT_BCA = 0x841a,
    FILE_Y_VS_LOSE_A_BCA = 0x841b,
    FILE_Y_VS_LOSE_B_BCA = 0x841c,
    FILE_Y_VS_LOSE_C_BCA = 0x841d,
    FILE_Y_VS_WAIT_1P_BCA = 0x841e,
    FILE_Y_VS_WAIT_2P_BCA = 0x8420,
    FILE_Y_VS_WAIT_3P_BCA = 0x8422,
    FILE_Y_VS_WAIT_4P_BCA = 0x8424,
    FILE_Y_VS_WIN_WAIT_BCA = 0x8426,
    FILE_E3_START_MAP_R00_BMD = 0x9c05,
};

struct BTPFile;

namespace ParticleFx {
void render_all();
}
void copy_to_view_mat(const Mat4x3* m);

extern "C" {
int approach_asymptotic_min_step(int* p, int target, int a, int b, int c);

extern dClipper g_clipper;
extern Mat4x3 g_view_mtx;
extern u8 g_session_slot_present[];
extern signed char g_session_slot_rank[];

extern AnimationFileRef s_ent_obj_y_wait_anim;
extern AnimationFileRef s_ent_obj_y_vs_lose_c_anim;
extern AnimationFileRef s_ent_obj_y_vs_wait1_p_anim;
extern AnimationFileRef s_ent_obj_y_vs_wait3_p_anim;
extern AnimationFileRef s_ent_obj_y_vs_hand_up_anim;
extern AnimationFileRef s_ent_obj_y_vs_win_wait_anim;
extern AnimationFileRef s_ent_obj_y_vs_lose_a_anim;
extern ModelFileRef s_arrow_model;
extern ModelFileRef s_ent_obj_yoshi_head_model;
extern AnimationFileRef s_ent_obj_y_vs_wait2_p_anim;
extern AnimationFileRef s_ent_obj_y_vs_wait4_p_anim;
extern TexPatternFileRef s_ent_obj_y_tx_sleep_wait_tex_seq;
extern AnimationFileRef s_arrow_anim;
extern AnimationFileRef s_ent_obj_y_vs_handup_wait_anim;
extern AnimationFileRef s_ent_obj_y_vs_lose_b_anim;
extern ModelFileRef s_e3_start_map_r00_model;
extern ModelFileRef s_ent_obj_yoshi_model;
extern TexPatternFileRef s_ent_obj_y_tx_wait_tex_seq;
extern AnimationFileRef s_ent_obj_y_head_eat_anim;
extern AnimationFileRef s_ent_obj_jump_anim;
extern AnimationFileRef s_ent_obj_y_walk_anim;
extern AnimationFileRef s_ent_obj_y_run_anim;
struct EntAnimSlot {
    u16 fileID;
    u8 num_refs;
    BCAFile* file;
};
extern EntAnimSlot* s_wait_anims_by_player[];
extern EntAnimSlot* s_lose_pose_anims[];

extern const unsigned char s_pose_patterns[];

extern const int s_vs_player_takeoff_z[4] = { -2662400, -2703360, -2867200, -2785280 };
extern const int s_vs_player_max_speeds[4] = { 81920, 61440, 49152, 73728 };

extern const int s_vs_player_standing_x[4][4] = { { 0, 1843200, 1843200, 1843200 },
                                                  { -409600, 409600, 1843200, 1843200 },
                                                  { -737280, 0, 737280, 1843200 },
                                                  { -983040, -327680, 327680, 983040 } };
extern const int s_vs_player_exit_x[16]
        = { 0,       1843200, 1843200, 1843200, -204800, 204800,  1843200, 1843200,
            -368640, 0,       368640,  1843200, -491520, -163840, 163840,  491520 };
}
unsigned int play_char_voice2_d(unsigned int a, unsigned int b);

typedef void (VsEntryPlayer::*unknown_vs_player_state)();
struct UnknownVsPlayerStateRow {
    unknown_vs_player_state state;
};
extern "C" UnknownVsPlayerStateRow s_vs_player_move_states[];
extern "C" UnknownVsPlayerStateRow s_vs_player_anim_states[];

#pragma defer_codegen off

dEntObj_c::~dEntObj_c()
{ }

VsEntryPlayer::~VsEntryPlayer()
{ }

void VsEntryPlayer::anim_fast_gait()
{
    if (m_speed < m_max_speed / 2) {
        m_model.set_anim(
                *(BCAFile*)s_ent_obj_y_walk_anim.file_ptr, ENT_ANIM_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0
        );
        m_anim_state = ANIMATION_SLOW_GAIT;
    }
    m_model.speed = FX_Div(m_speed, m_max_speed) + FX32_ONE;
    if (!m_model.will_hit_frame(ENT_STEP_FRAME_1)) {
        if (m_model.will_hit_frame(ENT_STEP_FRAME_2) == 0)
            return;
    }
    FxVec3 screen_pos;
    g_clipper.transform_and_clip(g_view_mtx, m_position, 0, screen_pos);
    sound_play_at_with_pitch(NCS_SEQARC_PLAYER, NCS_SE_PT_WALK_NOCODE, &screen_pos, m_speed);
}

void VsEntryPlayer::anim_slow_gait()
{
    if (m_speed >= m_max_speed / 2) {
        m_model.set_anim(
                *(BCAFile*)s_ent_obj_y_run_anim.file_ptr, ENT_ANIM_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0
        );
        m_anim_state = ANIMATION_FAST_GAIT;
    }
    m_model.speed = FX_Div(m_speed, m_max_speed) + FX32_ONE;
    if (!m_model.will_hit_frame(ENT_STEP_FRAME_1)) {
        if (m_model.will_hit_frame(ENT_STEP_FRAME_2) == 0)
            return;
    }
    FxVec3 screen_pos;
    g_clipper.transform_and_clip(g_view_mtx, m_position, 0, screen_pos);
    sound_play_at_with_pitch(NCS_SEQARC_PLAYER, NCS_SE_PT_WALK_NOCODE, &screen_pos, m_speed);
}

void VsEntryPlayer::anim_wait_for_idle()
{
    if (!m_model.finished())
        return;
    m_model.set_anim(
            *(BCAFile*)s_ent_obj_y_vs_handup_wait_anim.file_ptr, ENT_ANIM_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0
    );
    m_anim_state = ANIMATION_NONE;
}

void VsEntryPlayer::anim_wait_for_next()
{
    if (!m_model.finished())
        return;
    m_model.set_anim(
            *(BCAFile*)s_ent_obj_y_vs_hand_up_anim.file_ptr,
            ENT_ANIM_BLEND_FRAMES,
            ANIM_PLAY_ONCE,
            FX32_ONE,
            0
    );
    m_anim_state = ANIMATION_WAIT_IDLE;
}

void VsEntryPlayer::anim_walk_sounds()
{
    FxVec3 screen_pos;
    if (!m_model.will_hit_frame(ENT_STEP_FRAME_1)) {
        if (m_model.will_hit_frame(ENT_STEP_FRAME_2) == 0)
            return;
    }
    g_clipper.transform_and_clip(g_view_mtx, m_position, 0, screen_pos);
    sound_play_at_with_pitch(NCS_SEQARC_PLAYER, NCS_SE_PT_WALK_NOCODE, &screen_pos, m_speed);
}

void VsEntryPlayer::anim_none()
{ }

void VsEntryPlayer::move_pose_particles()
{
    if (m_position.x >= FX32_CONST(450))
        return;
    FxVec3 pos;
    Mat4x3* bone = &m_model.data.transforms[ENT_POSE_PARTICLE_BONE];
    MTX_MultVec43(&bone->t, &m_model.mat4x3, &pos);
    vec3_mul_scalar_in_place(&pos, FX32_CONST(8));
    pos.y += FX32_CONST(40);
    m_particle_handle = ParticleFx::EffectSystem::New(
            m_particle_handle,
            ENT_PARTICLE_POSE,
            pos.x,
            pos.y,
            pos.z,
            (const Vector316f*)0,
            (dPa_c::level_c::callback_c*)0
    );
}

void VsEntryPlayer::move_wait_for_pose_sound()
{
    if (!m_model.will_hit_frame(ENT_POSE_SOUND_FRAME))
        return;
    if (m_in_air == 0) {
        m_in_air = 1;
        return;
    }
    play_char_voice2_d(m_player_no, NCS_SE_VO_JOY);
    m_move_state = MOTION_IDLE;
}

void VsEntryPlayer::move_choose_pose()
{
    BTPFile* texture_file;
    if (s_pose_pattern < 0) {
        s_pose_pattern = s_pose_patterns
                [((unsigned int)random_int_internal(&g_actor_rng.value) >> 16) % ENT_NUM_POSE_PATTERNS];
    }
    if (g_vs_round_winners[m_player_no] != 0) {
        m_model.set_anim(*(BCAFile*)s_ent_obj_y_vs_win_wait_anim.file_ptr, 0, ANIM_LOOP, FX32_ONE, 0);
        texture_file = (BTPFile*)s_ent_obj_y_tx_wait_tex_seq.file_ptr;
        m_move_state = MOTION_WAIT_POSE_SOUND;
    } else {
        m_model.set_anim(
                *s_lose_pose_anims[s_pose_pattern & ENT_POSE_INDEX_MASK]->file, 0, ANIM_LOOP, FX32_ONE, 0
        );
        texture_file = (BTPFile*)s_ent_obj_y_tx_sleep_wait_tex_seq.file_ptr;
        m_move_state = MOTION_POSE_PARTICLES;
        s_pose_pattern >>= 2;
    }
    dExtAnmTexPat_c::prepare(*(BMDFile*)s_ent_obj_yoshi_head_model.file_ptr, *texture_file);
    m_texture_sequence.set_file(*texture_file, ANIM_LOOP, FX32_ONE, 0);
    {
        unsigned int randomValue = random_int_internal(&g_actor_rng.value);
        int frameCount = m_model.get_frame_count();
        m_texture_sequence.curr_frame = (u16)((randomValue >> 16) % frameCount) << 12;
    }
}

void VsEntryPlayer::move_run_off_stage()
{
    if (m_position.z < s_vs_player_takeoff_z[m_player_no] && m_in_air == 0) {
        m_vert_speed = FX32_CONST(42);
        m_in_air = 1;
        m_model.set_anim(
                *(BCAFile*)s_ent_obj_jump_anim.file_ptr, ENT_ANIM_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0
        );
        m_anim_state = ANIMATION_NONE;
    }

    m_position.x += FX_MUL(m_speed, FX_SinIdx((unsigned short)m_angle_y >> 4));
    m_position.y += m_vert_speed;
    m_position.z += FX_MUL(m_speed, FX_CosIdx((unsigned short)m_angle_y >> 4));

    if (m_position.y < 0) {
        m_position.y = 0;
        m_vert_speed = 0;
        m_in_air = 0;
    }

    if (m_in_air == 0) {
        m_speed += FX32_CONST(2);
        if (m_speed > m_max_speed)
            m_speed = m_max_speed;
    }

    m_vert_speed -= FX32_CONST(4);
    if (m_vert_speed < -FX32_CONST(30))
        m_vert_speed = -FX32_CONST(30);

    if (m_position.z < -FX32_CONST(780)) {
        if (m_fell_off == 0) {
            m_fell_off = 1;
            m_fell_off_this_frame = 1;
            sound_play_bank2_2_d(NCS_SE_BTL_COURSE_IN);
        }
    }

    if (m_position.z < -FX32_CONST(1000)) {
        m_move_state = MOTION_FINISHED;
        m_anim_state = ANIMATION_NONE;
    }
}

void VsEntryPlayer::move_turn_to_exit()
{
    s16 angle = vec3_horz_angle(&m_position, &m_exit_pos);
    unsigned char player_no = m_player_no;
    short step = s_turn_rate_by_player[player_no];
    if (approach_linear(m_angle_y, angle, step)) {
        m_move_state = MOTION_AT_EXIT;
        m_anim_state = ANIMATION_NONE;
    }
}

void VsEntryPlayer::move_wait_for_exit()
{
    int waiting = dec_if_above0_byte(&m_wait_timer);
    if (waiting)
        return;
    m_angle_y = 0;
    m_move_state = MOTION_TURN_TO_EXIT;
    m_anim_state = ANIMATION_SLOW_GAIT;
}

void VsEntryPlayer::move_to_slot()
{
    if (m_position.x != m_target_pos.x) {
        short angle = vec3_horz_angle(&m_position, &m_target_pos);
        if (approach_linear(m_angle_y, angle, ENT_TURN_STEP) == 0)
            return;
        m_position.x += m_speed;
        if (m_speed >= 0) {
            if (m_position.x > m_target_pos.x)
                m_position.x = m_target_pos.x;
            return;
        }
        if (m_position.x < m_target_pos.x)
            m_position.x = m_target_pos.x;
        return;
    }
    if (approach_linear(m_angle_y, 0, ENT_TURN_STEP) == 0)
        return;
    start_idle();
}

void VsEntryPlayer::move_none()
{ }

void VsEntryPlayer::start_run_off_stage()
{
    m_speed = 0;
    m_vert_speed = 0;
    m_model.set_anim(
            *(BCAFile*)s_ent_obj_y_walk_anim.file_ptr, ENT_ANIM_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0
    );
    m_move_state = MOTION_RUN_OFF_STAGE;
    m_anim_state = ANIMATION_SLOW_GAIT;
    m_in_air = 0;
}

int VsEntryPlayer::is_at_exit()
{
    return m_move_state == MOTION_AT_EXIT;
}

void VsEntryPlayer::go_to_exit(int exitX)
{
    m_model.set_anim(
            *(BCAFile*)s_ent_obj_y_wait_anim.file_ptr, ENT_ANIM_BLEND_FRAMES_SLOW, ANIM_PLAY_ONCE, FX32_ONE, 0
    );
    m_wait_timer = (((unsigned int)random_int_internal(&g_actor_rng.value) >> 16) + ENT_EXIT_WAIT_BASE)
            & ENT_EXIT_WAIT_MASK;
    m_exit_pos.x = exitX;
    m_exit_pos.y = 0;
    m_exit_pos.z = -FX32_CONST(1000);
    m_move_state = MOTION_WAIT_FOR_EXIT;
    m_anim_state = ANIMATION_NONE;
}

int VsEntryPlayer::play_select_anim()
{
    m_model.set_anim(
            *(BCAFile*)s_ent_obj_y_vs_hand_up_anim.file_ptr,
            ENT_ANIM_BLEND_FRAMES_SLOW,
            ANIM_PLAY_ONCE,
            FX32_ONE,
            0
    );
    m_anim_state = ANIMATION_WAIT_IDLE;
    return ANIMATION_WAIT_IDLE;
}

void VsEntryPlayer::walk_to_slot(int target_x)
{
    if (m_target_pos.x == target_x)
        return;
    m_target_pos.x = target_x;
    if (target_x >= m_position.x)
        m_speed = FX32_CONST(8);
    else
        m_speed = -FX32_CONST(8);
    m_move_state = MOTION_TO_SLOT;
    m_anim_state = ANIMATION_WALK_SOUNDS;
    m_model.set_anim(*(BCAFile*)s_ent_obj_y_run_anim.file_ptr, ENT_ANIM_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    m_model.speed = FX32_ONE;
}

int VsEntryPlayer::is_idle()
{
    return m_move_state == MOTION_IDLE;
}

int VsEntryPlayer::start_idle()
{
    unsigned char player_no = m_player_no;
    m_model.set_anim(*s_wait_anims_by_player[player_no]->file, ENT_ANIM_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    m_model.speed = FX32_ONE;
    m_move_state = MOTION_IDLE;
    m_anim_state = ANIMATION_NONE;
    return 0;
}

int VsEntryPlayer::update_camera(FxVec3* at, FxVec3* pos)
{
    int state = m_move_state;
    if (state == MOTION_RUN_OFF_STAGE) {
        int back = FX_Div(m_position.z, FX32_CONST(25));
        pos->z = back + ENT_CAMERA_RUN_OFF_Z;
        return 1;
    }
    if (state != MOTION_FINISHED)
        return 0;
    approach_asymptotic(&pos->y, ENT_CAMERA_FINISH_Y, ENT_CAMERA_FINISH_Y_RATE, ENT_CAMERA_FINISH_Y_MIN_STEP);
    approach_asymptotic_min_step(&pos->z, at->z, 1, ENT_CAMERA_FINISH_Z_STEP, ENT_CAMERA_FINISH_Z_MIN_STEP);
    at->y = pos->y;
    return 1;
}

void VsEntryPlayer::restore_bone_translations()
{
    ModelParts* components = &m_model.data;
    ModelJoint* destination;
    BMDFile* file = components->model_file;
    ModelJoint* bones = components->bones;
    BMDBone* source_bones = file->bones;
    BMDBone* source;
    s16 bone_index;
    bones->trans_x = source_bones->trans_x;
    bones->trans_y = source_bones->trans_y;
    bones->trans_z = source_bones->trans_z;
    destination = bones + ENT_FIRST_COPIED_BONE;
    source = source_bones + ENT_FIRST_COPIED_BONE;
    for (bone_index = ENT_FIRST_COPIED_BONE; bone_index < file->num_bones; bone_index++) {
        destination->trans_x = source->trans_x;
        destination->trans_y = source->trans_y;
        destination->trans_z = source->trans_z;
        destination++;
        source++;
    }
}

void VsEntryPlayer::render()
{
    BMDFile* file;
    BMDMaterial* mat;

    m_model.update_bones_only();
    restore_bone_translations();
    m_model.data.blend_bones(m_model.blend_weight);

    {
        ModelParts* components = &m_model.data;
        unsigned int material_index;
        file = components->model_file;
        mat = components->materials;
        for (material_index = 0; material_index < file->num_materials; material_index++) {
            mat->tex_image_param = m_material_color;
            mat++;
        }
        m_model.dExtSimpleModel_c::render(0);
        dExtAnmModel_c* animation = &m_animation;
        animation->pose_from_root(components->transforms[ENT_POSE_PARTICLE_BONE]);
    }

    m_animation.mat4x3 = m_model.mat4x3;

    {
        ModelParts* components = &m_animation.data;
        unsigned int material_index;
        file = components->model_file;
        mat = components->materials;
        for (material_index = 0; material_index < file->num_materials; material_index++) {
            mat->tex_image_param = m_material_color;
            mat++;
        }
    }

    m_animation.dExtSimpleModel_c::render(0);
    m_texture_sequence.refresh_frame(m_animation.data);
}

void VsEntryPlayer::behavior()
{
    m_fell_off_this_frame = 0;
    (this->*s_vs_player_move_states[m_move_state].state)();
    matrix4_x3_from_translation(&g_scratch_mtx, m_position.x >> 3, m_position.y >> 3, m_position.z >> 3);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle_y);
    m_model.mat4x3 = g_scratch_mtx;
    (this->*s_vs_player_anim_states[m_anim_state].state)();
    m_model.advance();
    m_texture_sequence.advance();
    m_shadow.init_model(
            &m_model.mat4x3, FX32_CONST(80), FX32_CONST(500), FX32_CONST(80), ENT_POSE_PARTICLE_BONE
    );
}

int VsEntryPlayer::init(unsigned char kind, unsigned char player_no, int x)
{
    BTPFile* texture_file;

    m_model.set_file((BMDFile*)s_ent_obj_yoshi_model.file_ptr, 1, 1);
    m_material_color = m_model.data.materials->tex_image_param + (player_no << 1);
    m_animation.set_file((BMDFile*)s_ent_obj_yoshi_head_model.file_ptr, 1, 1);
    m_animation.set_anim((BCAFile*)s_ent_obj_y_head_eat_anim.file_ptr, ANIM_LOOP, FX32_ONE, 0);

    if (kind == ENT_OBJ_PLAYER_SELECT || kind == ENT_OBJ_COURSE_SELECT) {
        m_model.set_anim(*s_wait_anims_by_player[player_no]->file, 0, ANIM_LOOP, FX32_ONE, 0);
        texture_file = (BTPFile*)s_ent_obj_y_tx_wait_tex_seq.file_ptr;
        m_move_state = MOTION_IDLE;
    } else {
        m_model.set_anim(*(BCAFile*)s_ent_obj_y_vs_win_wait_anim.file_ptr, 0, ANIM_LOOP, FX32_ONE, 0);
        texture_file = (BTPFile*)s_ent_obj_y_tx_wait_tex_seq.file_ptr;
        m_move_state = MOTION_CHOOSE_POSE;
    }

    dExtAnmTexPat_c::prepare(*(BMDFile*)s_ent_obj_yoshi_head_model.file_ptr, *texture_file);
    m_texture_sequence.set_file(*texture_file, ANIM_LOOP, FX32_ONE, 0);

    {
        unsigned randomValue = random_int_internal(&g_actor_rng.value);
        int frameCount = m_model.get_frame_count();
        m_texture_sequence.curr_frame = (((randomValue >> 16) % (unsigned)frameCount) << 16) >> 4;
    }

    if (m_shadow.init_cylinder() == 0)
        return 0;

    m_position.x = x;
    m_position.y = 0;
    m_position.z = 0;
    m_target_pos.x = m_position.x;
    m_target_pos.y = m_position.y;
    m_target_pos.z = m_position.z;
    m_max_speed = s_vs_player_max_speeds[player_no];
    m_anim_state = ANIMATION_NONE;
    m_player_no = player_no;
    return 1;
}

void dEntObj_c::send_players_to_exits()
{
    int i;
    unsigned char* present = g_session_slot_present;
    VsEntryPlayer* player = m_players;
    for (i = 0; i < ENT_NUM_FIGURES; i++) {
        if (*present != 0) {
            int x = get_exit_x(i);
            player->go_to_exit(x);
        }
        present++;
        player++;
    }

    if (g_session_slot_present[2] != 0)
        m_focused_player = 2;
    else if (g_session_slot_present[1] != 0)
        m_focused_player = 1;
    else if (g_session_slot_present[3] != 0)
        m_focused_player = 3;
    else
        m_focused_player = 0;
    m_anim_active = 0;
    m_state = STATE_WAIT_FOR_EXIT;
}

void dEntObj_c::stop_select_anim()
{
    int local_player;
    if (m_anim_active == 0)
        return;
    local_player = get_local_player_id();
    m_players[local_player].start_idle();
    m_anim_active = 0;
}

int dEntObj_c::play_select_anim_when_idle(int player_no)
{
    if (m_anim_active != 0)
        return 1;
    int i;
    VsEntryPlayer* player = m_players;
    for (i = 0; i < ENT_NUM_FIGURES; i++) {
        if (player->is_idle() == 0)
            return 0;
        player++;
    }
    int local_player = get_local_player_id();
    if (player_no == local_player) {
        m_players[player_no].play_select_anim();
        set_marker_position(player_no);
        m_anim_active = 1;
    }
    return 1;
}

void dEntObj_c::walk_players_to_slots()
{
    s32 i;
    VsEntryPlayer* player = m_players;
    u8 player_count, previous_count;
    for (i = 0; i < ENT_NUM_FIGURES; i++) {
        player->walk_to_slot(get_standing_x(i));
        player++;
    }
    player_count = g_session_player_count;
    previous_count = m_player_count;
    if (previous_count > player_count)
        sound_play_bank2_2_d(NCS_SE_BTL_ENTRY_REMOVED);
    else if (previous_count < player_count)
        sound_play_bank2_2_d(NCS_SE_BTL_ENTRY_APPENDED);
    m_player_count = player_count;
}

void dEntObj_c::set_marker_position(int player_no)
{
    VsEntryPlayer* player = m_players + player_no;
    FxVec3* position = &player->m_position;
    FxVec3 marker_position, render_position;

    marker_position.x = position->x;
    marker_position.y = position->y;
    marker_position.z = position->z;
    marker_position.y += FX32_CONST(50);
    vec3_asr(&render_position, &marker_position, ENT_MARKER_SCALE_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, render_position.x, render_position.y, render_position.z);
    m_anm_model.mat4x3 = g_scratch_mtx;
}

int dEntObj_c::get_exit_x(int player_no)
{
    unsigned int count = g_session_player_count;
    int row;
    if (count <= 1) {
        row = 0;
    } else {
        row = count - 1;
        player_no = (unsigned char)g_session_slot_rank[player_no];
        if (player_no < 0)
            player_no = ENT_UNRANKED_COLUMN;
    }
    const int* exitRow = s_vs_player_exit_x + row * ENT_NUM_FIGURES;
    return exitRow[player_no];
}

int dEntObj_c::get_standing_x(int player_no)
{
    u32 count = g_session_player_count;
    int row;
    if (count <= 1) {
        row = 0;
    } else {
        row = count - 1;
        player_no = g_session_slot_rank[player_no];
        if (player_no < 0)
            player_no = ENT_UNRANKED_COLUMN;
    }
    return s_vs_player_standing_x[row][player_no];
}

void dEntObj_c::set_camera()
{
    Mat4x3 view;
    G3i_PerspectiveW_(
            FX_SinCosTable_[ENT_FOV_IDX * 2],
            FX_SinCosTable_[ENT_FOV_IDX * 2 + 1],
            FX32_CONST(4.0 / 3.0),
            FX32_ONE,
            FX32_CONST(5000),
            FX32_ONE,
            true,
            0
    );
    G3i_LookAt_(&m_cam_pos, &s_ent_obj_camera_up, &m_cam_target, true, &view);
    copy_to_view_mat(&view);
    g_clipper.set_projection(FX32_CONST(4.0 / 3.0), DEG(23), FX32_ONE, FX32_CONST(5000));
}

int dEntObj_c::cleanup_resources()
{
    clean_common_model_data_arr();
    s_ent_obj_yoshi_model.release();
    s_ent_obj_yoshi_head_model.release();
    s_ent_obj_y_head_eat_anim.release();
    if (create_param != ENT_OBJ_RESULTS) {
        s_ent_obj_y_vs_wait1_p_anim.release();
        s_ent_obj_y_vs_wait2_p_anim.release();
        s_ent_obj_y_vs_wait3_p_anim.release();
        s_ent_obj_y_vs_wait4_p_anim.release();
        s_ent_obj_y_vs_hand_up_anim.release();
        s_ent_obj_y_vs_handup_wait_anim.release();
        s_ent_obj_y_wait_anim.release();
        s_ent_obj_y_walk_anim.release();
        s_ent_obj_y_run_anim.release();
        s_ent_obj_jump_anim.release();
    } else {
        s_ent_obj_y_vs_win_wait_anim.release();
        s_ent_obj_y_vs_lose_a_anim.release();
        s_ent_obj_y_vs_lose_b_anim.release();
        s_ent_obj_y_vs_lose_c_anim.release();
        s_ent_obj_y_tx_sleep_wait_tex_seq.release();
    }
    s_ent_obj_y_tx_wait_tex_seq.release();
    s_e3_start_map_r00_model.release();
    if (create_param != ENT_OBJ_RESULTS) {
        s_arrow_model.release();
        s_arrow_anim.release();
    }
    m_mesh.destroy();
    return 1;
}

int dEntObj_c::render()
{
    m_model.render(0);
    dExtShadowModel_c::render_all();
    m_particle.refresh_frame();
    int i = 0;
    VsEntryPlayer* player = m_players;
    do {
        player->render();
        i++;
        player++;
    } while (i < ENT_NUM_FIGURES);
    if (m_anim_active) {
        m_anm_model.render(0);
    }
    m_mesh.render();
    ParticleFx::render_all();
    return 1;
}

int dEntObj_c::behavior()
{
    if (m_suspended == 0) {
        int i;
        VsEntryPlayer* player;
        int all_at_exit;
        player = m_players;
        all_at_exit = 1;
        for (i = 0; i < ENT_NUM_FIGURES; player++, i++) {
            player->behavior();
            if (m_players[i].m_fell_off_this_frame) {
                FxVec3* player_position = &player->m_position;
                FxVec3 position;
                position.x = player_position->x;
                position.y = player_position->y;
                position.z = player_position->z;
                m_mesh.touch_at(&position);
            }
            if (g_session_slot_present[i]) {
                if (player->is_at_exit() == 0)
                    all_at_exit = 0;
            }
        }

        if (m_state == STATE_WAIT_FOR_EXIT && all_at_exit != 0) {
            for (int j = 0; j < ENT_NUM_FIGURES; j++) {
                if (g_session_slot_present[j])
                    m_players[j].start_run_off_stage();
            }
            m_state = STATE_RUN_OFF_STAGE;
        }
        if (m_state != STATE_IDLE) {
            if (m_players[m_focused_player].update_camera(&m_cam_target, &m_cam_pos) != 0)
                set_camera();
        }
        if (m_anim_active) {
            int local_player = get_local_player_id();
            set_marker_position(local_player);
            m_anm_model.advance();
        }
        m_mesh.behavior();
    }
    return 1;
}

int dEntObj_c::init_resources()
{
    int i;
    int kind;
    VsEntryPlayer* player;

    initialise_vram_globals();
    dExtSimpleModel_c::load_file(s_e3_start_map_r00_model);
    if (create_param != ENT_OBJ_RESULTS) {
        dExtSimpleModel_c::load_file(s_arrow_model);
        dExtFrameCtrl_c::load_file(s_arrow_anim);
    }
    dExtSimpleModel_c::load_file(s_ent_obj_yoshi_model);
    dExtSimpleModel_c::load_file(s_ent_obj_yoshi_head_model);
    dExtFrameCtrl_c::load_file(s_ent_obj_y_head_eat_anim);

    if (create_param != ENT_OBJ_RESULTS) {
        dExtFrameCtrl_c::load_file(s_ent_obj_y_vs_wait1_p_anim);
        dExtFrameCtrl_c::load_file(s_ent_obj_y_vs_wait2_p_anim);
        dExtFrameCtrl_c::load_file(s_ent_obj_y_vs_wait3_p_anim);
        dExtFrameCtrl_c::load_file(s_ent_obj_y_vs_wait4_p_anim);
        dExtFrameCtrl_c::load_file(s_ent_obj_y_vs_hand_up_anim);
        dExtFrameCtrl_c::load_file(s_ent_obj_y_vs_handup_wait_anim);
        dExtFrameCtrl_c::load_file(s_ent_obj_y_wait_anim);
        dExtFrameCtrl_c::load_file(s_ent_obj_y_walk_anim);
        dExtFrameCtrl_c::load_file(s_ent_obj_y_run_anim);
        dExtFrameCtrl_c::load_file(s_ent_obj_jump_anim);
    } else {
        dExtFrameCtrl_c::load_file(s_ent_obj_y_vs_win_wait_anim);
        dExtFrameCtrl_c::load_file(s_ent_obj_y_vs_lose_a_anim);
        dExtFrameCtrl_c::load_file(s_ent_obj_y_vs_lose_b_anim);
        dExtFrameCtrl_c::load_file(s_ent_obj_y_vs_lose_c_anim);
        dExtAnmTexPat_c::load_file(s_ent_obj_y_tx_sleep_wait_tex_seq);
    }

    dExtAnmTexPat_c::load_file(s_ent_obj_y_tx_wait_tex_seq);

    G3X_SetFog(false, 0, ENT_FOG_SHIFT, FX32_ONE);
    dExtShadowModel_c::clean_all();

    m_model.set_file((BMDFile*)s_e3_start_map_r00_model.file_ptr, 1, -1);

    MTX_Scale43_Veneer(&g_scratch_mtx, FX32_CONST(125.0), FX32_CONST(125.0), FX32_CONST(125.0));

    m_model.mat4x3 = g_scratch_mtx;

    if (create_param != ENT_OBJ_RESULTS) {
        m_anm_model.set_file((BMDFile*)s_arrow_model.file_ptr, 1, -1);
        m_anm_model.set_anim((BCAFile*)s_arrow_anim.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    }

    m_mesh.init(&s_entry_mesh_pos, 0);
    m_particle.initialise();

    player = m_players;
    i = 0;
    do {
        kind = create_param;
        int slot_x = get_standing_x(i);
        if (!player->init(kind, i, slot_x))
            return 0;
        i++;
        player++;
    } while (i < ENT_NUM_FIGURES);

    s_pose_pattern = -1;
    m_anim_active = 0;

    if (create_param == ENT_OBJ_COURSE_SELECT) {
        int local_player = get_local_player_id();
        play_select_anim_when_idle(local_player);
    }

    m_cam_target.x = 0;
    m_cam_pos.x = m_cam_target.x;
    m_cam_target.y = FX32_CONST(20);
    m_cam_pos.y = m_cam_target.y;
    m_cam_pos.z = FX32_CONST(80);
    m_cam_target.z = -FX32_CONST(8);

    set_camera();

    m_suspended = 0;
    m_state = STATE_IDLE;
    m_focused_player = 0;
    m_player_count = g_session_player_count;
    if (m_player_count < 1)
        m_player_count = 1;

    return 1;
}

dEntObj_c* d_ent_obj_c_class_init(void)
{
    return new dEntObj_c;
}

VsEntryPlayer::VsEntryPlayer()
{ }

ModelFileRef s_e3_start_map_r00_model(FILE_E3_START_MAP_R00_BMD);
ModelFileRef s_arrow_model(FILE_ARROW_BMD);
AnimationFileRef s_arrow_anim(FILE_ARROW_BCA);
ModelFileRef s_ent_obj_yoshi_model(FILE_YOSHI_MODEL_BMD);
ModelFileRef s_ent_obj_yoshi_head_model(FILE_YOSHI_HEAD_BMD);
AnimationFileRef s_ent_obj_y_head_eat_anim(FILE_Y_HEAD_EAT_BCA);
AnimationFileRef s_ent_obj_y_vs_wait1_p_anim(FILE_Y_VS_WAIT_1P_BCA);
AnimationFileRef s_ent_obj_y_vs_wait2_p_anim(FILE_Y_VS_WAIT_2P_BCA);
AnimationFileRef s_ent_obj_y_vs_wait3_p_anim(FILE_Y_VS_WAIT_3P_BCA);
AnimationFileRef s_ent_obj_y_vs_wait4_p_anim(FILE_Y_VS_WAIT_4P_BCA);
AnimationFileRef s_ent_obj_y_vs_hand_up_anim(FILE_Y_VS_HAND_UP_BCA);
AnimationFileRef s_ent_obj_y_vs_handup_wait_anim(FILE_Y_VS_HANDUP_WAIT_BCA);
AnimationFileRef s_ent_obj_y_vs_win_wait_anim(FILE_Y_VS_WIN_WAIT_BCA);
AnimationFileRef s_ent_obj_y_vs_lose_a_anim(FILE_Y_VS_LOSE_A_BCA);
AnimationFileRef s_ent_obj_y_vs_lose_b_anim(FILE_Y_VS_LOSE_B_BCA);
AnimationFileRef s_ent_obj_y_vs_lose_c_anim(FILE_Y_VS_LOSE_C_BCA);
AnimationFileRef s_ent_obj_y_wait_anim(FILE_Y_WAIT_BCA);
AnimationFileRef s_ent_obj_y_walk_anim(FILE_Y_WALK_BCA);
AnimationFileRef s_ent_obj_y_run_anim(FILE_Y_RUN_BCA);
AnimationFileRef s_ent_obj_jump_anim(FILE_JUMP_BCA);
TexPatternFileRef s_ent_obj_y_tx_wait_tex_seq(FILE_Y_TX_WAIT_BTP);
TexPatternFileRef s_ent_obj_y_tx_sleep_wait_tex_seq(FILE_Y_TX_SLEEP_WAIT_BTP);

extern "C" BaseSpawnInfo<dEntObj_c> g_profile_entry_object = {
    d_ent_obj_c_class_init,
    0x015a,
    0x015a,
};

extern "C" UnknownVsPlayerStateRow s_vs_player_move_states[10] = {
    { &VsEntryPlayer::move_none },
    { &VsEntryPlayer::move_to_slot },
    { &VsEntryPlayer::move_wait_for_exit },
    { &VsEntryPlayer::move_turn_to_exit },
    { &VsEntryPlayer::move_none },
    { &VsEntryPlayer::move_run_off_stage },
    { &VsEntryPlayer::move_none },
    { &VsEntryPlayer::move_choose_pose },
    { &VsEntryPlayer::move_wait_for_pose_sound },
    { &VsEntryPlayer::move_pose_particles },
};
extern "C" UnknownVsPlayerStateRow s_vs_player_anim_states[6] = {
    { &VsEntryPlayer::anim_none },          { &VsEntryPlayer::anim_walk_sounds },
    { &VsEntryPlayer::anim_wait_for_next }, { &VsEntryPlayer::anim_wait_for_idle },
    { &VsEntryPlayer::anim_slow_gait },     { &VsEntryPlayer::anim_fast_gait },
};

const unsigned char s_pose_patterns[8] = { 70, 137, 18, 152, 33, 100, 0, 0 };
short s_turn_rate_by_player[4] = { 0x1000, 0x0c00, 0x0a00, 0x0e00 };
EntAnimSlot* s_wait_anims_by_player[4] = {
    (EntAnimSlot*)&s_ent_obj_y_vs_wait1_p_anim,
    (EntAnimSlot*)&s_ent_obj_y_vs_wait2_p_anim,
    (EntAnimSlot*)&s_ent_obj_y_vs_wait3_p_anim,
    (EntAnimSlot*)&s_ent_obj_y_vs_wait4_p_anim,
};
EntAnimSlot* s_lose_pose_anims[4] = {
    (EntAnimSlot*)&s_ent_obj_y_vs_lose_a_anim,
    (EntAnimSlot*)&s_ent_obj_y_vs_lose_b_anim,
    (EntAnimSlot*)&s_ent_obj_y_vs_lose_c_anim,
    0,
};

int s_pose_pattern;
